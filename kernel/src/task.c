#include <limits.h>

#include "task.h"
#include "spinlock.h"
#include "memory.h"

#define MAX_TASK_ID INT_MAX
#define MAX_TASKS 4096

struct sched {
    struct intrlock lock;

    task_id_t next_id;
    struct rbtree id_tree;

    struct linkedlist ready_queue;

    struct task* current;
    struct task tasks[MAX_TASKS];
};

static struct sched g_sched;

static void kern_task_init(void) {
    struct task* task = &g_sched.tasks[0];
    task->id = 1;
    task->stack = NULL;
    task->stack_size = 0;

    rbtree_insert(&g_sched.id_tree, &task->id_node);

    g_sched.current = task;
}

void sched_init(void) {
    intrlock_init(&g_sched.lock);

    g_sched.next_id = 2;
    rbtree_init(&g_sched.id_tree);

    linkedlist_init(&g_sched.ready_queue);

    kern_task_init();
}

task_id_t task_create(void (*entry)(void*), void* arg, size_t stack_size) {
    intrlock_acquire(&g_sched.lock);

    if (g_sched.next_id == MAX_TASK_ID) {
        goto fail;
    }

    struct task* task = NULL;
    for (size_t i = 0; i < MAX_TASKS; i++) {
        if (g_sched.tasks[i].id == 0) {
            task = &g_sched.tasks[i];
            break;
        }
    }

    if (!task) {
        goto fail;
    }

    struct slice stack = dynmem_alloc(stack_size);
    if (!stack.ptr) {
        goto fail;
    }

    task->id = g_sched.next_id++;
    task->stack = stack.ptr;
    task->stack_size = stack.length;
    rbtree_insert(&g_sched.id_tree, &task->id_node);

    context_init(&task->ctx, (uintptr_t)entry, stack.ptr, stack.length, (uintptr_t)arg);

    linkedlist_insert(&g_sched.ready_queue, &task->queue_link);

    task_id_t id = task->id;
    if (0) {
fail:
        id = INVALID_TASK_ID;
    }

    intrlock_release(&g_sched.lock);
    return id;
}

task_id_t task_current_id(void) {
    intrlock_acquire(&g_sched.lock);
    task_id_t id = g_sched.current->id;
    intrlock_release(&g_sched.lock);
    return id;
}
