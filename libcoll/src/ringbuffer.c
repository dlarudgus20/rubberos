#include <freec/string.h>
#include <freec/assert.h>

#include "collections/ringbuffer.h"

void ringbuffer_init(struct ringbuffer* rb, void* buffer, size_t maxlen) {
    rb->buffer = buffer;
    rb->head = 0;
    rb->tail = 0;
    rb->count = 0;
    rb->maxlen = maxlen;
}

bool ringbuffer_is_full(struct ringbuffer* rb) {
    return rb->count == rb->maxlen;
}

bool ringbuffer_is_empty(struct ringbuffer* rb) {
    return rb->count == 0;
}

size_t ringbuffer_push_index(struct ringbuffer* rb) {
    assert(rb->count < rb->maxlen, "ringbuffer is full");

    size_t last = rb->tail;
    rb->tail += 1;
    if (rb->tail == rb->maxlen) {
        rb->tail = 0;
    }
    rb->count += 1;
    return last;
}

size_t ringbuffer_pop_index(struct ringbuffer* rb) {
    assert(rb->count > 0, "ringbuffer is empty");

    size_t first = rb->head;
    rb->head += 1;
    if (rb->head == rb->maxlen) {
        rb->head = 0;
    }
    rb->count -= 1;
    return first;
}

size_t ringbuffer_at_index(struct ringbuffer* rb, size_t idx) {
    assert(idx < rb->count, "index out of range");
    return (rb->head + idx) % rb->maxlen;
}

size_t ringbuffer_push_force_index(struct ringbuffer* rb) {
    if (rb->count == rb->maxlen) {
        rb->head += 1;
        if (rb->head == rb->maxlen) {
            rb->head = 0;
        }
    } else {
        rb->count += 1;
    }

    size_t at = rb->tail;
    rb->tail += 1;
    if (rb->tail == rb->maxlen) {
        rb->tail = 0;
    }

    return at;
}

static size_t insert_front_force(struct ringbuffer* rb) {
    if (rb->count != rb->maxlen) {
        rb->head = rb->head == 0 ? rb->maxlen - 1 : rb->head - 1;
        rb->count += 1;
    }
    return rb->head;
}

static size_t scroll_down(struct ringbuffer* rb, size_t end, size_t elem_size) {
    // [head, end) is not empty

    //   H---i---T
    // --i---T   H--
    // --T   H---i--

    size_t i0 = rb->head;
    size_t i1 = rb->head + end;
    if (i1 <= rb->maxlen) {
        if (i0 == 0) {
            memmove(rb->buffer + (rb->maxlen - 1) * elem_size, rb->buffer, elem_size);
            i0 = 1;
            rb->head = rb->maxlen - 1;
        } else {
            rb->head -= 1;
        }
        memmove(rb->buffer + (i0 - 1) * elem_size, rb->buffer + i0 * elem_size, (i1 - i0) * elem_size);
        return i1 - 1;
    } else {
        size_t i2 = i1 - rb->maxlen;
        rb->head -= 1;
        memmove(rb->buffer + (i0 - 1) * elem_size, rb->buffer + i0 * elem_size, (rb->maxlen - i0) * elem_size);
        memmove(rb->buffer + (rb->maxlen - 1) * elem_size, rb->buffer, elem_size);
        memmove(rb->buffer, rb->buffer + elem_size, (i2 - 1) * elem_size);
        return i2 - 1;
    }
}

static size_t scroll_up(struct ringbuffer* rb, size_t begin, size_t elem_size) {
    // [begin, end) is not empty

    //   H---i---T
    // --i---T   H--
    // --T   H---i--

    size_t i2 = rb->tail;
    size_t i1 = rb->head + begin;

    if (i1 <= rb->maxlen) {
        if (i2 == rb->maxlen) {
            memmove(rb->buffer, rb->buffer + (i2 - 1) * elem_size, elem_size);
            i2 -= 1;
            rb->tail = 0;
        } else {
            rb->tail += 1;
        }
        memmove(rb->buffer + (i1 + 1) * elem_size, rb->buffer + i1 * elem_size, (i2 - i1) * elem_size);
        return i1;
    } else {
        size_t i0 = i1 - rb->maxlen;
        rb->tail += 1;
        memmove(rb->buffer, rb->buffer + (i2 - 1) * elem_size, elem_size);
        memmove(rb->buffer + (i0 + 1) * elem_size, rb->buffer, (i2 - 1) * elem_size);
        memmove(rb->buffer + (i1 + 1) * elem_size, rb->buffer + i1 * elem_size, (rb->maxlen - i1) * elem_size);
        return i0;
    }
}

size_t ringbuffer_insert_force_index(struct ringbuffer* rb, size_t idx, size_t elem_size) {
    assert(idx <= rb->count, "index out of range");

    if (idx == rb->count) {
        return ringbuffer_push_force_index(rb);
    } else if (idx == 0) {
        return insert_front_force(rb);
    } else {
        if (rb->count == rb->maxlen) {
            idx -= 1;
            if (idx == 0) {
                return insert_front_force(rb);
            }
            ringbuffer_pop_index(rb);
        }
        rb->count += 1;

        if (idx < rb->count / 2) {
            return scroll_down(rb, idx, elem_size);
        } else {
            return scroll_up(rb, idx, elem_size);
        }
    }
}
