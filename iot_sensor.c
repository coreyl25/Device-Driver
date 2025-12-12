#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/uaccess.h>
#include <linux/slab.h>
#include <linux/mutex.h>
#include <linux/kthread.h>
#include <linux/delay.h>
#include <linux/random.h>

#define DEVICE_NAME "iot_sensor"
#define CLASS_NAME "iot"
#define BUFFER_SIZE 256

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Student");
MODULE_DESCRIPTION("Virtual IoT Device Driver with Temperature and Humidity Sensors");
MODULE_VERSION("1.0");

// Device data structure
struct iot_device {
    int temperature;  // in Celsius * 10 (e.g., 251 = 25.1°C)
    int humidity;     // in percentage * 10 (e.g., 567 = 56.7%)
    struct mutex lock;
    struct task_struct *sensor_thread;
    int sensor_running;
};

static struct iot_device *iot_dev;
static int major_number;
static struct class *iot_class = NULL;
static struct device *iot_device = NULL;

// Function prototypes
static int device_open(struct inode *, struct file *);
static int device_release(struct inode *, struct file *);
static ssize_t device_read(struct file *, char __user *, size_t, loff_t *);
static ssize_t device_write(struct file *, const char __user *, size_t, loff_t *);

static struct file_operations fops = {
    .open = device_open,
    .read = device_read,
    .write = device_write,
    .release = device_release,
};

// Sensor simulation thread
static int sensor_thread_fn(void *data)
{
    struct iot_device *dev = (struct iot_device *)data;
    int temp_change, hum_change;
    
    printk(KERN_INFO "IOT_SENSOR: Sensor thread started\n");
    
    while (!kthread_should_stop() && dev->sensor_running) {
        // Simulate sensor readings with small random changes
        get_random_bytes(&temp_change, sizeof(temp_change));
        get_random_bytes(&hum_change, sizeof(hum_change));
        
        temp_change = (temp_change % 21) - 10; // -10 to +10 (i.e., -1.0°C to +1.0°C)
        hum_change = (hum_change % 21) - 10;   // -10 to +10 (i.e., -1.0% to +1.0%)
        
        mutex_lock(&dev->lock);
        dev->temperature += temp_change;
        dev->humidity += hum_change;
        
        // Keep temperature in realistic range: 0°C to 50°C
        if (dev->temperature < 0) dev->temperature = 0;
        if (dev->temperature > 500) dev->temperature = 500;
        
        // Keep humidity in valid range: 0% to 100%
        if (dev->humidity < 0) dev->humidity = 0;
        if (dev->humidity > 1000) dev->humidity = 1000;
        
        mutex_unlock(&dev->lock);
        
        // Sleep for 2 seconds
        msleep(2000);
    }
    
    printk(KERN_INFO "IOT_SENSOR: Sensor thread stopped\n");
    return 0;
}

// Module initialization
static int __init iot_sensor_init(void)
{
    printk(KERN_INFO "IOT_SENSOR: Initializing the IoT Sensor device\n");
    
    // Allocate device structure
    iot_dev = kmalloc(sizeof(struct iot_device), GFP_KERNEL);
    if (!iot_dev) {
        printk(KERN_ALERT "IOT_SENSOR: Failed to allocate memory\n");
        return -ENOMEM;
    }
    
    // Initialize device data
    iot_dev->temperature = 251;  // 25.1°C
    iot_dev->humidity = 567;     // 56.7%
    iot_dev->sensor_running = 1;
    mutex_init(&iot_dev->lock);
    
    // Register character device
    major_number = register_chrdev(0, DEVICE_NAME, &fops);
    if (major_number < 0) {
        printk(KERN_ALERT "IOT_SENSOR: Failed to register a major number\n");
        kfree(iot_dev);
        return major_number;
    }
    printk(KERN_INFO "IOT_SENSOR: Registered with major number %d\n", major_number);
    
    // Register device class (kernel 6.4+ uses single parameter)
    iot_class = class_create(CLASS_NAME);
    if (IS_ERR(iot_class)) {
        unregister_chrdev(major_number, DEVICE_NAME);
        kfree(iot_dev);
        printk(KERN_ALERT "IOT_SENSOR: Failed to register device class\n");
        return PTR_ERR(iot_class);
    }
    printk(KERN_INFO "IOT_SENSOR: Device class registered\n");
    
    // Create device
    iot_device = device_create(iot_class, NULL, MKDEV(major_number, 0), NULL, DEVICE_NAME);
    if (IS_ERR(iot_device)) {
        class_destroy(iot_class);
        unregister_chrdev(major_number, DEVICE_NAME);
        kfree(iot_dev);
        printk(KERN_ALERT "IOT_SENSOR: Failed to create the device\n");
        return PTR_ERR(iot_device);
    }
    printk(KERN_INFO "IOT_SENSOR: Device class created\n");
    
    // Start sensor simulation thread
    iot_dev->sensor_thread = kthread_run(sensor_thread_fn, iot_dev, "iot_sensor_thread");
    if (IS_ERR(iot_dev->sensor_thread)) {
        device_destroy(iot_class, MKDEV(major_number, 0));
        class_destroy(iot_class);
        unregister_chrdev(major_number, DEVICE_NAME);
        kfree(iot_dev);
        printk(KERN_ALERT "IOT_SENSOR: Failed to create sensor thread\n");
        return PTR_ERR(iot_dev->sensor_thread);
    }
    
    printk(KERN_INFO "IOT_SENSOR: Device initialized successfully\n");
    return 0;
}

// Module cleanup
static void __exit iot_sensor_exit(void)
{
    printk(KERN_INFO "IOT_SENSOR: Cleaning up\n");
    
    // Stop sensor thread
    if (iot_dev && iot_dev->sensor_thread) {
        iot_dev->sensor_running = 0;
        kthread_stop(iot_dev->sensor_thread);
    }
    
    // Clean up device
    device_destroy(iot_class, MKDEV(major_number, 0));
    class_destroy(iot_class);
    unregister_chrdev(major_number, DEVICE_NAME);
    
    // Free device structure
    if (iot_dev) {
        mutex_destroy(&iot_dev->lock);
        kfree(iot_dev);
    }
    
    printk(KERN_INFO "IOT_SENSOR: Goodbye\n");
}

// Device open
static int device_open(struct inode *inodep, struct file *filep)
{
    printk(KERN_INFO "IOT_SENSOR: Device opened\n");
    return 0;
}

// Device read
static ssize_t device_read(struct file *filep, char __user *buffer, size_t len, loff_t *offset)
{
    char msg[BUFFER_SIZE];
    int msg_len;
    int temp_int, temp_frac, hum_int, hum_frac;
    
    if (*offset > 0) {
        return 0;  // EOF
    }
    
    mutex_lock(&iot_dev->lock);
    temp_int = iot_dev->temperature / 10;
    temp_frac = iot_dev->temperature % 10;
    hum_int = iot_dev->humidity / 10;
    hum_frac = iot_dev->humidity % 10;
    mutex_unlock(&iot_dev->lock);
    
    msg_len = snprintf(msg, BUFFER_SIZE, "Temperature: %d.%d°C, Humidity: %d.%d%%\n",
                       temp_int, temp_frac, hum_int, hum_frac);
    
    if (len < msg_len) {
        return -EINVAL;
    }
    
    if (copy_to_user(buffer, msg, msg_len)) {
        return -EFAULT;
    }
    
    *offset = msg_len;
    printk(KERN_INFO "IOT_SENSOR: Sent %d characters to user\n", msg_len);
    return msg_len;
}

// Device write
static ssize_t device_write(struct file *filep, const char __user *buffer, size_t len, loff_t *offset)
{
    char command[BUFFER_SIZE];
    int new_temp, new_hum;
    
    if (len >= BUFFER_SIZE) {
        return -EINVAL;
    }
    
    if (copy_from_user(command, buffer, len)) {
        return -EFAULT;
    }
    command[len] = '\0';
    
    // Parse command: "SET_TEMP:250" or "SET_HUM:600"
    if (sscanf(command, "SET_TEMP:%d", &new_temp) == 1) {
        if (new_temp >= 0 && new_temp <= 500) {
            mutex_lock(&iot_dev->lock);
            iot_dev->temperature = new_temp;
            mutex_unlock(&iot_dev->lock);
            printk(KERN_INFO "IOT_SENSOR: Temperature set to %d\n", new_temp);
        } else {
            printk(KERN_WARNING "IOT_SENSOR: Invalid temperature value\n");
            return -EINVAL;
        }
    } else if (sscanf(command, "SET_HUM:%d", &new_hum) == 1) {
        if (new_hum >= 0 && new_hum <= 1000) {
            mutex_lock(&iot_dev->lock);
            iot_dev->humidity = new_hum;
            mutex_unlock(&iot_dev->lock);
            printk(KERN_INFO "IOT_SENSOR: Humidity set to %d\n", new_hum);
        } else {
            printk(KERN_WARNING "IOT_SENSOR: Invalid humidity value\n");
            return -EINVAL;
        }
    } else {
        printk(KERN_WARNING "IOT_SENSOR: Unknown command\n");
        return -EINVAL;
    }
    
    return len;
}

// Device release
static int device_release(struct inode *inodep, struct file *filep)
{
    printk(KERN_INFO "IOT_SENSOR: Device closed\n");
    return 0;
}

module_init(iot_sensor_init);
module_exit(iot_sensor_exit);