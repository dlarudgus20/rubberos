#pragma once

#include <stddef.h>
#include <stdbool.h>

struct ringbuffer {
    char* buffer;
    size_t head;
    size_t tail;
    size_t count;
    size_t maxlen;
};

void ringbuffer_init(struct ringbuffer* rb, void* buffer, size_t maxlen);
bool ringbuffer_is_full(struct ringbuffer* rb);
bool ringbuffer_is_empty(struct ringbuffer* rb);

size_t ringbuffer_push_index(struct ringbuffer* rb);
size_t ringbuffer_pop_index(struct ringbuffer* rb);
size_t ringbuffer_at_index(struct ringbuffer* rb, size_t idx);

size_t ringbuffer_push_force_index(struct ringbuffer* rb);
size_t ringbuffer_insert_force_index(struct ringbuffer* rb, size_t idx, size_t elem_size);

#define ringbuffer_push(rb, type, val) \
    (*(type*)((rb)->buffer + ringbuffer_push_index(rb) * sizeof(type)) = (val))
#define ringbuffer_pop(rb) \
    ((void)ringbuffer_pop_index(rb))
#define ringbuffer_pop_value(rb, type) \
    (*(type*)((rb)->buffer + ringbuffer_pop_index(rb) * sizeof(type)))
#define ringbuffer_at(rb, type, idx) \
    (*(type*)((rb)->buffer + ringbuffer_at_index(rb, idx) * sizeof(type)))

#define ringbuffer_push_force(rb, type, val) \
    (*(type*)((rb)->buffer + ringbuffer_push_force_index(rb) * sizeof(type)) = (val))
#define ringbuffer_insert_force(rb, idx, type, val) \
    (*(type*)((rb)->buffer + ringbuffer_insert_force_index(rb, idx, sizeof(type)) * sizeof(type)) = (val))
