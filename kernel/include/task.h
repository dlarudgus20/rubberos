#pragma once

#include <stddef.h>
#include <stdint.h>
#include <collections/rbtree.h>
#include <collections/linkedlist.h>

#include "arch/context.h"

typedef int task_id_t;

#define INVALID_TASK_ID -1

struct task {
    union {
        task_id_t id;
        struct rbtree_node id_node;
    };

    struct linkedlist_link queue_link;

    struct context ctx;
    void* stack;
    size_t stack_size;
};

void sched_init(void);
