#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>

MODULE_LICENSE("BSD");
MODULE_AUTHOR("ALEX");
MODULE_DESCRIPTION("MY MODULE");

static int __init hello_init(void) {
    printk(KERN_INFO "Hello from Kernel Space\n");
    printk(KERN_INFO "Current Process: %s (PID: %d)\n", current->comm, current->pid);
    return 0;
}

static void __exit hello_exit(void) {
    printk(KERN_INFO "Goodbye from Kernel Space\n");
}

module_init(hello_init);
module_exit(hello_exit);
