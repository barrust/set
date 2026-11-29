/*******************************************************************************
***
***     Author: Tyler Barrus
***     email:  barrust@gmail.com
***
***     Version: 0.2.0
***
***     License: MIT 2016
***
*******************************************************************************/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "set.h"

#define MAX_FULLNESS_RATIO 0.25       /* arbitrary */

/* PRIVATE FUNCTIONS */
static uint64_t __default_hash(const char *key, key_size_tt len);
static int __get_index(const SimpleSet *set, const char *key, key_size_tt len, uint64_t hash, uint64_t *index);
static int __assign_node(SimpleSet *set, const char *key, key_size_tt len, uint64_t hash, uint64_t index);
static void __free_index(SimpleSet *set, uint64_t index);
static int __set_contains(const SimpleSet *set, const char *key, key_size_tt len, uint64_t hash);
static int __set_add(SimpleSet *set, const char *key, key_size_tt len, uint64_t hash);
static int __grow(SimpleSet *set);
static void __relayout_after_remove(SimpleSet *set, uint64_t index);
static uint64_t __hash_in(const SimpleSet *set, const SimpleSet *from, const simple_set_node *node);

/*******************************************************************************
***        FUNCTIONS DEFINITIONS
*******************************************************************************/

int set_init_alt(SimpleSet *set, uint64_t num_els, set_hash_function hash) {
    if (num_els == 0)
        num_els = 1;  /* 0 slots would divide by zero on the first operation */
    set->nodes = (simple_set_node**) malloc(num_els * sizeof(simple_set_node*));
    if (set->nodes == NULL) {
        return SET_MALLOC_ERROR;
    }
    set->number_nodes = num_els;
    uint64_t i;
    for (i = 0; i < set->number_nodes; ++i) {
        set->nodes[i] = NULL;
    }
    set->used_nodes = 0;
    set->hash_function = (hash == NULL) ? &__default_hash : hash;
    return SET_TRUE;
}

int set_clear(SimpleSet *set) {
    uint64_t i;
    for(i = 0; i < set->number_nodes; ++i) {
        if (set->nodes[i] != NULL) {
            __free_index(set, i);
        }
    }
    set->used_nodes = 0;
    return SET_TRUE;
}

int set_destroy(SimpleSet *set) {
    set_clear(set);
    free(set->nodes);
    set->number_nodes = 0;
    set->used_nodes = 0;
    set->hash_function = NULL;
    return SET_TRUE;
}

int set_add(SimpleSet *set, const char *key, key_size_tt len) {
    uint64_t hash = set->hash_function(key, len);
    return __set_add(set, key, len, hash);
}

int set_add_str(SimpleSet *set, const char *key) {
    return set_add(set, key, strlen(key));
}

int set_contains(const SimpleSet *set, const char *key, key_size_tt len) {
    uint64_t index, hash = set->hash_function(key, len);
    return __get_index(set, key, len, hash, &index);
}

int set_contains_str(const SimpleSet *set, const char *key) {
    return set_contains(set, key, strlen(key));
}

int set_remove(SimpleSet *set, const char *key, key_size_tt len) {
    uint64_t index, hash = set->hash_function(key, len);
    int pos = __get_index(set, key, len, hash, &index);
    if (pos != SET_TRUE) {
        return pos;
    }
    // remove this node, then re-place the rest of its probe run
    __free_index(set, index);
    --set->used_nodes;
    __relayout_after_remove(set, index);
    return SET_TRUE;
}

int set_remove_str(SimpleSet *set, const char *key) {
    return set_remove(set, key, strlen(key));
}

uint64_t set_length(const SimpleSet *set) {
    return set->used_nodes;
}

char** set_to_array(const SimpleSet *set, uint64_t *size) {
    *size = 0;
    char** results = (char**)calloc(set->used_nodes + 1, sizeof(char*));
    if (results == NULL)
        return NULL;
    uint64_t i, j = 0;
    size_t len;
    for (i = 0; i < set->number_nodes; ++i) {
        if (set->nodes[i] != NULL) {
            len = set->nodes[i]->_len;
            results[j] = (char*)calloc(len + 1, sizeof(char));  /* +1: NUL-terminate */
            if (results[j] == NULL) {  /* out of memory: free what was copied */
                while (j > 0)
                    free(results[--j]);
                free(results);
                return NULL;
            }
            memcpy(results[j], set->nodes[i]->_key, len);
            ++j;
        }
    }
    *size = j;
    return results;
}

int set_union(SimpleSet *res, const SimpleSet *s1, const SimpleSet *s2) {
    if (res->used_nodes != 0) {
        return SET_OCCUPIED_ERROR;
    }
    // loop over both s1 and s2 and get keys and insert them into res
    uint64_t i;
    for (i = 0; i < s1->number_nodes; ++i) {
        if (s1->nodes[i] != NULL) {
            if (__set_add(res, s1->nodes[i]->_key, s1->nodes[i]->_len, __hash_in(res, s1, s1->nodes[i])) == SET_MALLOC_ERROR)
                return SET_MALLOC_ERROR;
        }
    }
    for (i = 0; i < s2->number_nodes; ++i) {
        if (s2->nodes[i] != NULL) {
            if (__set_add(res, s2->nodes[i]->_key, s2->nodes[i]->_len, __hash_in(res, s2, s2->nodes[i])) == SET_MALLOC_ERROR)
                return SET_MALLOC_ERROR;
        }
    }
    return SET_TRUE;
}

int set_intersection(SimpleSet *res, const SimpleSet *s1, const SimpleSet *s2) {
    if (res->used_nodes != 0) {
        return SET_OCCUPIED_ERROR;
    }
    // loop over both one of s1 and s2: get keys, check the other, and insert them into res if it is
    uint64_t i;
    for (i = 0; i < s1->number_nodes; ++i) {
        if (s1->nodes[i] != NULL) {
            if (__set_contains(s2, s1->nodes[i]->_key, s1->nodes[i]->_len, __hash_in(s2, s1, s1->nodes[i])) == SET_TRUE) {
                if (__set_add(res, s1->nodes[i]->_key, s1->nodes[i]->_len, __hash_in(res, s1, s1->nodes[i])) == SET_MALLOC_ERROR)
                    return SET_MALLOC_ERROR;
            }
        }
    }
    return SET_TRUE;
}

/* difference is s1 - s2 */
int set_difference(SimpleSet *res, const SimpleSet *s1, const SimpleSet *s2) {
    if (res->used_nodes != 0) {
        return SET_OCCUPIED_ERROR;
    }
    // loop over s1 and keep only things not in s2
    uint64_t i;
    for (i = 0; i < s1->number_nodes; ++i) {
        if (s1->nodes[i] != NULL) {
            if (__set_contains(s2, s1->nodes[i]->_key, s1->nodes[i]->_len, __hash_in(s2, s1, s1->nodes[i])) != SET_TRUE) {
                if (__set_add(res, s1->nodes[i]->_key, s1->nodes[i]->_len, __hash_in(res, s1, s1->nodes[i])) == SET_MALLOC_ERROR)
                    return SET_MALLOC_ERROR;
            }
        }
    }
    return SET_TRUE;
}

int set_symmetric_difference(SimpleSet *res, const SimpleSet *s1, const SimpleSet *s2) {
    if (res->used_nodes != 0) {
        return SET_OCCUPIED_ERROR;
    }
    uint64_t i;
    // loop over set 1 and add elements that are unique to set 1
    for (i = 0; i < s1->number_nodes; ++i) {
        if (s1->nodes[i] != NULL) {
            if (__set_contains(s2, s1->nodes[i]->_key, s1->nodes[i]->_len, __hash_in(s2, s1, s1->nodes[i])) != SET_TRUE) {
                if (__set_add(res, s1->nodes[i]->_key, s1->nodes[i]->_len, __hash_in(res, s1, s1->nodes[i])) == SET_MALLOC_ERROR)
                    return SET_MALLOC_ERROR;
            }
        }
    }
    // loop over set 2 and add elements that are unique to set 2
    for (i = 0; i < s2->number_nodes; ++i) {
        if (s2->nodes[i] != NULL) {
            if (__set_contains(s1, s2->nodes[i]->_key, s2->nodes[i]->_len, __hash_in(s1, s2, s2->nodes[i])) != SET_TRUE) {
                if (__set_add(res, s2->nodes[i]->_key, s2->nodes[i]->_len, __hash_in(res, s2, s2->nodes[i])) == SET_MALLOC_ERROR)
                    return SET_MALLOC_ERROR;
            }
        }
    }
    return SET_TRUE;
}

int set_is_subset(const SimpleSet *test, const SimpleSet *against) {
    uint64_t i;
    for (i = 0; i < test->number_nodes; ++i) {
        if (test->nodes[i] != NULL) {
            if (__set_contains(against, test->nodes[i]->_key, test->nodes[i]->_len, __hash_in(against, test, test->nodes[i])) != SET_TRUE) {
                return SET_FALSE;
            }
        }
    }
    return SET_TRUE;
}

int set_is_subset_strict(const SimpleSet *test, const SimpleSet *against) {
    if (test->used_nodes >= against->used_nodes) {
        return SET_FALSE;
    }
    return set_is_subset(test, against);
}

int set_cmp(const SimpleSet *left, const SimpleSet *right) {
    if (left->used_nodes < right->used_nodes) {
        return SET_RIGHT_GREATER;
    } else if (right->used_nodes < left->used_nodes) {
        return SET_LEFT_GREATER;
    }
    uint64_t i;
    for (i = 0; i < left->number_nodes; ++i) {
        if (left->nodes[i] != NULL) {
            if (__set_contains(right, left->nodes[i]->_key, left->nodes[i]->_len, __hash_in(right, left, left->nodes[i])) != SET_TRUE) {
                return SET_UNEQUAL;
            }
        }
    }

    return SET_EQUAL;
}


/*******************************************************************************
***        PRIVATE FUNCTIONS
*******************************************************************************/
static uint64_t __default_hash(const char *key, key_size_tt len) {
    // FNV-1a hash (http://www.isthe.com/chongo/tech/comp/fnv/)
    uint64_t h = 14695981039346656037ULL; // FNV_OFFSET 64 bit
    for (size_t i = 0; i < len; ++i) {
        h = h ^ (unsigned char) key[i];
        h = h * 1099511628211ULL; // FNV_PRIME 64 bit
    }
    return h;
}

static int __set_contains(const SimpleSet *set, const char *key, key_size_tt len, uint64_t hash) {
    uint64_t index;
    return __get_index(set, key, len, hash, &index);
}

static int __set_add(SimpleSet *set, const char *key, key_size_tt len, uint64_t hash) {
    uint64_t index;
    int res = __get_index(set, key, len, hash, &index);
    if (res == SET_TRUE)
        return SET_ALREADY_PRESENT;

    // Expand nodes if we are close to our desired fullness; the open slot
    // found above is only valid if the table didn't change
    if ((float)set->used_nodes / set->number_nodes > MAX_FULLNESS_RATIO) {
        if (__grow(set) != SET_TRUE)
            return SET_MALLOC_ERROR;
        res = __get_index(set, key, len, hash, &index);
    }
    // add element in
    if (res == SET_FALSE) { // this is the first open slot
        if (__assign_node(set, key, len, hash, index) != SET_TRUE)
            return SET_MALLOC_ERROR;
        ++set->used_nodes;
        return SET_TRUE;
    }
    return res;
}

static int __get_index(const SimpleSet *set, const char *key, key_size_tt len, uint64_t hash, uint64_t *index) {
    uint64_t i, idx;
    idx = hash % set->number_nodes;
    i = idx;
    while (1) {
        if (set->nodes[i] == NULL) {
            *index = i;
            return SET_FALSE; // not here OR first open slot
        } else if (hash == set->nodes[i]->_hash && len == set->nodes[i]->_len && memcmp(key, set->nodes[i]->_key, len) == 0) {
            *index = i;
            return SET_TRUE;
        }
        ++i;
        if (i == set->number_nodes)
            i = 0;
        if (i == idx) // this means we went all the way around and the set is full
            return SET_CIRCULAR_ERROR;
    }
}

static int __assign_node(SimpleSet *set, const char *key, key_size_tt len, uint64_t hash, uint64_t index) {
    /* one allocation: the key is stored (NUL-terminated) right after the node,
       halving allocations and keeping the key next to the node in memory */
    simple_set_node* node = (simple_set_node*)malloc(sizeof(simple_set_node) + len + 1);
    if (node == NULL)
        return SET_MALLOC_ERROR;
    node->_key = (char*)(node + 1);
    memcpy(node->_key, key, len);
    node->_key[len] = '\0';
    node->_len = len;
    node->_hash = hash;
    set->nodes[index] = node;
    return SET_TRUE;
}

static void __free_index(SimpleSet *set, uint64_t index) {
    free(set->nodes[index]);  /* the key is part of the same allocation */
    set->nodes[index] = NULL;
}

/*  Double the table: build the new array and move each node's pointer into
    its slot there. On allocation failure the set is left unchanged. */
static int __grow(SimpleSet *set) {
    uint64_t num_els = set->number_nodes * 2;  // we want to double each time
    simple_set_node** nodes = (simple_set_node**)calloc(num_els, sizeof(simple_set_node*));
    if (nodes == NULL)
        return SET_MALLOC_ERROR;
    uint64_t i;
    for (i = 0; i < set->number_nodes; ++i) {
        simple_set_node* node = set->nodes[i];
        if (node == NULL)
            continue;
        uint64_t idx = node->_hash % num_els;
        while (nodes[idx] != NULL)  // keys are unique, so just find the first open slot
            idx = (idx + 1 == num_els) ? 0 : idx + 1;
        nodes[idx] = node;
    }
    free(set->nodes);
    set->nodes = nodes;
    set->number_nodes = num_els;
    return SET_TRUE;
}

/*  After the node at `index` was removed, re-place each following node in the
    same probe run (up to the next empty slot, wrapping around the end of the
    table) so lookups that probed past `index` still find them. */
static void __relayout_after_remove(SimpleSet *set, uint64_t index) {
    uint64_t i = (index + 1 == set->number_nodes) ? 0 : index + 1;
    while (set->nodes[i] != NULL) {
        simple_set_node* node = set->nodes[i];
        set->nodes[i] = NULL;
        uint64_t idx;
        __get_index(set, node->_key, node->_len, node->_hash, &idx);  // first open slot for it
        set->nodes[idx] = node;
        i = (i + 1 == set->number_nodes) ? 0 : i + 1;
    }
}

/*  The hash of `node` (from set `from`) as used by `set`: the stored hash if
    both sets use the same hash function, otherwise rehash with `set`'s. */
static uint64_t __hash_in(const SimpleSet *set, const SimpleSet *from, const simple_set_node *node) {
    if (set->hash_function == from->hash_function)
        return node->_hash;
    return set->hash_function(node->_key, node->_len);
}
