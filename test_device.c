#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>

#define DEVICE_PATH "/dev/iot_sensor"
#define BUFFER_SIZE 256

int main(int argc, char *argv[]) {
    int fd;
    char buffer[BUFFER_SIZE];
    int bytes_read;
    
    printf("=== IoT Sensor Device Test ===\n\n");
    
    // Test 1: Open device
    printf("Test 1: Opening device...\n");
    fd = open(DEVICE_PATH, O_RDWR);
    if (fd < 0) {
        perror("Failed to open device");
        printf("\nEnsure the module is loaded:\n");
        printf("  sudo insmod iot_sensor.ko\n");
        printf("  sudo chmod 666 /dev/iot_sensor\n");
        return 1;
    }
    printf("✓ Device opened successfully (fd=%d)\n\n", fd);
    
    // Test 2: Read initial sensor data
    printf("Test 2: Reading initial sensor data...\n");
    lseek(fd, 0, SEEK_SET);
    bytes_read = read(fd, buffer, BUFFER_SIZE - 1);
    if (bytes_read > 0) {
        buffer[bytes_read] = '\0';
        printf("✓ Read %d bytes: %s\n", bytes_read, buffer);
    } else {
        printf("✗ Failed to read from device\n");
    }
    
    // Test 3: Write temperature command
    printf("Test 3: Setting temperature to 30.5°C...\n");
    const char *temp_cmd = "SET_TEMP:305";
    if (write(fd, temp_cmd, strlen(temp_cmd)) > 0) {
        printf("✓ Temperature command sent\n");
        sleep(1);
        
        // Read back the value
        lseek(fd, 0, SEEK_SET);
        bytes_read = read(fd, buffer, BUFFER_SIZE - 1);
        if (bytes_read > 0) {
            buffer[bytes_read] = '\0';
            printf("  New reading: %s\n", buffer);
        }
    } else {
        printf("✗ Failed to write temperature\n");
    }
    
    // Test 4: Write humidity command
    printf("Test 4: Setting humidity to 75.2%%...\n");
    const char *hum_cmd = "SET_HUM:752";
    if (write(fd, hum_cmd, strlen(hum_cmd)) > 0) {
        printf("✓ Humidity command sent\n");
        sleep(1);
        
        // Read back the value
        lseek(fd, 0, SEEK_SET);
        bytes_read = read(fd, buffer, BUFFER_SIZE - 1);
        if (bytes_read > 0) {
            buffer[bytes_read] = '\0';
            printf("  New reading: %s\n", buffer);
        }
    } else {
        printf("✗ Failed to write humidity\n");
    }
    
    // Test 5: Monitor sensor changes over time
    printf("Test 5: Monitoring sensor changes (10 seconds)...\n");
    for (int i = 0; i < 5; i++) {
        sleep(2);
        lseek(fd, 0, SEEK_SET);
        bytes_read = read(fd, buffer, BUFFER_SIZE - 1);
        if (bytes_read > 0) {
            buffer[bytes_read] = '\0';
            printf("  [%ds] %s", (i+1)*2, buffer);
        }
    }
    printf("✓ Monitoring complete\n\n");
    
    // Test 6: Test invalid commands
    printf("Test 6: Testing error handling...\n");
    const char *invalid_cmd = "INVALID_COMMAND";
    if (write(fd, invalid_cmd, strlen(invalid_cmd)) < 0) {
        printf("✓ Invalid command properly rejected\n");
    } else {
        printf("⚠ Warning: Invalid command was accepted\n");
    }
    
    // Close device
    printf("\nTest 7: Closing device...\n");
    close(fd);
    printf("✓ Device closed\n");
    
    printf("\n=== All tests completed ===\n");
    printf("\nTo view kernel messages:\n");
    printf("  sudo dmesg | tail -20\n");
    
    return 0;
}