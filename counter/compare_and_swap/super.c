#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/init.h>
#include <linux/kthread.h>
#include <linux/delay.h>

struct lock {
    int held;
};

int counter;
struct lock counter_lock;
struct task_struct *thread1, *thread2, *thread3, *thread4;

void init_lock(struct lock *lock_v)
{
    lock_v->held = 0;
}

void acquire(struct lock *lock_v)
{
    while(__sync_val_compare_and_swap(&lock_v->held, 0, 1));
}

void release(struct lock *lock_v)
{
    __sync_lock_test_and_set(&lock_v->held, 0);
}

static int compare_and_swap_function(void *data)
{
    while(!kthread_should_stop()) {
        acquire(&counter_lock);
        counter++;
        printk(KERN_INFO "pid[%u] %s: counter: %d\n", current->pid, __func__, counter);
        release(&counter_lock);
        msleep(500);
    }
    do_exit(0);
}

static int __init compare_and_swap_module_init(void)
{
    printk(KERN_INFO "%s: Entering Compare and Swap Module!\n", __func__);
    counter = 0;
    init_lock(&counter_lock);
    thread1 = kthread_run(compare_and_swap_function, NULL, "compare_and_swap_function");
    thread2 = kthread_run(compare_and_swap_function, NULL, "compare_and_swap_function");
    thread3 = kthread_run(compare_and_swap_function, NULL, "compare_and_swap_function");
    thread4 = kthread_run(compare_and_swap_function, NULL, "compare_and_swap_function");
    return 0;
}

static void __exit compare_and_swap_module_cleanup(void)
{
    kthread_stop(thread1);
    kthread_stop(thread2);
    kthread_stop(thread3);
    kthread_stop(thread4);
	printk(KERN_INFO "%s: Exiting Compare and Swap Module!\n", __func__);
}

MODULE_LICENSE("GPL");

module_init(compare_and_swap_module_init)
module_exit(compare_and_swap_module_cleanup)
