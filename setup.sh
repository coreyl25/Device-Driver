#!/bin/bash

# IoT Sensor Device - Setup and Test Script
# This script automates the compilation, installation, and testing process

set -e  # Exit on error

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

print_header() {
    echo -e "${BLUE}========================================${NC}"
    echo -e "${BLUE}  $1${NC}"
    echo -e "${BLUE}========================================${NC}"
}

print_success() {
    echo -e "${GREEN}✓ $1${NC}"
}

print_error() {
    echo -e "${RED}✗ $1${NC}"
}

print_warning() {
    echo -e "${YELLOW}⚠ $1${NC}"
}

print_info() {
    echo -e "${BLUE}ℹ $1${NC}"
}

check_root() {
    if [ "$EUID" -ne 0 ]; then 
        print_error "This script must be run as root (use sudo)"
        exit 1
    fi
}

check_prerequisites() {
    print_header "Checking Prerequisites"
    
    # Check for kernel headers
    if [ ! -d "/lib/modules/$(uname -r)/build" ]; then
        print_error "Kernel headers not found"
        print_info "Install with: sudo apt-get install linux-headers-\$(uname -r)"
        exit 1
    fi
    print_success "Kernel headers found"
    
    # Check for gcc
    if ! command -v gcc &> /dev/null; then
        print_error "GCC not found"
        print_info "Install with: sudo apt-get install build-essential"
        exit 1
    fi
    print_success "GCC found"
    
    # Check for make
    if ! command -v make &> /dev/null; then
        print_error "Make not found"
        print_info "Install with: sudo apt-get install build-essential"
        exit 1
    fi
    print_success "Make found"
    
    echo ""
}

build_module() {
    print_header "Building Kernel Module"
    
    # Clean previous builds
    print_info "Cleaning previous builds..."
    make clean > /dev/null 2>&1 || true
    
    # Build module
    print_info "Compiling kernel module..."
    if make > build.log 2>&1; then
        print_success "Kernel module compiled successfully"
    else
        print_error "Failed to compile kernel module"
        echo "Check build.log for details"
        exit 1
    fi
    
    echo ""
}

build_userspace() {
    print_header "Building User-Space Applications"
    
    # Build dashboard
    print_info "Compiling dashboard..."
    if gcc -o dashboard dashboard.c 2> dashboard_build.log; then
        print_success "Dashboard compiled successfully"
    else
        print_error "Failed to compile dashboard"
        echo "Check dashboard_build.log for details"
        exit 1
    fi
    
    # Build test program
    print_info "Compiling test program..."
    if gcc -o test_device test_device.c 2> test_build.log; then
        print_success "Test program compiled successfully"
    else
        print_error "Failed to compile test program"
        echo "Check test_build.log for details"
        exit 1
    fi
    
    echo ""
}

unload_module() {
    # Unload if already loaded
    if lsmod | grep -q "iot_sensor"; then
        print_info "Unloading existing module..."
        rmmod iot_sensor 2>/dev/null || true
        sleep 1
    fi
}

load_module() {
    print_header "Loading Kernel Module"
    
    unload_module
    
    # Load module
    print_info "Loading iot_sensor module..."
    if insmod iot_sensor.ko; then
        print_success "Module loaded successfully"
    else
        print_error "Failed to load module"
        exit 1
    fi
    
    # Wait for device creation
    sleep 1
    
    # Check if device exists
    if [ -e "/dev/iot_sensor" ]; then
        print_success "Device /dev/iot_sensor created"
    else
        print_error "Device /dev/iot_sensor not created"
        exit 1
    fi
    
    # Set permissions
    chmod 666 /dev/iot_sensor
    print_success "Device permissions set"
    
    echo ""
}

run_tests() {
    print_header "Running Tests"
    
    print_info "Running device test program..."
    if sudo -u $SUDO_USER ./test_device; then
        print_success "Tests completed successfully"
    else
        print_error "Tests failed"
    fi
    
    echo ""
}

show_info() {
    print_header "System Information"
    
    # Module info
    echo -e "${BLUE}Module Status:${NC}"
    if lsmod | grep -q "iot_sensor"; then
        echo "  Status: Loaded"
        lsmod | grep iot_sensor
    else
        echo "  Status: Not loaded"
    fi
    echo ""
    
    # Device info
    echo -e "${BLUE}Device Status:${NC}"
    if [ -e "/dev/iot_sensor" ]; then
        ls -l /dev/iot_sensor
    else
        echo "  Device not found"
    fi
    echo ""
    
    # Recent kernel messages
    echo -e "${BLUE}Recent Kernel Messages:${NC}"
    dmesg | grep IOT_SENSOR | tail -10
    echo ""
}

cleanup() {
    print_header "Cleanup"
    
    # Unload module
    unload_module
    print_success "Module unloaded"
    
    # Clean build files
    print_info "Cleaning build files..."
    make clean > /dev/null 2>&1 || true
    rm -f dashboard test_device sensor_log.txt
    rm -f build.log dashboard_build.log test_build.log
    print_success "Build files cleaned"
    
    echo ""
}

show_usage() {
    echo "IoT Sensor Device - Setup and Test Script"
    echo ""
    echo "Usage: sudo $0 [COMMAND]"
    echo ""
    echo "Commands:"
    echo "  all        - Complete setup: build, load, and test (default)"
    echo "  build      - Build kernel module and user-space apps"
    echo "  load       - Load the kernel module"
    echo "  unload     - Unload the kernel module"
    echo "  test       - Run test program"
    echo "  dashboard  - Start the dashboard (run as regular user)"
    echo "  info       - Show system information"
    echo "  clean      - Cleanup: unload module and remove build files"
    echo "  help       - Show this help message"
    echo ""
    echo "Examples:"
    echo "  sudo $0 all        # Complete setup and test"
    echo "  sudo $0 load       # Just load the module"
    echo "  ./dashboard        # Run dashboard (after loading module)"
    echo ""
}

# Main script logic
case "${1:-all}" in
    all)
        check_root
        check_prerequisites
        build_module
        build_userspace
        load_module
        run_tests
        show_info
        echo ""
        print_success "Setup complete!"
        print_info "To start the dashboard, run: ./dashboard"
        ;;
    build)
        check_prerequisites
        build_module
        build_userspace
        print_success "Build complete!"
        ;;
    load)
        check_root
        load_module
        show_info
        print_success "Module loaded!"
        print_info "To start the dashboard, run: ./dashboard"
        ;;
    unload)
        check_root
        unload_module
        print_success "Module unloaded!"
        ;;
    test)
        check_root
        run_tests
        ;;
    dashboard)
        if [ "$EUID" -eq 0 ]; then
            print_warning "Running dashboard as root is not recommended"
            print_info "Run without sudo: ./dashboard"
        fi
        exec ./dashboard
        ;;
    info)
        check_root
        show_info
        ;;
    clean)
        check_root
        cleanup
        print_success "Cleanup complete!"
        ;;
    help|--help|-h)
        show_usage
        ;;
    *)
        print_error "Unknown command: $1"
        echo ""
        show_usage
        exit 1
        ;;
esac