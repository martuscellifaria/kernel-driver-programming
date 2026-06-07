#include "asm-generic/errno-base.h"
#include "linux/container_of.h"
#include "linux/device/class.h"
#include "linux/gfp_types.h"
#include "linux/init.h"
#include "linux/kern_levels.h"
#include "linux/types.h"
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/uaccess.h>
#include <linux/version.h>
#include <linux/cdev.h>
#include <linux/fs.h>
#include <linux/device.h>
#include <linux/mutex.h>
#include <linux/slab.h>

#define DEVICE_NAME "mydevice"
#define BUFFER_SIZE 1024

struct mydev_state {
    char *buffer;
    size_t size;
    struct cdev cdev;
    struct mutex lock;
    dev_t dev_num;
};

static struct mydev_state *dev_state;
static struct class *dev_class;

static int mydev_open(struct inode *inode, struct file *file) {
    struct mydev_state *dev = container_of(inode->i_cdev, struct mydev_state, cdev);
    file->private_data = dev;
    printk(KERN_INFO "MyDev Device Opened\n");
    return 0;
}

static ssize_t mydev_read(struct file *file, char __user *user_buf,
	size_t count, loff_t *ppos) {
    struct mydev_state *dev = file->private_data;
    ssize_t retval = 0;
    if (mutex_lock_interruptible(&dev->lock)) {
	return -ERESTARTSYS;
    }
    if (*ppos >= dev->size) {
	goto out;
    }
    if (*ppos + count > dev->size) {
	count = dev->size + *ppos;
    }
    if (copy_to_user(user_buf, dev->buffer + *ppos, count)) {
	retval = -EFAULT;
	goto out;
    }

    *ppos += count;
    retval = count;
    printk(KERN_INFO "MyDev Read %zu bytes from position %lld\n", count, *ppos - count);

out:
    mutex_unlock(&dev->lock);
    return retval;
}

static ssize_t mydev_write(struct file *file, const char __user *user_buffer,
	size_t count, loff_t *ppos) {
    struct mydev_state *dev = file->private_data;
    ssize_t retval = 0;

    if (mutex_lock_interruptible(&dev->lock)) {
	return -ERESTARTSYS;
    }
    *ppos = 0;
    if (count > BUFFER_SIZE) {
	count = BUFFER_SIZE;
    }
    if (copy_from_user(dev->buffer, user_buffer, count)) {
	retval = -EFAULT;
	goto out;
    }
    dev->size = count;
    retval = count;

    printk(KERN_INFO "MyDev: Wrote %zu bytes\n", count);

out:
    mutex_unlock(&dev->lock);
    return retval;
}

static int mydev_release(struct inode *inode, struct file *file) {
    printk(KERN_INFO "MyDev: Device closed");
    return 0;
}

static const struct file_operations mydev_fops = {
    .owner = THIS_MODULE,
    .open = mydev_open,
    .read = mydev_read,
    .write = mydev_write,
    .release = mydev_release,
};

static int __init chardev_init(void) {
    int ret;
    dev_state = kzalloc(sizeof(*dev_state), GFP_KERNEL);
    
    if (!dev_state) {
	return -ENOMEM;
    }
    dev_state->buffer = kzalloc(BUFFER_SIZE, GFP_KERNEL);
    
    if (!dev_state->buffer) {
	kfree(dev_state);
	return -ENOMEM;
    }
    
    mutex_init(&dev_state->lock);
    ret = alloc_chrdev_region(&dev_state->dev_num, 0, 1, DEVICE_NAME);
    
    if (ret < 0) {
	printk(KERN_ERR "MyDev: failed to allocate device number.\n");
	goto err_buffer;
    }
    
    printk(KERN_INFO "MyDev Major %d, Minor %d\n", MAJOR(dev_state->dev_num), MINOR(dev_state->dev_num));
    
    cdev_init(&dev_state->cdev, &mydev_fops);
    ret = cdev_add(&dev_state->cdev, dev_state->dev_num, 1);
    
    if (ret < 0) {
	printk(KERN_ERR "MyDev: failed to add cdev.\n");
	goto err_chrdev;
    }

    dev_class = class_create(DEVICE_NAME);
    if (IS_ERR(dev_class)) {
	ret = PTR_ERR(dev_class);
	printk(KERN_ERR "MyDev: failed to create dev_class.\n");
	goto err_cdev;
    }

    if (IS_ERR(device_create(dev_class, NULL, dev_state->dev_num, NULL, DEVICE_NAME))) {
	ret = PTR_ERR(dev_class);
	printk(KERN_ERR "MyDev: failed to create device.\n");
	goto err_class;
    }

    printk(KERN_INFO "MyDev created!\n");
    return 0;

err_class:
    class_destroy(dev_class);
err_cdev:
    cdev_del(&dev_state->cdev);
err_chrdev:
    unregister_chrdev_region(dev_state->dev_num, 1);
err_buffer:
    kfree(dev_state->buffer);
    kfree(dev_state);
    return ret;
}

static void __exit chardev_exit(void) {
    device_destroy(dev_class, dev_state->dev_num);
    class_destroy(dev_class);
    cdev_del(&dev_state->cdev);
    unregister_chrdev_region(dev_state->dev_num, 1);
    kfree(dev_state->buffer);
    kfree(dev_state);
    printk(KERN_INFO "MyDev: device removed.\n");
}



module_init(chardev_init);
module_exit(chardev_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("My first kernel device (char device).");
