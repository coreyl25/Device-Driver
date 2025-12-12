#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <time.h>
#include <signal.h>

#define DEVICE_PATH "/dev/iot_sensor"
#define LOG_FILE "sensor_log.txt"
#define BUFFER_SIZE 256

// Global flag for graceful shutdown
volatile sig_atomic_t running = 1;

void signal_handler(int signum) {
    running = 0;
}

void clear_screen() {
    printf("\033[2J\033[H");
}

void print_header() {
    printf("========================================\n");
    printf("   IoT Sensor Dashboard v1.0\n");
    printf("========================================\n\n");
}

void log_sensor_data(const char *data) {
    FILE *log = fopen(LOG_FILE, "a");
    if (log) {
        time_t now = time(NULL);
        char *time_str = ctime(&now);
        time_str[strlen(time_str) - 1] = '\0'; // Remove newline
        fprintf(log, "[%s] %s", time_str, data);
        fclose(log);
    }
}

int read_sensor_data(int fd, char *buffer, size_t size) {
    lseek(fd, 0, SEEK_SET);
    int bytes_read = read(fd, buffer, size - 1);
    if (bytes_read > 0) {
        buffer[bytes_read] = '\0';
        return 1;
    }
    return 0;
}

int set_temperature(int fd, int temp) {
    char command[BUFFER_SIZE];
    snprintf(command, BUFFER_SIZE, "SET_TEMP:%d", temp);
    return write(fd, command, strlen(command));
}

int set_humidity(int fd, int hum) {
    char command[BUFFER_SIZE];
    snprintf(command, BUFFER_SIZE, "SET_HUM:%d", hum);
    return write(fd, command, strlen(command));
}

void display_menu() {
    printf("\nOptions:\n");
    printf("  1. Set Temperature\n");
    printf("  2. Set Humidity\n");
    printf("  3. View Log History\n");
    printf("  4. Toggle Auto-refresh\n");
    printf("  5. Exit\n");
    printf("\nChoice (or press Enter to refresh): ");
}

void view_log_history() {
    FILE *log = fopen(LOG_FILE, "r");
    if (!log) {
        printf("\nNo log file found.\n");
        return;
    }
    
    printf("\n========== Sensor Log History ==========\n");
    char line[BUFFER_SIZE];
    int count = 0;
    
    // Count total lines
    while (fgets(line, sizeof(line), log)) {
        count++;
    }
    
    // Show last 20 entries
    rewind(log);
    int skip = (count > 20) ? count - 20 : 0;
    int current = 0;
    
    while (fgets(line, sizeof(line), log)) {
        if (current >= skip) {
            printf("%s", line);
        }
        current++;
    }
    
    fclose(log);
    printf("========================================\n");
    printf("\nPress Enter to continue...");
    getchar();
}

int main() {
    int fd;
    char buffer[BUFFER_SIZE];
    int auto_refresh = 1;
    
    // Set up signal handler for graceful shutdown
    signal(SIGINT, signal_handler);
    
    // Open device
    fd = open(DEVICE_PATH, O_RDWR);
    if (fd < 0) {
        perror("Failed to open device");
        printf("\nMake sure the kernel module is loaded:\n");
        printf("  sudo insmod iot_sensor.ko\n");
        printf("  sudo chmod 666 /dev/iot_sensor\n");
        return 1;
    }
    
    printf("Connected to IoT Sensor Device\n");
    sleep(1);
    
    while (running) {
        clear_screen();
        print_header();
        
        // Read and display current sensor data
        if (read_sensor_data(fd, buffer, BUFFER_SIZE)) {
            printf("Current Readings:\n");
            printf("  %s\n", buffer);
            log_sensor_data(buffer);
        } else {
            printf("Failed to read sensor data\n");
        }
        
        if (auto_refresh) {
            printf("\n[Auto-refresh ON - Updates every 3 seconds]\n");
        } else {
            printf("\n[Auto-refresh OFF - Manual refresh only]\n");
        }
        
        display_menu();
        
        // Use select for timeout
        fd_set readfds;
        struct timeval tv;
        FD_ZERO(&readfds);
        FD_SET(STDIN_FILENO, &readfds);
        
        if (auto_refresh) {
            tv.tv_sec = 3;
            tv.tv_usec = 0;
        } else {
            tv.tv_sec = 60;
            tv.tv_usec = 0;
        }
        
        int ret = select(STDIN_FILENO + 1, &readfds, NULL, NULL, &tv);
        
        if (ret > 0) {
            // Input available
            char choice[10];
            if (fgets(choice, sizeof(choice), stdin)) {
                int option = atoi(choice);
                
                switch (option) {
                    case 1: {
                        printf("\nEnter temperature (0-50°C, with one decimal): ");
                        char temp_str[20];
                        if (fgets(temp_str, sizeof(temp_str), stdin)) {
                            float temp;
                            if (sscanf(temp_str, "%f", &temp) == 1) {
                                int temp_value = (int)(temp * 10);
                                if (set_temperature(fd, temp_value) > 0) {
                                    printf("Temperature updated!\n");
                                } else {
                                    printf("Failed to update temperature\n");
                                }
                                sleep(1);
                            }
                        }
                        break;
                    }
                    case 2: {
                        printf("\nEnter humidity (0-100%%, with one decimal): ");
                        char hum_str[20];
                        if (fgets(hum_str, sizeof(hum_str), stdin)) {
                            float hum;
                            if (sscanf(hum_str, "%f", &hum) == 1) {
                                int hum_value = (int)(hum * 10);
                                if (set_humidity(fd, hum_value) > 0) {
                                    printf("Humidity updated!\n");
                                } else {
                                    printf("Failed to update humidity\n");
                                }
                                sleep(1);
                            }
                        }
                        break;
                    }
                    case 3:
                        view_log_history();
                        break;
                    case 4:
                        auto_refresh = !auto_refresh;
                        break;
                    case 5:
                        running = 0;
                        break;
                    default:
                        // Just refresh (Enter was pressed)
                        break;
                }
            }
        }
        // If timeout, just refresh (auto-refresh mode)
    }
    
    clear_screen();
    printf("Dashboard shutting down...\n");
    close(fd);
    return 0;
}