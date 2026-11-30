/*
 * A simple Linux character device driver.
 *
 * This driver creates /dev/mychardev and supports reading from it.
 *
 * Usage:
 *   cat /dev/mychardev
 *
 * The device supports read operations only. Writing to the device
 * is not supported because no write() operation is implemented.
 *
 * To build and load:
 *   make
 *   sudo insmod mychardev.ko
 *
 * To unload:
 *   sudo rmmod mychardev
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/uaccess.h>

#define DEVICE_NAME "mychardev"
#define CLASS_NAME  "mychardev_class"

static dev_t dev_number;
static struct cdev my_cdev;
static struct class *my_class;
static struct device *my_device;

static const char message[] = "Hello from my character device!\n";

static int my_open(struct inode *inode, struct file *file)
{
    pr_info("mychardev: device opened\n");
    return 0;
}

static ssize_t my_read(struct file *file, char __user *buffer,
                       size_t count, loff_t *offset)
{
    return simple_read_from_buffer(buffer, count, offset,
                                   message, sizeof(message) - 1);
}

static int my_release(struct inode *inode, struct file *file)
{
    pr_info("mychardev: device closed\n");
    return 0;
}

static const struct file_operations my_fops = {
    .owner   = THIS_MODULE,
    .open    = my_open,
    .read    = my_read,
    .release = my_release,
};

static int __init mychardev_init(void)
{
    int ret;

    /* Allocate one major/minor number */
    ret = alloc_chrdev_region(&dev_number, 0, 1, DEVICE_NAME);
    if (ret < 0)
        return ret;

    pr_info("mychardev: major=%d, minor=%d\n",
            MAJOR(dev_number), MINOR(dev_number));

    /* Initialize and register the character device */
    cdev_init(&my_cdev, &my_fops);
    my_cdev.owner = THIS_MODULE;

    ret = cdev_add(&my_cdev, dev_number, 1);
    if (ret < 0)
        goto err_unregister;

    /* Create a device class */
    my_class = class_create(CLASS_NAME);
    if (IS_ERR(my_class)) {
        ret = PTR_ERR(my_class);
        goto err_cdev;
    }

    /* Create /dev/mychardev */
    my_device = device_create(my_class, NULL, dev_number,
                              NULL, DEVICE_NAME);
    if (IS_ERR(my_device)) {
        ret = PTR_ERR(my_device);
        goto err_class;
    }

    pr_info("mychardev: module loaded\n");
    return 0;

err_class:
    class_destroy(my_class);
err_cdev:
    cdev_del(&my_cdev);
err_unregister:
    unregister_chrdev_region(dev_number, 1);
    return ret;
}

static void __exit mychardev_exit(void)
{
    device_destroy(my_class, dev_number);
    class_destroy(my_class);
    cdev_del(&my_cdev);
    unregister_chrdev_region(dev_number, 1);

    pr_info("mychardev: module unloaded\n");
}

module_init(mychardev_init);
module_exit(mychardev_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("A simple character device driver");
MODULE_AUTHOR("Linux Device Driver Demo");
