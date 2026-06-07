#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>

static int my_integer = 35;
static char* my_string = "Hey Alex";

module_param(my_integer, int, 0644);
MODULE_PARM_DESC(my_integer, "An integer param");
module_param(my_string, charp, 0644);
MODULE_PARM_DESC(my_string, "A string param");

static int my_array[4] = {1, 2, 3, 4};
static int array_count = 4;
module_param_array(my_array, int, &array_count, 0644);
MODULE_PARM_DESC(my_array, "An array param");

MODULE_LICENSE("BSD");
MODULE_AUTHOR("ALEX");
MODULE_DESCRIPTION("MY MODULE");

static int __init params_init(void) {
    int i;
    printk(KERN_INFO "Parameters demo loaded\n");
    printk(KERN_INFO "my_integer = %d", my_integer);
    printk(KERN_INFO "my_string = %s", my_string);
    printk(KERN_INFO "my_array = ");
    for (i=0; i < array_count; i++) {
	printk(KERN_CONT "%d ", my_array[i]);
    }
    printk(KERN_CONT "\n ");
    return 0;
}

static void __exit params_exit(void) {
    printk(KERN_INFO "Params demo unloaded\n");
}

module_init(params_init);
module_exit(params_exit);
