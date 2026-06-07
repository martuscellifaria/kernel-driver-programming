#include "asm-generic/errno-base.h"
#include "linux/cpumask.h"
#include "linux/types.h"
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/uaccess.h>
#include <linux/version.h>

#define PROCFS_NAME "myproc"
#define BUFFER_SIZE 1024
MODULE_LICENSE("GPL");
static struct proc_dir_entry *proc_entry;
static char kernel_buffer[BUFFER_SIZE];
static int procfs_counter = 0;

static ssize_t procfs_read(struct file *file, char __user *user_buf,
	size_t count, loff_t *ppos) {
    int len;
    static int finished = 0;
    if (finished) {
	finished = 0;
	return 0;
    }
    finished = 1;

    len = snprintf(kernel_buffer, 
	    BUFFER_SIZE,
	    "Kernel counter: %d\n"
	    "Current process: %s (PID %d)\n"
	    "Number of CPU Cores: %d",
	    procfs_counter++,
	    current->comm,
	    current->pid,
	    num_online_cpus());

    if (copy_to_user(user_buf, kernel_buffer, len)) {
	return -EFAULT;
    }

    *ppos = len;
    return len;
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5,6,0)
static const struct proc_ops proc_fops = {
    .proc_read = procfs_read,
};
#else
static const struct file_operations proc_fops = {
    .owner = THIS_MODULE,
    .read = procfs_read
};
#endif

static int __init procfs_init(void) {
    proc_entry = proc_create(
	    PROCFS_NAME,
	    0444,
	    NULL,
	    &proc_fops);
    
    if (!proc_entry) {
	printk(KERN_ERR "Failed to create /proc/%s\n", PROCFS_NAME);
	return -ENOMEM;
    }
    printk(KERN_INFO "/proc/%s created\n", PROCFS_NAME);
    return 0;
}

static void __exit procfs_exit(void) {
    remove_proc_entry(PROCFS_NAME, NULL);
    printk(KERN_INFO "/proc/%s removed\n", PROCFS_NAME);
}

module_init(procfs_init);
module_exit(procfs_exit);

