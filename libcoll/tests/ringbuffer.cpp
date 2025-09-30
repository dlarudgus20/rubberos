#include <gtest/gtest.h>

extern "C" {
#include "collections/ringbuffer.h"
}

#include <stdexcept>

struct testbuffer {
    void* buffer;
    ringbuffer rb;
    explicit testbuffer(size_t buffer_size, size_t maxlen) {
        buffer = malloc(buffer_size);
        memset(buffer, 0xee, buffer_size);
        if (!buffer) {
            throw std::bad_alloc();
        }
        ringbuffer_init(&rb, buffer, maxlen);
    }
    ~testbuffer() {
        free(buffer);
    }
    ringbuffer* get() {
        return &rb;
    }
    ringbuffer* operator ->() {
        return &rb;
    }
};

TEST(ringbuffer_test, initializes_correctly) {
    testbuffer rb(5 * sizeof(int), 5);
    EXPECT_EQ(rb->buffer, rb.buffer);
    EXPECT_EQ(rb->head, 0);
    EXPECT_EQ(rb->tail, 0);
    EXPECT_EQ(rb->count, 0);
    EXPECT_EQ(rb->maxlen, 5);
    EXPECT_TRUE(ringbuffer_is_empty(rb.get()));
    EXPECT_FALSE(ringbuffer_is_full(rb.get()));
}

TEST(ringbuffer_test, push_and_pop_single_element) {
    testbuffer rb(5 * sizeof(int), 5);

    ringbuffer_push(rb.get(), int, 42);
    EXPECT_EQ(rb->count, 1);
    EXPECT_FALSE(ringbuffer_is_empty(rb.get()));

    int val = ringbuffer_pop_value(rb.get(), int);
    EXPECT_EQ(val, 42);
    EXPECT_EQ(rb->count, 0);
    EXPECT_TRUE(ringbuffer_is_empty(rb.get()));
}

TEST(ringbuffer_test, fills_to_capacity) {
    testbuffer rb(5 * sizeof(int), 5);

    for (int i = 0; i < 5; i++) {
        ringbuffer_push(rb.get(), int, i);
    }

    EXPECT_TRUE(ringbuffer_is_full(rb.get()));
    EXPECT_EQ(rb->count, 5);
}

TEST(ringbuffer_test, wraps_around_correctly) {
    testbuffer rb(5 * sizeof(int), 5);

    // Fill buffer
    for (int i = 0; i < 5; i++) {
        ringbuffer_push(rb.get(), int, i);
    }

    // Pop two elements
    EXPECT_EQ(ringbuffer_pop_value(rb.get(), int), 0);
    EXPECT_EQ(ringbuffer_pop_value(rb.get(), int), 1);

    // Push two more (should wrap around)
    ringbuffer_push(rb.get(), int, 10);
    ringbuffer_push(rb.get(), int, 11);

    // Check remaining elements
    EXPECT_EQ(ringbuffer_pop_value(rb.get(), int), 2);
    EXPECT_EQ(ringbuffer_pop_value(rb.get(), int), 3);
    EXPECT_EQ(ringbuffer_pop_value(rb.get(), int), 4);
    EXPECT_EQ(ringbuffer_pop_value(rb.get(), int), 10);
    EXPECT_EQ(ringbuffer_pop_value(rb.get(), int), 11);
}

TEST(ringbuffer_test, index_wrapping) {
    testbuffer rb(5 * sizeof(int), 5);

    // Test tail wrapping
    for (int i = 0; i < 5; i++) {
        size_t idx = ringbuffer_push_index(rb.get());
        EXPECT_EQ(idx, i);
    }
    EXPECT_EQ(rb->tail, 0); // Should wrap to 0

    // Test head wrapping
    for (int i = 0; i < 5; i++) {
        size_t idx = ringbuffer_pop_index(rb.get());
        EXPECT_EQ(idx, i);
    }
    EXPECT_EQ(rb->head, 0); // Should wrap to 0
}

TEST(ringbuffer_test, single_capacity) {
    testbuffer rb(sizeof(int), 1);

    EXPECT_TRUE(ringbuffer_is_empty(rb.get()));
    EXPECT_FALSE(ringbuffer_is_full(rb.get()));

    ringbuffer_push(rb.get(), int, 100);
    EXPECT_FALSE(ringbuffer_is_empty(rb.get()));
    EXPECT_TRUE(ringbuffer_is_full(rb.get()));

    int val = ringbuffer_pop_value(rb.get(), int);
    EXPECT_EQ(val, 100);
    EXPECT_TRUE(ringbuffer_is_empty(rb.get()));
    EXPECT_FALSE(ringbuffer_is_full(rb.get()));
}

TEST(ringbuffer_test, alternating_push_pop) {
    testbuffer rb(3 * sizeof(int), 3);

    for (int i = 0; i < 10; i++) {
        ringbuffer_push(rb.get(), int, i);
        EXPECT_EQ(rb->count, 1);

        int val = ringbuffer_pop_value(rb.get(), int);
        EXPECT_EQ(val, i);
        EXPECT_EQ(rb->count, 0);
    }
}

TEST(ringbuffer_test, partial_fill_and_drain) {
    testbuffer rb(5 * sizeof(int), 5);

    // Fill partially
    for (int i = 0; i < 3; i++) {
        ringbuffer_push(rb.get(), int, i);
    }
    EXPECT_EQ(rb->count, 3);
    EXPECT_FALSE(ringbuffer_is_full(rb.get()));

    // Drain partially
    for (int i = 0; i < 2; i++) {
        int val = ringbuffer_pop_value(rb.get(), int);
        EXPECT_EQ(val, i);
    }
    EXPECT_EQ(rb->count, 1);

    // Check remaining
    int val = ringbuffer_pop_value(rb.get(), int);
    EXPECT_EQ(val, 2);
    EXPECT_TRUE(ringbuffer_is_empty(rb.get()));
}

TEST(ringbuffer_test, multiple_wrap_cycles) {
    testbuffer rb(3 * sizeof(int), 3);

    // Multiple complete cycles
    for (int cycle = 0; cycle < 3; cycle++) {
        // Fill completely
        for (int i = 0; i < 3; i++) {
            ringbuffer_push(rb.get(), int, cycle * 10 + i);
        }
        EXPECT_TRUE(ringbuffer_is_full(rb.get()));

        // Drain completely
        for (int i = 0; i < 3; i++) {
            int val = ringbuffer_pop_value(rb.get(), int);
            EXPECT_EQ(val, cycle * 10 + i);
        }
        EXPECT_TRUE(ringbuffer_is_empty(rb.get()));
    }
}

TEST(ringbuffer_test, push_to_full_buffer_death) {
    testbuffer rb(3 * sizeof(int), 3);

    for (int i = 0; i < 3; i++) {
        ringbuffer_push(rb.get(), int, i);
    }

    EXPECT_DEATH(ringbuffer_push(rb.get(), int, 10), "ringbuffer is full");
}

TEST(ringbuffer_test, pop_from_empty_buffer_death) {
    testbuffer rb(3 * sizeof(int), 3);
    EXPECT_DEATH((void)ringbuffer_pop_value(rb.get(), int), "ringbuffer is empty");
}

TEST(ringbuffer_test, different_data_types) {
    // Test with different sized types
    testbuffer rb_char(4, 4);
    testbuffer rb_double(4 * sizeof(double), 4);

    // Char test
    for (char c = 'A'; c <= 'D'; c++) {
        ringbuffer_push(rb_char.get(), char, c);
    }
    for (char c = 'A'; c <= 'D'; c++) {
        char val = ringbuffer_pop_value(rb_char.get(), char);
        EXPECT_EQ(val, c);
    }

    // Double test
    for (int i = 0; i < 4; i++) {
        ringbuffer_push(rb_double.get(), double, i * 3.14);
    }
    for (int i = 0; i < 4; i++) {
        double val = ringbuffer_pop_value(rb_double.get(), double);
        EXPECT_DOUBLE_EQ(val, i * 3.14);
    }
}

TEST(ringbuffer_test, stress_random_operations) {
    testbuffer rb(10 * sizeof(int), 10);
    int expected_values[10];
    int front = 0, count = 0;

    // Simulate random push/pop operations
    for (int op = 0; op < 100; op++) {
        bool should_push = (count == 0) || ((count < 10) && (op % 3 != 0));

        if (should_push) {
            expected_values[(front + count) % 10] = op;
            ringbuffer_push(rb.get(), int, op);
            count++;
        } else {
            int expected = expected_values[front];
            int actual = ringbuffer_pop_value(rb.get(), int);
            EXPECT_EQ(actual, expected);
            front = (front + 1) % 10;
            count--;
        }

        EXPECT_EQ(rb->count, count);
        EXPECT_EQ(ringbuffer_is_empty(rb.get()), count == 0);
        EXPECT_EQ(ringbuffer_is_full(rb.get()), count == 10);
    }
}

TEST(ringbuffer_test, index_boundary_conditions) {
    testbuffer rb(2 * sizeof(int), 2);

    // Test maximum index values
    size_t idx1 = ringbuffer_push_index(rb.get());
    EXPECT_EQ(idx1, 0);
    EXPECT_EQ(rb->tail, 1);

    size_t idx2 = ringbuffer_push_index(rb.get());
    EXPECT_EQ(idx2, 1);
    EXPECT_EQ(rb->tail, 0); // Wrapped

    size_t pop_idx1 = ringbuffer_pop_index(rb.get());
    EXPECT_EQ(pop_idx1, 0);
    EXPECT_EQ(rb->head, 1);

    size_t pop_idx2 = ringbuffer_pop_index(rb.get());
    EXPECT_EQ(pop_idx2, 1);
    EXPECT_EQ(rb->head, 0); // Wrapped
}

TEST(ringbuffer_test, large_buffer) {
    const size_t large_size = 1000;
    testbuffer rb(large_size * sizeof(int), large_size);

    // Fill completely
    for (size_t i = 0; i < large_size; i++) {
        ringbuffer_push(rb.get(), int, i);
    }
    EXPECT_TRUE(ringbuffer_is_full(rb.get()));

    // Drain completely
    for (size_t i = 0; i < large_size; i++) {
        int val = ringbuffer_pop_value(rb.get(), int);
        EXPECT_EQ(val, i);
    }
    EXPECT_TRUE(ringbuffer_is_empty(rb.get()));
}

TEST(ringbuffer_test, push_force_to_non_full_buffer) {
    testbuffer rb(5 * sizeof(int), 5);

    for (int i = 0; i < 3; i++) {
        ringbuffer_push_force(rb.get(), int, i);
    }

    EXPECT_EQ(rb->count, 3);
    EXPECT_FALSE(ringbuffer_is_full(rb.get()));

    for (int i = 0; i < 3; i++) {
        int val = ringbuffer_pop_value(rb.get(), int);
        EXPECT_EQ(val, i);
    }
}

TEST(ringbuffer_test, push_force_to_full_buffer) {
    testbuffer rb(3 * sizeof(int), 3);

    // Fill buffer completely
    for (int i = 0; i < 3; i++) {
        ringbuffer_push(rb.get(), int, i);
    }
    EXPECT_TRUE(ringbuffer_is_full(rb.get()));

    // Force push should overwrite oldest element
    ringbuffer_push_force(rb.get(), int, 100);
    EXPECT_TRUE(ringbuffer_is_full(rb.get()));
    EXPECT_EQ(rb->count, 3);

    // First element should be 1 (0 was overwritten)
    int val = ringbuffer_pop_value(rb.get(), int);
    EXPECT_EQ(val, 1);
    val = ringbuffer_pop_value(rb.get(), int);
    EXPECT_EQ(val, 2);
    val = ringbuffer_pop_value(rb.get(), int);
    EXPECT_EQ(val, 100);
}

TEST(ringbuffer_test, push_force_multiple_overwrites) {
    testbuffer rb(3 * sizeof(int), 3);

    // Fill buffer
    for (int i = 0; i < 3; i++) {
        ringbuffer_push(rb.get(), int, i);
    }

    // Force push multiple times
    ringbuffer_push_force(rb.get(), int, 10);
    ringbuffer_push_force(rb.get(), int, 20);
    ringbuffer_push_force(rb.get(), int, 30);

    EXPECT_TRUE(ringbuffer_is_full(rb.get()));

    // Should contain 10, 20, 30
    EXPECT_EQ(ringbuffer_pop_value(rb.get(), int), 10);
    EXPECT_EQ(ringbuffer_pop_value(rb.get(), int), 20);
    EXPECT_EQ(ringbuffer_pop_value(rb.get(), int), 30);
}

TEST(ringbuffer_test, push_force_single_capacity) {
    testbuffer rb(sizeof(int), 1);

    ringbuffer_push_force(rb.get(), int, 42);
    EXPECT_TRUE(ringbuffer_is_full(rb.get()));

    // Overwrite the single element
    ringbuffer_push_force(rb.get(), int, 99);
    EXPECT_TRUE(ringbuffer_is_full(rb.get()));

    int val = ringbuffer_pop_value(rb.get(), int);
    EXPECT_EQ(val, 99);
}

TEST(ringbuffer_test, insert_force_at_beginning) {
    testbuffer rb(5 * sizeof(int), 5);

    // Add some elements
    for (int i = 0; i < 3; i++) {
        ringbuffer_push(rb.get(), int, i);
    }

    // Insert at beginning
    ringbuffer_insert_force(rb.get(), 0, int, 100);
    EXPECT_EQ(rb->count, 4);

    // Check order: 100, 0, 1, 2
    EXPECT_EQ(ringbuffer_pop_value(rb.get(), int), 100);
    EXPECT_EQ(ringbuffer_pop_value(rb.get(), int), 0);
    EXPECT_EQ(ringbuffer_pop_value(rb.get(), int), 1);
    EXPECT_EQ(ringbuffer_pop_value(rb.get(), int), 2);
}

TEST(ringbuffer_test, insert_force_at_middle) {
    testbuffer rb(5 * sizeof(int), 5);

    // Add elements: 0, 1, 2
    for (int i = 0; i < 3; i++) {
        ringbuffer_push(rb.get(), int, i);
    }

    // Insert at position 1
    ringbuffer_insert_force(rb.get(), 1, int, 100);
    EXPECT_EQ(rb->count, 4);

    // Check order: 0, 100, 1, 2
    EXPECT_EQ(ringbuffer_pop_value(rb.get(), int), 0);
    EXPECT_EQ(ringbuffer_pop_value(rb.get(), int), 100);
    EXPECT_EQ(ringbuffer_pop_value(rb.get(), int), 1);
    EXPECT_EQ(ringbuffer_pop_value(rb.get(), int), 2);
}

TEST(ringbuffer_test, insert_force_at_end) {
    testbuffer rb(5 * sizeof(int), 5);

    // Add elements
    for (int i = 0; i < 3; i++) {
        ringbuffer_push(rb.get(), int, i);
    }

    // Insert at end (same as push)
    ringbuffer_insert_force(rb.get(), 3, int, 100);
    EXPECT_EQ(rb->count, 4);

    // Check order: 0, 1, 2, 100
    for (int i = 0; i < 3; i++) {
        EXPECT_EQ(ringbuffer_pop_value(rb.get(), int), i);
    }
    EXPECT_EQ(ringbuffer_pop_value(rb.get(), int), 100);
}

TEST(ringbuffer_test, insert_force_to_full_buffer) {
    testbuffer rb(3 * sizeof(int), 3);

    // Fill buffer: 0, 1, 2
    for (int i = 0; i < 3; i++) {
        ringbuffer_push(rb.get(), int, i);
    }

    // Insert at position 1, should overwrite oldest
    ringbuffer_insert_force(rb.get(), 1, int, 100);
    EXPECT_TRUE(ringbuffer_is_full(rb.get()));

    // First element (0) should be overwritten, order: 100, 1, 2
    EXPECT_EQ(ringbuffer_pop_value(rb.get(), int), 100);
    EXPECT_EQ(ringbuffer_pop_value(rb.get(), int), 1);
    EXPECT_EQ(ringbuffer_pop_value(rb.get(), int), 2);
}

TEST(ringbuffer_test, insert_force_empty_buffer) {
    testbuffer rb(5 * sizeof(int), 5);

    // Insert into empty buffer at position 0
    ringbuffer_insert_force(rb.get(), 0, int, 42);
    EXPECT_EQ(rb->count, 1);

    int val = ringbuffer_pop_value(rb.get(), int);
    EXPECT_EQ(val, 42);
}

TEST(ringbuffer_test, insert_force_with_wraparound) {
    testbuffer rb(3 * sizeof(int), 3);

    // Fill and partially drain to create wraparound
    for (int i = 0; i < 3; i++) {
        ringbuffer_push(rb.get(), int, i);
    }
    ringbuffer_pop(rb.get()); // Remove 0
    ringbuffer_push(rb.get(), int, 3); // Add 3, buffer: 1, 2, 3

    // Insert at position 1
    ringbuffer_insert_force(rb.get(), 1, int, 100);
    EXPECT_TRUE(ringbuffer_is_full(rb.get()));

    // Should overwrite oldest (1), order: 100, 2, 3
    EXPECT_EQ(ringbuffer_pop_value(rb.get(), int), 100);
    EXPECT_EQ(ringbuffer_pop_value(rb.get(), int), 2);
    EXPECT_EQ(ringbuffer_pop_value(rb.get(), int), 3);
}

TEST(ringbuffer_test, insert_force_different_data_types) {
    testbuffer rb_char(4, 4);

    // Fill with some chars
    ringbuffer_push(rb_char.get(), char, 'A');
    ringbuffer_push(rb_char.get(), char, 'C');

    // Insert 'B' at position 1
    ringbuffer_insert_force(rb_char.get(), 1, char, 'B');

    // Should be A, B, C
    EXPECT_EQ(ringbuffer_pop_value(rb_char.get(), char), 'A');
    EXPECT_EQ(ringbuffer_pop_value(rb_char.get(), char), 'B');
    EXPECT_EQ(ringbuffer_pop_value(rb_char.get(), char), 'C');
}

TEST(ringbuffer_test, insert_force_boundary_index) {
    testbuffer rb(3 * sizeof(int), 3);

    ringbuffer_push(rb.get(), int, 1);
    ringbuffer_push(rb.get(), int, 2);

    // Insert at boundary positions
    ringbuffer_insert_force(rb.get(), 0, int, 0); // At start
    EXPECT_EQ(rb->count, 3);

    // Check order: 0, 1, 2
    EXPECT_EQ(ringbuffer_pop_value(rb.get(), int), 0);
    EXPECT_EQ(ringbuffer_pop_value(rb.get(), int), 1);
    EXPECT_EQ(ringbuffer_pop_value(rb.get(), int), 2);
}
