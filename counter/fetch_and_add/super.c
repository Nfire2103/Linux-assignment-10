#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/init.h>
#include <linux/kthread.h>
#include <linux/delay.h>

struct lock {
    int ticket;
    int turn;
};

int counter;
struct lock counter_lock;
struct task_struct *thread1, *thread2, *thread3, *thread4;

void init_lock(struct lock *lock_v)
{
    lock_v->ticket = 0;
    lock_v->turn = 0;
}

void acquire(struct lock *lock_v)
{
    int myturn = __sync_fetch_and_add(&lock_v->ticket, 1);
    while(lock_v->turn != myturn);
}

void release(struct lock *lock_v)
{
    lock_v->turn = lock_v->turn + 1;
}

static int fetch_and_add_function(void *data)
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

static int __init fetch_and_add_module_init(void)
{
    printk(KERN_INFO "%s: Entering Fetch and Add Module!\n", __func__);
    counter = 0;
    init_lock(&counter_lock);
    thread1 = kthread_run(fetch_and_add_function, NULL, "fetch_and_add_function");
    thread2 = kthread_run(fetch_and_add_function, NULL, "fetch_and_add_function");
    thread3 = kthread_run(fetch_and_add_function, NULL, "fetch_and_add_function");
    thread4 = kthread_run(fetch_and_add_function, NULL, "fetch_and_add_function");
    return 0;
}

static void __exit fetch_and_add_module_cleanup(void)
{
    kthread_stop(thread1);
    kthread_stop(thread2);
    kthread_stop(thread3);
    kthread_stop(thread4);
	printk(KERN_INFO "%s: Exiting Fetch and Add Module!\n", __func__);
}

MODULE_LICENSE("GPL");

module_init(fetch_and_add_module_init)
module_exit(fetch_and_add_module_cleanup)
