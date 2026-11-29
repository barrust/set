#include "bench.h"
#include "../src/set.h"

#define NUM_KEYS 1000000
#define OP_KEYS  300000

static char** make_keys(int n, const char* prefix) {
    char** keys = (char**)malloc(n * sizeof(char*));
    int i;
    for (i = 0; i < n; ++i) {
        keys[i] = (char*)malloc(32);
        snprintf(keys[i], 32, "%s-%llu", prefix, (unsigned long long)bench_rand());
    }
    return keys;
}

static void free_keys(char** keys, int n) {
    int i;
    for (i = 0; i < n; ++i)
        free(keys[i]);
    free(keys);
}

int main(void) {
    printf("set\n");
    char** keys = make_keys(NUM_KEYS, "key");
    char** missing = make_keys(NUM_KEYS, "missing");
    int i;

    SimpleSet s;
    set_init(&s);
    BENCH("set_add_str (from 1024 slots)", NUM_KEYS,
          for (i = 0; i < NUM_KEYS; ++i) bench_sink += (unsigned long long)set_add_str(&s, keys[i]));
    BENCH("set_contains_str (present)", NUM_KEYS,
          for (i = 0; i < NUM_KEYS; ++i) bench_sink += (unsigned long long)set_contains_str(&s, keys[i]));
    BENCH("set_contains_str (missing)", NUM_KEYS,
          for (i = 0; i < NUM_KEYS; ++i) bench_sink += (unsigned long long)set_contains_str(&s, missing[i]));
    BENCH("set_add_str (already present)", NUM_KEYS,
          for (i = 0; i < NUM_KEYS; ++i) bench_sink += (unsigned long long)set_add_str(&s, keys[i]));

    uint64_t size = 0;
    char** arr;
    BENCH("set_to_array", NUM_KEYS, arr = set_to_array(&s, &size));
    bench_sink += size;
    for (i = 0; i < (int)size; ++i)
        free(arr[i]);
    free(arr);

    BENCH("set_remove_str (half)", NUM_KEYS / 2,
          for (i = 0; i < NUM_KEYS; i += 2) bench_sink += (unsigned long long)set_remove_str(&s, keys[i]));
    uint64_t remaining = set_length(&s);
    BENCH("set_destroy", remaining, set_destroy(&s));

    /* growth from a tiny table isolates resizing */
    set_init_alt(&s, 4, NULL);
    BENCH("set_add_str (from 4 slots)", NUM_KEYS,
          for (i = 0; i < NUM_KEYS; ++i) bench_sink += (unsigned long long)set_add_str(&s, keys[i]));
    set_destroy(&s);

    /* set operations on two overlapping sets */
    SimpleSet a, b, res;
    set_init(&a);
    set_init(&b);
    for (i = 0; i < OP_KEYS; ++i) {
        set_add_str(&a, keys[i]);
        set_add_str(&b, keys[i + OP_KEYS / 2]);
    }
    set_init(&res);
    BENCH("set_union", OP_KEYS * 2, set_union(&res, &a, &b));
    set_destroy(&res);
    set_init(&res);
    BENCH("set_intersection", OP_KEYS, set_intersection(&res, &a, &b));
    set_destroy(&res);
    set_init(&res);
    BENCH("set_difference", OP_KEYS, set_difference(&res, &a, &b));
    set_destroy(&res);
    set_init(&res);
    BENCH("set_symmetric_difference", OP_KEYS * 2, set_symmetric_difference(&res, &a, &b));
    set_destroy(&res);
    /* comparing equal sets checks every element */
    SimpleSet a2;
    set_init(&a2);
    for (i = 0; i < OP_KEYS; ++i)
        set_add_str(&a2, keys[i]);
    BENCH("set_cmp (equal sets)", OP_KEYS, bench_sink += (unsigned long long)set_cmp(&a, &a2));
    set_destroy(&a2);
    set_destroy(&a);
    set_destroy(&b);

    free_keys(keys, NUM_KEYS);
    free_keys(missing, NUM_KEYS);
    return 0;
}
