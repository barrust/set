#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#include "minunit.h"
#include "../src/set.h"


/* private function(s) */
static int key_in_array(char** arr, int len, const char* key);

/* every key hashes to 7: on an 8-slot table, collisions wrap around the end */
static uint64_t hash_seven(const char *key, key_size_tt len) {
    (void)key;
    (void)len;
    return 7;
}

/*  a deliberately poor hash: only 5 values, all just below 2^64, so for any
    power-of-two table size they land in the last slots and the long probe
    runs wrap around the end of the table */
static uint64_t hash_poor(const char *key, key_size_tt len) {
    return UINT64_MAX - (len ? (unsigned char)key[len - 1] % 5 : 0);
}

/* a different (but good) hash function than the default */
static uint64_t hash_other(const char *key, key_size_tt len) {
    uint64_t h = 5381;
    key_size_tt i;
    for (i = 0; i < len; ++i)
        h = h * 33 + (unsigned char)key[i];
    return h;
}

// the basic set to use!
SimpleSet s;


void test_setup(void) {
    set_init(&s);
}

void test_teardown(void) {
    set_destroy(&s);
}


/*******************************************************************************
*   Test the setup
*******************************************************************************/
MU_TEST(test_default_setup) {
    mu_assert_int_eq(1024, s.number_nodes);  /* 1024 is the INITIAL_NUM_ELEMENTS definition! */
    mu_assert_int_eq(0, s.used_nodes);
    mu_assert_int_eq(0, set_length(&s));
}

MU_TEST(test_alt_setup) {
    SimpleSet t;
    set_init_alt(&t, 500, NULL);  /* use default hash */
    mu_assert_int_eq(500, t.number_nodes);  /* 1024 is the INITIAL_NUM_ELEMENTS definition! */
    mu_assert_int_eq(0, t.used_nodes);
    set_destroy(&t);
}


/*******************************************************************************
*   Test add, contains, remove elements
*******************************************************************************/
MU_TEST(test_add_key) {
    mu_assert_int_eq(SET_TRUE, set_add(&s,"test", 4));
    mu_assert_int_eq(1, set_length(&s));
}

MU_TEST(test_add_key_twice) {
    mu_assert_int_eq(SET_TRUE, set_add(&s, "test", 4));
    mu_assert_int_eq(SET_ALREADY_PRESENT, set_add(&s, "test", 4));
    mu_assert_int_eq(1, set_length(&s));
}

MU_TEST(test_remove_key) {
    mu_assert_int_eq(SET_TRUE, set_add(&s, "test", 4));
    mu_assert_int_eq(1, set_length(&s));

    mu_assert_int_eq(SET_TRUE, set_remove(&s, "test", 4));
    mu_assert_int_eq(0, set_length(&s));
    mu_assert_int_eq(SET_FALSE, set_remove(&s, "test", 4));  // no longer present, return false!
}

MU_TEST(test_set_contains) {
    mu_assert_int_eq(SET_TRUE, set_add(&s, "test", 4));
    mu_assert_int_eq(1, set_length(&s));

    mu_assert_int_eq(SET_TRUE, set_contains(&s, "test", 4));
    mu_assert_int_eq(SET_FALSE, set_contains(&s, "blah", 4));
}

MU_TEST(test_add_string_key) {
    mu_assert_int_eq(SET_TRUE, set_add_str(&s,"test"));
    mu_assert_int_eq(1, set_length(&s));
}

MU_TEST(test_add_string_key_twice) {
    mu_assert_int_eq(SET_TRUE, set_add_str(&s, "test"));
    mu_assert_int_eq(SET_ALREADY_PRESENT, set_add_str(&s, "test"));
    mu_assert_int_eq(1, set_length(&s));
}

MU_TEST(test_remove_string_key) {
    mu_assert_int_eq(SET_TRUE, set_add_str(&s, "test"));
    mu_assert_int_eq(1, set_length(&s));

    mu_assert_int_eq(SET_TRUE, set_remove_str(&s, "test"));
    mu_assert_int_eq(0, set_length(&s));
    mu_assert_int_eq(SET_FALSE, set_remove_str(&s, "test"));  // no longer present, return false!
}

MU_TEST(test_set_contains_string) {
    mu_assert_int_eq(SET_TRUE, set_add_str(&s, "test"));
    mu_assert_int_eq(1, set_length(&s));

    mu_assert_int_eq(SET_TRUE, set_contains_str(&s, "test"));
    mu_assert_int_eq(SET_FALSE, set_contains_str(&s, "blah"));
}

MU_TEST(test_grow_set) {
    for (int i = 0; i < 3000; ++i) {
        char key[5] = {0};
        snprintf(key, sizeof(key), "%d", i);
        set_add(&s, key, strlen(key));
    }
    mu_assert_int_eq(3000, set_length(&s));
    mu_assert_int_eq(16384, s.number_nodes);  /* grew 4x */
}


/*******************************************************************************
*   Test set to array
*******************************************************************************/
MU_TEST(test_set_to_array) {
    for (int i = 0; i < 3000; ++i) {
        char key[5] = {0};
        snprintf(key, sizeof(key), "%d", i);
        set_add(&s, key, strlen(key));
    }

    uint64_t size;
    char** a = set_to_array(&s, &size);

    mu_assert_int_eq(3000, size);

    int v = 0;
    for (int i = 0; i < 3000; ++i) {
        char key[5] = {0};
        snprintf(key, sizeof(key), "%d", i);
        v += key_in_array(a, 3000, key);
    }
    mu_assert_int_eq(0, v);

    /* free the memory */
    for (uint64_t i = 0; i < size; ++i) {
        free(a[i]);
    }
    free(a);
}

/*******************************************************************************
*   Test set compare
*******************************************************************************/
MU_TEST(test_set_to_array_terminated) {
    /* the copies used to have no terminating '\0' (reading them as strings
       overran the allocation) */
    set_add_str(&s, "a");
    set_add_str(&s, "hello world");
    uint64_t size;
    char** a = set_to_array(&s, &size);
    mu_assert_int_eq(2, size);
    uint64_t i;
    int found_a = 0, found_hello = 0;
    for (i = 0; i < size; ++i) {
        found_a += strcmp(a[i], "a") == 0;
        found_hello += strcmp(a[i], "hello world") == 0;
        free(a[i]);
    }
    free(a);
    mu_assert_int_eq(1, found_a);
    mu_assert_int_eq(1, found_hello);
}

MU_TEST(test_set_cmp) {
    SimpleSet a, b;
    set_init(&a);
    set_init(&b);

    // set them up with things!
    for (int i = 0; i < 3000; ++i) {
        char key[5] = {0};
        snprintf(key, sizeof(key), "%d", i);
        set_add(&a, key, strlen(key));
        set_add(&b, key, strlen(key));
    }

    // currently the sets should be equal (same number elements and values)
    mu_assert_int_eq(SET_EQUAL, set_cmp(&a, &b));
    mu_assert_int_eq(SET_EQUAL, set_cmp(&b, &a));

    // make a smaller!
    set_remove(&a, "0", 1);

    mu_assert_int_eq(SET_LEFT_GREATER, set_cmp(&b, &a)); // a has more than b
    mu_assert_int_eq(SET_RIGHT_GREATER, set_cmp(&a, &b)); // a has more than b

    // make each have same number of elements but have at least 1 thing different
    set_add(&a, "test", 4);
    mu_assert_int_eq(SET_UNEQUAL, set_cmp(&a, &b));

    set_destroy(&a);
    set_destroy(&b);
}


/*******************************************************************************
*   Test set subset and strict subset
*******************************************************************************/
MU_TEST(test_set_subsets_and_supersets) {
    SimpleSet a, b;
    set_init(&a);
    set_init(&b);

    for (int i = 0; i < 150; ++i) {
        char key[5] = {0};
        snprintf(key, sizeof(key), "%d", i);
        set_add(&a, key, strlen(key));
        set_add(&b, key, strlen(key));
    }

    // they currently are the same
    mu_assert_int_eq(SET_FALSE, set_is_subset_strict(&a, &b));
    mu_assert_int_eq(SET_FALSE, set_is_superset_strict(&a, &b));

    // make one a superset
    set_add(&a, "test", 4);

    // subset
    mu_assert_int_eq(SET_TRUE, set_is_subset(&b, &a));
    mu_assert_int_eq(SET_FALSE, set_is_subset(&a, &b));

    // superset
    mu_assert_int_eq(SET_FALSE, set_is_superset(&b, &a));
    mu_assert_int_eq(SET_TRUE, set_is_superset(&a, &b));

    // strict
    mu_assert_int_eq(SET_TRUE, set_is_subset_strict(&b, &a));
    mu_assert_int_eq(SET_FALSE, set_is_subset_strict(&a, &b));

    mu_assert_int_eq(SET_FALSE, set_is_superset_strict(&b, &a));
    mu_assert_int_eq(SET_TRUE, set_is_superset_strict(&a, &b));

    set_destroy(&a);
    set_destroy(&b);
}


/*******************************************************************************
*   Test Union, Intersection, and Difference
*******************************************************************************/
MU_TEST(test_set_union) {
    SimpleSet a, b;
    set_init(&a);
    set_init(&b);

    for (int i = 0; i < 150; ++i) {
        char key_a[5] = {0};
        char key_b[5] = {0};
        snprintf(key_a, sizeof(key_a), "%d", i);
        snprintf(key_b, sizeof(key_b), "%d", i + 75);
        set_add(&a, key_a, strlen(key_a));
        set_add(&b, key_b, strlen(key_b));
    }

    mu_assert_int_eq(SET_TRUE, set_union(&s, &a, &b));
    mu_assert_int_eq(225, set_length(&s));

    int v = 0;
    for (int i = 0; i < 225; ++i) {
        char key[5] = {0};
        snprintf(key, sizeof(key), "%d", i);
        v += (set_contains(&s, key, strlen(key)) == SET_TRUE ? 0 : 1);
    }
    mu_assert_int_eq(0, v);

    set_destroy(&a);
    set_destroy(&b);
}

MU_TEST(test_set_union_into_used) {
    set_add(&s, "test", strlen("test"));
    mu_assert_int_eq(SET_OCCUPIED_ERROR, set_union(&s, &s, &s));
}

MU_TEST(test_set_intersection) {
    SimpleSet a, b;
    set_init(&a);
    set_init(&b);

    for (int i = 0; i < 150; ++i) {
        char key_a[5] = {0};
        char key_b[5] = {0};
        snprintf(key_a, sizeof(key_a), "%d", i);
        snprintf(key_b, sizeof(key_b), "%d", i + 75);
        set_add(&a, key_a, strlen(key_a));
        set_add(&b, key_b, strlen(key_b));
    }

    mu_assert_int_eq(SET_TRUE, set_intersection(&s, &a, &b));
    mu_assert_int_eq(75, set_length(&s));

    int v = 0;
    for (int i = 0; i < 75; ++i) {
        char key[5] = {0};
        snprintf(key, sizeof(key), "%d", i + 75);
        v += (set_contains(&s, key, strlen(key)) == SET_TRUE ? 0 : 1);
    }
    mu_assert_int_eq(0, v);

    set_destroy(&a);
    set_destroy(&b);
}

MU_TEST(test_set_intersection_into_used) {
    set_add(&s, "test", strlen("test"));
    mu_assert_int_eq(SET_OCCUPIED_ERROR, set_intersection(&s, &s, &s));
}

MU_TEST(test_set_intersection_no_overlap) {
    SimpleSet a, b;
    set_init(&a);
    set_init(&b);

    for (int i = 0; i < 150; ++i) {
        char key_a[5] = {0};
        char key_b[5] = {0};
        snprintf(key_a, sizeof(key_a), "%d", i);
        snprintf(key_b, sizeof(key_b), "%d", i + 175);
        set_add(&a, key_a, strlen(key_a));
        set_add(&b, key_b, strlen(key_b));
    }

    mu_assert_int_eq(SET_TRUE, set_intersection(&s, &a, &b));
    mu_assert_int_eq(0, set_length(&s));

    set_destroy(&a);
    set_destroy(&b);
}

MU_TEST(test_set_difference) {
    SimpleSet a, b;
    set_init(&a);
    set_init(&b);

    for (int i = 0; i < 150; ++i) {
        char key_a[5] = {0};
        char key_b[5] = {0};
        snprintf(key_a, sizeof(key_a), "%d", i);
        snprintf(key_b, sizeof(key_b), "%d", i + 75);
        set_add(&a, key_a, strlen(key_a));
        set_add(&b, key_b, strlen(key_b));
    }

    mu_assert_int_eq(SET_TRUE, set_difference(&s, &a, &b));
    mu_assert_int_eq(75, set_length(&s));

    int v = 0;
    for (int i = 0; i < 75; ++i) {
        char key[5] = {0};
        snprintf(key, sizeof(key), "%d", i);
        v += (set_contains(&s, key, strlen(key)) == SET_TRUE ? 0 : 1);
    }
    mu_assert_int_eq(0, v);

    set_destroy(&a);
    set_destroy(&b);
}

MU_TEST(test_set_difference_into_used) {
    set_add(&s, "test", strlen("test"));
    mu_assert_int_eq(SET_OCCUPIED_ERROR, set_difference(&s, &s, &s));
}

MU_TEST(test_set_difference_full_overlap) {
    SimpleSet a, b;
    set_init(&a);
    set_init(&b);

    for (int i = 0; i < 150; ++i) {
        char key[5] = {0};
        snprintf(key, sizeof(key), "%d", i);
        set_add(&a, key, strlen(key));
        set_add(&b, key, strlen(key));
    }

    mu_assert_int_eq(SET_TRUE, set_difference(&s, &a, &b));
    mu_assert_int_eq(0, set_length(&s));

    set_destroy(&a);
    set_destroy(&b);
}

MU_TEST(test_set_symmetric_difference) {
    SimpleSet a, b;
    set_init(&a);
    set_init(&b);

    for (int i = 0; i < 150; ++i) {
        char key_a[5] = {0};
        char key_b[5] = {0};
        snprintf(key_a, sizeof(key_a), "%d", i);
        snprintf(key_b, sizeof(key_b), "%d", i + 75);
        set_add(&a, key_a, strlen(key_a));
        set_add(&b, key_b, strlen(key_b));
    }

    mu_assert_int_eq(SET_TRUE, set_symmetric_difference(&s, &a, &b));
    mu_assert_int_eq(150, set_length(&s));

    int v = 0;
    for (int i = 0; i < 75; ++i) {
        char key_a[5] = {0};
        char key_b[5] = {0};
        snprintf(key_a, sizeof(key_a), "%d", i);
        snprintf(key_b, sizeof(key_b), "%d", i + 150);
        v += (set_contains(&s, key_a, strlen(key_a)) == SET_TRUE ? 0 : 1);
        v += (set_contains(&s, key_b, strlen(key_b)) == SET_TRUE ? 0 : 1);
    }
    mu_assert_int_eq(0, v);

    set_destroy(&a);
    set_destroy(&b);
}

MU_TEST(test_set_symmetric_difference_into_used) {
    set_add(&s, "test", strlen("test"));
    mu_assert_int_eq(SET_OCCUPIED_ERROR, set_symmetric_difference(&s, &s, &s));
}

MU_TEST(test_set_symmetric_difference_same) {
    SimpleSet a, b;
    set_init(&a);
    set_init(&b);

    for (int i = 0; i < 150; ++i) {
        char key[5] = {0};
        snprintf(key, sizeof(key), "%d", i);
        set_add(&a, key, strlen(key));
        set_add(&b, key, strlen(key));
    }

    mu_assert_int_eq(SET_TRUE, set_symmetric_difference(&s, &a, &b));
    mu_assert_int_eq(0, set_length(&s));

    set_destroy(&a);
    set_destroy(&b);
}

/*******************************************************************************
*   Regression tests
*******************************************************************************/
MU_TEST(test_remove_wrapped_probe_run) {
    /* removing an element used to strand the elements of its probe run that
       had wrapped around to the start of the table */
    SimpleSet t;
    set_init_alt(&t, 8, hash_seven);
    set_add_str(&t, "a");   /* slot 7 */
    set_add_str(&t, "b");   /* wraps to slot 0 */
    set_add_str(&t, "c");   /* would be slot 1 (the set may have grown) */
    mu_assert_int_eq(SET_TRUE, set_remove_str(&t, "a"));
    mu_assert_int_eq(SET_TRUE, set_contains_str(&t, "b"));
    mu_assert_int_eq(SET_TRUE, set_contains_str(&t, "c"));
    mu_assert_int_eq(SET_ALREADY_PRESENT, set_add_str(&t, "b"));
    mu_assert_int_eq(2, set_length(&t));
    set_destroy(&t);
}

MU_TEST(test_init_zero_size) {
    /* 0 slots used to divide by zero on the first operation */
    SimpleSet t;
    mu_assert_int_eq(SET_TRUE, set_init_alt(&t, 0, NULL));
    mu_assert_int_eq(SET_TRUE, set_add_str(&t, "x"));
    mu_assert_int_eq(SET_TRUE, set_add_str(&t, "y"));
    mu_assert_int_eq(SET_TRUE, set_contains_str(&t, "x"));
    mu_assert_int_eq(2, set_length(&t));
    set_destroy(&t);
}

MU_TEST(test_operations_across_hash_functions) {
    /* set operations used to reuse the source set's stored hash in a set
       using a different hash function, so the results couldn't be found */
    SimpleSet a, b, res;
    set_init(&a);
    set_init_alt(&b, 64, hash_other);
    set_add_str(&a, "apple");
    set_add_str(&a, "both");
    set_add_str(&b, "pear");
    set_add_str(&b, "both");

    set_init_alt(&res, 64, hash_other);
    set_union(&res, &a, &b);
    mu_assert_int_eq(3, set_length(&res));
    mu_assert_int_eq(SET_TRUE, set_contains_str(&res, "apple"));
    mu_assert_int_eq(SET_TRUE, set_contains_str(&res, "pear"));
    mu_assert_int_eq(SET_TRUE, set_contains_str(&res, "both"));
    set_destroy(&res);

    set_init(&res);
    set_intersection(&res, &a, &b);
    mu_assert_int_eq(1, set_length(&res));
    mu_assert_int_eq(SET_TRUE, set_contains_str(&res, "both"));
    set_destroy(&res);

    set_init_alt(&res, 64, hash_other);
    set_difference(&res, &a, &b);
    mu_assert_int_eq(1, set_length(&res));
    mu_assert_int_eq(SET_TRUE, set_contains_str(&res, "apple"));
    set_destroy(&res);

    set_init(&res);
    set_symmetric_difference(&res, &a, &b);
    mu_assert_int_eq(2, set_length(&res));
    mu_assert_int_eq(SET_TRUE, set_contains_str(&res, "apple"));
    mu_assert_int_eq(SET_TRUE, set_contains_str(&res, "pear"));
    set_destroy(&res);

    set_remove_str(&a, "apple");
    mu_assert_int_eq(SET_TRUE, set_is_subset(&a, &b));    /* {both} subset of {pear, both} */
    mu_assert_int_eq(SET_FALSE, set_is_subset(&b, &a));
    set_destroy(&a);
    set_destroy(&b);
}

MU_TEST(test_random_add_remove_with_collisions) {
    /* long, wrapping probe runs on a small table, checked against a model */
    SimpleSet t;
    set_init_alt(&t, 2, hash_poor);
    char present[200] = {0};
    unsigned int seed = 42, step;
    int bad = 0, count = 0;
    for (step = 0; step < 20000 && !bad; ++step) {
        seed = seed * 1103515245u + 12345u;
        int k = (int)((seed >> 8) % 200);
        char key[16];
        snprintf(key, sizeof(key), "key%d", k);
        if ((seed >> 20) & 1) {
            int res = set_add_str(&t, key);
            bad |= res != (present[k] ? SET_ALREADY_PRESENT : SET_TRUE);
            count += !present[k];
            present[k] = 1;
        } else {
            int res = set_remove_str(&t, key);
            bad |= res != (present[k] ? SET_TRUE : SET_FALSE);
            count -= present[k];
            present[k] = 0;
        }
        bad |= set_length(&t) != (uint64_t)count;
    }
    int i;
    for (i = 0; i < 200 && !bad; ++i) {
        char key[16];
        snprintf(key, sizeof(key), "key%d", i);
        bad |= set_contains_str(&t, key) != (present[i] ? SET_TRUE : SET_FALSE);
    }
    set_destroy(&t);
    mu_assert(bad == 0, "set disagreed with the model");
}

/*******************************************************************************
*   Testsuite
*******************************************************************************/
MU_TEST_SUITE(test_suite) {
    MU_SUITE_CONFIGURE(&test_setup, &test_teardown);

    /* setup */
    MU_RUN_TEST(test_default_setup);
    MU_RUN_TEST(test_alt_setup);

    /* add & remove */
    MU_RUN_TEST(test_add_key);
    MU_RUN_TEST(test_add_key_twice);
    MU_RUN_TEST(test_remove_key);
    MU_RUN_TEST(test_set_contains);
    MU_RUN_TEST(test_grow_set);

    MU_RUN_TEST(test_add_string_key);
    MU_RUN_TEST(test_add_string_key_twice);
    MU_RUN_TEST(test_remove_string_key);
    MU_RUN_TEST(test_set_contains_string);

    /* set to array */
    MU_RUN_TEST(test_set_to_array);
    MU_RUN_TEST(test_set_to_array_terminated);

    /* set compare */
    MU_RUN_TEST(test_set_cmp);

    /* set subset and superset*/
    MU_RUN_TEST(test_set_subsets_and_supersets);

    /* union, intersection, difference */
    MU_RUN_TEST(test_set_union);
    MU_RUN_TEST(test_set_union_into_used);
    MU_RUN_TEST(test_set_intersection);
    MU_RUN_TEST(test_set_intersection_into_used);
    MU_RUN_TEST(test_set_intersection_no_overlap);
    MU_RUN_TEST(test_set_difference);
    MU_RUN_TEST(test_set_difference_into_used);
    MU_RUN_TEST(test_set_difference_full_overlap);
    MU_RUN_TEST(test_set_symmetric_difference);
    MU_RUN_TEST(test_set_symmetric_difference_into_used);
    MU_RUN_TEST(test_set_symmetric_difference_same);

    /* regressions */
    MU_RUN_TEST(test_remove_wrapped_probe_run);
    MU_RUN_TEST(test_init_zero_size);
    MU_RUN_TEST(test_operations_across_hash_functions);
    MU_RUN_TEST(test_random_add_remove_with_collisions);
}


int main(void) {
    MU_RUN_SUITE(test_suite);
    MU_REPORT();
    printf("Number failed tests: %d\n", minunit_fail);
    return minunit_fail;
}


/* private function(s) */
static int key_in_array(char** arr, int len, const char* key) {
    for (int i = 0; i < len; ++i) {
        if (strcmp(arr[i], key) == 0)
            return 0;
    }
    return 1;
}
