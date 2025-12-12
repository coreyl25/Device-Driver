# Operating Systems Virtual IoT Device and Driver

## Project Overview

This project implements an advanced virtual IoT device driver for Linux that simulates temperature and humidity sensors. The implementation includes:

## Compilation Instructions

### Step 1: Build the Kernel Module

```bash
# Clean any previous builds
make clean

# Compile the kernel module
make

### Step 2: Build User-Space Applications

```bash
# Compile the dashboard
gcc -o dashboard dashboard.c

# Compile the test program
gcc -o test_device test_device.c

## Installation and Testing Instructions

### Step 1: Load the Kernel Module

```bash

# Load the kernel module
sudo insmod iot_sensor.ko

### Step 2: Set Device Permissions

```bash
# Make the device accessible to regular users
sudo chmod 666 /dev/iot_sensor

### Step 3: Run Basic Tests

```bash
# Run the test program
./test_device
```

This will perform comprehensive tests including:
- Device open/close operations
- Reading sensor data
- Writing temperature commands
- Writing humidity commands
- Monitoring sensor changes over time
- Error handling verification

### Step 4: Run the Dashboard

```bash
# Start the interactive dashboard
./dashboard
```

The dashboard provides:
- Real-time sensor data display
- Manual temperature and humidity control
- Auto-refresh mode (updates every 3 seconds)
- Historical data logging
- Log history viewer

**Dashboard Controls:**
1. **Set Temperature**: Manually set temperature (0-50°C)
2. **Set Humidity**: Manually set humidity (0-100%)
3. **View Log History**: Display last 20 log entries
4. **Toggle Auto-refresh**: Enable/disable automatic updates
5. **Exit**: Close the dashboard

Press `Ctrl+C` for graceful shutdown.

## Testing Scenarios

### Test Configuration 1: Basic Operations
```bash
# Quick read test
cat /dev/iot_sensor

# Manual write test
echo "SET_TEMP:280" | sudo tee /dev/iot_sensor
cat /dev/iot_sensor
```

### Test Configuration 2: Concurrent Access
```bash
# Terminal 1: Run dashboard
./dashboard

# Terminal 2: Monitor kernel logs
sudo dmesg -w

# Terminal 3: Read device continuously
watch -n 1 cat /dev/iot_sensor
```

### Test Configuration 3: Stress Testing
```bash
# Run test program multiple times
for i in {1..5}; do
    echo "Test run $i"
    ./test_device
    sleep 2
done
```

### Test Configuration 4: Monitor Sensor Thread
```bash
# Check the sensor simulation is working
./dashboard
# Let it run for 30 seconds and observe changing values
# Check the log file
cat sensor_log.txt
```