#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/init.h>
#include <linux/kthread.h>
#include <linux/delay.h>
#include <linux/slab.h>

#include "../calclock.h"

spinlock_t lock;

struct my_node {
    struct list_head entry;
    int data;
};

struct list_head my_list;

static int thread_id1 = 1;
static int thread_id2 = 2;
static int thread_id3 = 3;
static int thread_id4 = 4;
struct task_struct *thread1, *thread2, *thread3, *thread4;

unsigned long long insert_time = 0;
unsigned long long insert_count = 0;
unsigned long long search_time = 0;
unsigned long long search_count = 0;
unsigned long long delete_time = 0;
unsigned long long delete_count = 0;

void set_iter_range(int thread_id, int range_bound[])
{
    if (thread_id == thread_id1) {
        range_bound[0] = 0;
        range_bound[1] = 249999;
    } else if (thread_id == thread_id2) {
        range_bound[0] = 250000;
        range_bound[1] = 499999;
    } else if (thread_id == thread_id3) {
        range_bound[0] = 500000;
        range_bound[1] = 749999;
    } else {
        range_bound[0] = 750000;
        range_bound[1] = 999999;
    }
}

void *add_to_list(int thread_id, int range_bound[])
{
    struct timespec localclock[2];
    struct my_node *first;
    struct my_node *new;
    int i;

    printk(KERN_INFO "thread #%d range: %d ~ %d\n", 
        thread_id, range_bound[0], range_bound[1]);
    spin_lock(&lock);
    for(i = range_bound[0]; i <= range_bound[1]; i++) {
        getrawmonotonic(&localclock[0]);

        new = kmalloc(sizeof(struct my_node), GFP_KERNEL);
        if (i == range_bound[0])
            first = new;
        new->data = i;
        list_add(&new->entry, &my_list);

        getrawmonotonic(&localclock[1]);
        calclock(localclock, &insert_time, &insert_count);
    }
    spin_unlock(&lock);
    return first;
}

int search_list(int thread_id, void *data, int range_bound[])
{
    struct timespec localclock[2];
    struct my_node *cur = (struct my_node *) data, *tmp;
    int i = -1;
    int res = -1;

    printk(KERN_INFO "thread #%d searched range: %d ~ %d\n",
        thread_id, range_bound[0], range_bound[1]);
    spin_lock(&lock);
    list_for_each_entry(tmp, &my_list, entry) {
        i++;
        if (tmp->data < range_bound[0] || tmp->data > range_bound[1])
            continue;
        getrawmonotonic(&localclock[0]);

        if (tmp == cur)
            res = i;

        getrawmonotonic(&localclock[1]);
        calclock(localclock, &search_time, &search_count);
    }
    spin_unlock(&lock);
    return res;
}

int delete_from_list(int thread_id, int range_bound[])
{
    struct my_node *cur, *tmp;
    struct timespec localclock[2];
    
    printk(KERN_INFO "thread #%d deleted range: %d ~ %d\n",
        thread_id, range_bound[0], range_bound[1]);
    spin_lock(&lock);
    list_for_each_entry_safe(cur, tmp, &my_list, entry) {
        if (cur->data < range_bound[0] || cur->data > range_bound[1])
            continue;
        getrawmonotonic(&localclock[0]);
    
        list_del(&cur->entry);
        kfree(cur);

        getrawmonotonic(&localclock[1]);
        calclock(localclock, &delete_time, &delete_count);
    }
    spin_unlock(&lock);
    return 0;
}

static int work_fn(void *data)
{
    int range_bound[2];
    int thread_id = *(int*) data;
    void *ret;

    set_iter_range(thread_id, range_bound);
    ret = add_to_list(thread_id, range_bound);
    search_list(thread_id, ret, range_bound);
    delete_from_list(thread_id, range_bound);
    
    while(!kthread_should_stop()) {
        msleep(500);
    }
    printk(KERN_INFO "thread #%d stopped!\n", thread_id);
    
    return 0;
}

static int __init spinlock_module_init(void)
{
    printk(KERN_INFO "%s: Entering Spinlock Module!\n", __func__);
    spin_lock_init(&lock);
    INIT_LIST_HEAD(&my_list);
    thread1 = kthread_run(work_fn, &thread_id1, "work_fn");
    thread2 = kthread_run(work_fn, &thread_id2, "work_fn");
    thread3 = kthread_run(work_fn, &thread_id3, "work_fn");
    thread4 = kthread_run(work_fn, &thread_id4, "work_fn");
    return 0;
}

static void __exit spinlock_module_cleanup(void)
{
    printk(KERN_INFO "%s: Spinlock linked list insert time: %llu ns, count: %llu\n",
        __func__, insert_time, insert_count);
    printk(KERN_INFO "%s: Spinlock linked list search time: %llu ns, count: %llu\n",
        __func__, search_time, search_count);
    printk(KERN_INFO "%s: Spinlock linked list delete time: %llu ns, count: %llu\n",
        __func__, delete_time, delete_count);
    kthread_stop(thread1);
    kthread_stop(thread2);
    kthread_stop(thread3);
    kthread_stop(thread4);
	printk(KERN_INFO "%s: Exiting Spinlock Module!\n", __func__);
}

MODULE_LICENSE("GPL");

module_init(spinlock_module_init)
module_exit(spinlock_module_cleanup)
