#include <linux/module.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/miscdevice.h>
#include <linux/slab.h>
#include <linux/types.h>

#define KERNEL_MODULE_DEVICE_NAME "hello_misc"
#define MAX_KERNEL_BUFFER_SIZE 128

// Structure to hold kernel module data
struct kernel_module_data {
    char data_buffer[MAX_KERNEL_BUFFER_SIZE];
    size_t bytes_stored;
    struct mutex buffer_access_lock;
};

// Read data from the kernel module buffer
static ssize_t kernel_module_read(struct file *file, char __user *user_buffer, size_t count, loff_t *file_position) {
    struct kernel_module_data *data = file->private_data;
    size_t bytes_to_read;

    // Acquire lock for safe buffer access
    if (mutex_lock_interruptible(&data->buffer_access_lock))
        return -ERESTARTSYS;

    // Determine how many bytes to read (avoiding going past stored data)
    bytes_to_read = min(count, data->bytes_stored - *file_position);

    // Update file position BEFORE copying to user space
    *file_position += bytes_to_read;
    if (copy_to_user(user_buffer, data->data_buffer + *file_position, bytes_to_read)) {
        bytes_to_read = -EFAULT; // Error during copy
        *file_position -= bytes_to_read; // Revert file position
    }

    mutex_unlock(&data->buffer_access_lock);
    return bytes_to_read;
}

// Write data to the kernel module buffer
static ssize_t kernel_module_write(struct file *file, const char __user *user_buffer, size_t count, loff_t *file_position) {
    struct kernel_module_data *data = file->private_data;
    size_t bytes_to_write;

    if (mutex_lock_interruptible(&data->buffer_access_lock))
        return -ERESTARTSYS;

    // Prevent buffer overflow
    bytes_to_write = min(count, MAX_KERNEL_BUFFER_SIZE - data->bytes_stored);

    if (copy_from_user(data->data_buffer + data->bytes_stored, user_buffer, bytes_to_write)) {
        bytes_to_write = -EFAULT;
    } else {
        data->bytes_stored += bytes_to_write;
        *file_position = data->bytes_stored; // Update file position
    }

    mutex_unlock(&data->buffer_access_lock);
    return bytes_to_write;
}

// Function pointer for the open function (declare it first)
static int (*kernel_module_open_ptr)(struct inode *, struct file *) = NULL;

// File operations for the kernel module device (new structure)
static const struct file_operations kernel_module_fops = {
    .owner = THIS_MODULE,
    .read = kernel_module_read,
    .write = kernel_module_write,
    .open = kernel_module_open_ptr, // Assign the function pointer
};

// Misc device structure for the kernel module
static struct miscdevice kernel_module_device = {
    .minor = MISC_DYNAMIC_MINOR,
    .name = KERNEL_MODULE_DEVICE_NAME,
    .fops = &kernel_module_fops,
};

// Open function to set private_data
static int kernel_module_open(struct inode *inode, struct file *file) {
    file->private_data = kernel_module_device.this_device->driver_data;
    return 0;
}

// Initialization function for the kernel module
static int __init kernel_module_init(void) {
    int ret;
    struct kernel_module_data *data;

    ret = misc_register(&kernel_module_device);
    if (ret) {
        pr_err("Failed to register %s device\n", KERNEL_MODULE_DEVICE_NAME);
        return ret;
    }

    data = kzalloc(sizeof(*data), GFP_KERNEL);
    if (!data) {
        misc_deregister(&kernel_module_device);
        return -ENOMEM;
    }

    mutex_init(&data->buffer_access_lock);

    memset(data->data_buffer, 0, MAX_KERNEL_BUFFER_SIZE);
    // Initialize buffer with "oh hai"
    strlcpy(data->data_buffer, "oh hai", sizeof(data->data_buffer));
    data->bytes_stored = strlen(data->data_buffer);

    // Store data in the device structure (using correct member)
    kernel_module_device.this_device->driver_data = data;

    // Assign the open function pointer after kernel_module_device is defined
    kernel_module_open_ptr = kernel_module_open;

    pr_info("%s device registered\n", KERNEL_MODULE_DEVICE_NAME);
    return 0;
}

// Exit function for the kernel module
static void __exit kernel_module_exit(void) {
    misc_deregister(&kernel_module_device);

    // Free data (using correct member)
    kfree(kernel_module_device.this_device->driver_data);

    pr_info("%s device unregistered\n", KERNEL_MODULE_DEVICE_NAME);
}

module_init(kernel_module_init);
module_exit(kernel_module_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Your Name");
MODULE_DESCRIPTION("Hello World misc device kernel module (with write)");
