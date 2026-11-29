#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "minunit.h"
#include "../src/set.h"
#include "alloc_fail.h"

/* Allocation-failure tests for set; built and run by `make test-alloc` */

#define NUM_KEYS 24

static void key_name(int i, char* buf, size_t size) {
    snprintf(buf, size, "key-%d", i);
}

/* set_init_alt returns SET_MALLOC_ERROR, or a usable set */
static int op_init(void* p) {
    (void)p;
    SimpleSet t;
    if (set_init_alt(&t, 4, NULL) != SET_TRUE)
        return 0;
    int bad = set_add_str(&t, "x") != SET_TRUE && set_length(&t) != 0;
    set_destroy(&t);
    return bad;
}

typedef struct {
    SimpleSet s;
    int ok;
} set_ctx;

static void setup_small(void* p) {
    set_ctx* c = (set_ctx*)p;
    c->ok = set_init_alt(&c->s, 2, NULL) == SET_TRUE;  /* small: adding forces growth */
}

static void teardown(void* p) {
    set_ctx* c = (set_ctx*)p;
    if (c->ok)
        set_destroy(&c->s);
}

/* each add succeeds, or fails with SET_MALLOC_ERROR and leaves the set as it was */
static int op_add_many(void* p) {
    set_ctx* c = (set_ctx*)p;
    if (!c->ok)
        return 0;
    char added[NUM_KEYS] = {0};
    uint64_t count = 0;
    int i, bad = 0;
    char key[32];
    for (i = 0; i < NUM_KEYS; ++i) {
        key_name(i, key, sizeof(key));
        int res = set_add_str(&c->s, key);
        if (res == SET_TRUE) {
            added[i] = 1;
            ++count;
        } else {
            bad |= res != SET_MALLOC_ERROR;
        }
        bad |= set_length(&c->s) != count;
    }
    for (i = 0; i < NUM_KEYS; ++i) {
        key_name(i, key, sizeof(key));
        bad |= set_contains_str(&c->s, key) != (added[i] ? SET_TRUE : SET_FALSE);
    }
    return bad;
}

static void setup_filled(void* p) {
    set_ctx* c = (set_ctx*)p;
    setup_small(p);
    if (!c->ok)
        return;
    char key[32];
    int i;
    for (i = 0; i < 5; ++i) {
        key_name(i, key, sizeof(key));
        set_add_str(&c->s, key);
    }
}

/* set_to_array returns NULL (size 0), or every element correctly */
static int op_to_array(void* p) {
    set_ctx* c = (set_ctx*)p;
    if (!c->ok)
        return 0;
    uint64_t size = 99, i;
    char** arr = set_to_array(&c->s, &size);
    if (arr == NULL)
        return size != 0;
    int bad = size != 5;
    for (i = 0; i < size; ++i) {
        bad |= set_contains_str(&c->s, arr[i]) != SET_TRUE;
        free(arr[i]);
    }
    free(arr);
    return bad;
}

typedef struct {
    SimpleSet a, b, res;
    int ok;
} ops_ctx;

static void setup_ops(void* p) {
    ops_ctx* c = (ops_ctx*)p;
    c->ok = set_init_alt(&c->a, 2, NULL) == SET_TRUE;
    c->ok &= set_init_alt(&c->b, 2, NULL) == SET_TRUE;
    c->ok &= set_init_alt(&c->res, 2, NULL) == SET_TRUE;
    char key[32];
    int i;
    for (i = 0; i < 6; ++i) {
        key_name(i, key, sizeof(key));
        set_add_str(&c->a, key);
        key_name(i + 3, key, sizeof(key));
        set_add_str(&c->b, key);
    }
}

static void teardown_ops(void* p) {
    ops_ctx* c = (ops_ctx*)p;
    set_destroy(&c->a);
    set_destroy(&c->b);
    set_destroy(&c->res);
}

/* a set operation succeeds with the full result, or reports SET_MALLOC_ERROR */
static int __check_op(ops_ctx* c, int res, uint64_t expected_len) {
    if (res == SET_MALLOC_ERROR)
        return 0;
    return res != SET_TRUE || set_length(&c->res) != expected_len;
}

static int op_union(void* p) {
    ops_ctx* c = (ops_ctx*)p;
    return c->ok ? __check_op(c, set_union(&c->res, &c->a, &c->b), 9) : 0;
}

static int op_intersection(void* p) {
    ops_ctx* c = (ops_ctx*)p;
    return c->ok ? __check_op(c, set_intersection(&c->res, &c->a, &c->b), 3) : 0;
}

static int op_difference(void* p) {
    ops_ctx* c = (ops_ctx*)p;
    return c->ok ? __check_op(c, set_difference(&c->res, &c->a, &c->b), 3) : 0;
}

static int op_symmetric_difference(void* p) {
    ops_ctx* c = (ops_ctx*)p;
    return c->ok ? __check_op(c, set_symmetric_difference(&c->res, &c->a, &c->b), 6) : 0;
}


MU_TEST(test_init) {
    mu_assert_alloc_sweep(NULL, op_init, NULL, NULL);
}

MU_TEST(test_add_many) {
    set_ctx c;
    mu_assert_alloc_sweep(setup_small, op_add_many, teardown, &c);
}

MU_TEST(test_to_array) {
    set_ctx c;
    mu_assert_alloc_sweep(setup_filled, op_to_array, teardown, &c);
}

MU_TEST(test_set_operations) {
    ops_ctx c;
    mu_assert_alloc_sweep(setup_ops, op_union, teardown_ops, &c);
    mu_assert_alloc_sweep(setup_ops, op_intersection, teardown_ops, &c);
    mu_assert_alloc_sweep(setup_ops, op_difference, teardown_ops, &c);
    mu_assert_alloc_sweep(setup_ops, op_symmetric_difference, teardown_ops, &c);
}


MU_TEST_SUITE(test_suite) {
    MU_RUN_TEST(test_init);
    MU_RUN_TEST(test_add_many);
    MU_RUN_TEST(test_to_array);
    MU_RUN_TEST(test_set_operations);
}

int main(void) {
    printf("\nRunning set allocation-failure tests...\n");
    MU_RUN_SUITE(test_suite);
    MU_REPORT();
    printf("Number failed tests: %d\n", minunit_fail);
    return minunit_fail;
}
