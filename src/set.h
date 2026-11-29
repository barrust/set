#ifndef BARRUST_SIMPLE_SET_H__
#define BARRUST_SIMPLE_SET_H__
/*******************************************************************************
***
***     Author: Tyler Barrus
***     email:  barrust@gmail.com
***
***     Version: 0.2.0
***     Purpose: Simple, yet effective, set implementation
***
***     License: MIT 2016
***
***     URL: https://github.com/barrust/set
***
*******************************************************************************/

#ifdef __cplusplus
extern "C" {
#endif

#include <inttypes.h>       /* uint64_t */
#include <stddef.h>         /* size_t */


/* https://gcc.gnu.org/onlinedocs/gcc/Alternate-Keywords.html#Alternate-Keywords */
#ifndef __GNUC__
#define __inline__ inline
#endif

// Let the user specify a custom size type so the struct size can be minimized.
#ifndef SET_KEY_SIZE_TYPE
#define SET_KEY_SIZE_TYPE size_t
#endif

/*  Thread safety: the set does no locking. Functions taking a
    `const SimpleSet*` only read the set and may be called from several threads
    at once, as long as no thread is changing that set. Every other function
    changes the set (adding may grow the table, removing moves elements), so
    while one runs on a set no other thread may use that set, even to read.
    Different sets are independent. See README "Thread safety". */

typedef SET_KEY_SIZE_TYPE key_size_tt;
typedef uint64_t (*set_hash_function) (const char *key, key_size_tt len);

typedef struct  {
    key_size_tt _len;
    char* _key;
    uint64_t _hash;
} SimpleSetNode, simple_set_node;

typedef struct  {
    simple_set_node **nodes;
    uint64_t number_nodes;
    uint64_t used_nodes;
    set_hash_function hash_function;
} SimpleSet, simple_set;



/*  Initialize the set either with default parameters (hash function and space)
    or optionally set the set with specifed values (num_els of 0 is treated as 1)

    Returns:
        SET_MALLOC_ERROR: If an error occured setting up the memory
        SET_TRUE: On success
*/
int set_init_alt(SimpleSet *set, uint64_t num_els, set_hash_function hash);
static __inline__ int set_init(SimpleSet *set) {
    return set_init_alt(set, 1024, NULL);
}

/* Utility function to clear out the set */
int set_clear(SimpleSet *set);

/* Free all memory that is part of the set */
int set_destroy(SimpleSet *set);

/*  Add element to set

    Returns:
        SET_TRUE if added
        SET_ALREADY_PRESENT if already present
        SET_CIRCULAR_ERROR if set is completely full
        SET_MALLOC_ERROR if unable to grow the set
    NOTE: SET_CIRCULAR_ERROR should never happen, but is there for insurance!
*/
int set_add(SimpleSet *set, const char *key, key_size_tt len);

/*  Add string element to set

    Returns:
        SET_TRUE if added
        SET_ALREADY_PRESENT if already present
        SET_CIRCULAR_ERROR if set is completely full
        SET_MALLOC_ERROR if unable to grow the set
    NOTE: SET_CIRCULAR_ERROR should never happen, but is there for insurance!
*/
int set_add_str(SimpleSet *set, const char *key);

/*  Remove element from the set

    Returns:
        SET_TRUE if removed
        SET_FALSE if not present
*/
int set_remove(SimpleSet *set, const char *key, key_size_tt len);

/*  Remove string element from the set

    Returns:
        SET_TRUE if removed
        SET_FALSE if not present
*/
int set_remove_str(SimpleSet *set, const char *key);

/*  Check if key in set

    Returns:
        SET_TRUE if present,
        SET_FALSE if not found
        SET_CIRCULAR_ERROR if set is full and not found
    NOTE: SET_CIRCULAR_ERROR should never happen, but is there for insurance!
*/
int set_contains(const SimpleSet *set, const char *key, key_size_tt len);

/*  Check if string key in set

    Returns:
        SET_TRUE if present,
        SET_FALSE if not found
        SET_CIRCULAR_ERROR if set is full and not found
    NOTE: SET_CIRCULAR_ERROR should never happen, but is there for insurance!
*/
int set_contains_str(const SimpleSet *set, const char *key);

/* Return the number of elements in the set */
uint64_t set_length(const SimpleSet *set);

/*  Set res to the union of s1 and s2
    res = s1 ∪ s2

    The union of a set A with a B is the set of elements that are in either
    set A or B. The union is denoted as A ∪ B

    Returns (also for intersection, difference and symmetric difference):
        SET_TRUE on success
        SET_OCCUPIED_ERROR if res is not empty
        SET_MALLOC_ERROR if memory can't be allocated (res is then incomplete)
*/
int set_union(SimpleSet *res, const SimpleSet *s1, const SimpleSet *s2);

/*  Set res to the intersection of s1 and s2
    res = s1 ∩ s2

    The intersection of a set A with a B is the set of elements that are in
    both set A and B. The intersection is denoted as A ∩ B
*/
int set_intersection(SimpleSet *res, const SimpleSet *s1, const SimpleSet *s2);

/*  Set res to the difference between s1 and s2
    res = s1∖ s2

    The set difference between two sets A and B is written A ∖ B, and means
    the set that consists of the elements of A which are not elements
    of B: x ∈ A ∖ B ⟺ x ∈ A ∧ x ∉ B. Another frequently seen notation
    for S ∖ T is S − T.
*/
int set_difference(SimpleSet *res, const SimpleSet *s1, const SimpleSet *s2);

/*  Set res to the symmetric difference between s1 and s2
    res = s1 △ s2

    The symmetric difference of two sets A and B is the set of elements either
    in A or in B but not in both. Symmetric difference is denoted
    A △ B or A * B
*/
int set_symmetric_difference(SimpleSet *res, const SimpleSet *s1, const SimpleSet *s2);

/*  Return SET_TRUE if test is fully contained in s2; returns SET_FALSE
    otherwise
    test ⊆ against

    A set A is a subset of another set B if all elements of the set A are
    elements of the set B. In other words, the set A is contained inside
    the set B. The subset relationship is denoted as A ⊆ B
*/
int set_is_subset(const SimpleSet *test, const SimpleSet *against);

/*  Inverse of subset; return SET_TRUE if set test fully contains
    (including equal to) set against; return SET_FALSE otherwise
    test ⊇ against

    Superset Definition: A set A is a superset of another set B if all
    elements of the set B are elements of the set A. The superset
    relationship is denoted as A ⊇ B
*/
static __inline__ int set_is_superset(const SimpleSet *test, const SimpleSet *against) {
    return set_is_subset(against, test);
}

/*  Strict subset ensures that the test is a subset of against, but that
    the two are also not equal.
    test ⊂ against

    Set A is a strict subset of another set B if all elements of the set A
    are elements of the set B. In other words, the set A is contained inside
    the set B. A ≠ B is required. The strict subset relationship is denoted
    as A ⊂ B
*/
int set_is_subset_strict(const SimpleSet *test, const SimpleSet *against);

/*  Strict superset ensures that the test is a superset of against, but that
    the two are also not equal.
    test ⊃ against

    Strict Superset Definition: A set A is a superset of another set B if
    all elements of the set B are elements of the set A. A ≠ B is required.
    The superset relationship is denoted as A ⊃ B
*/
static __inline__ int set_is_superset_strict(const SimpleSet *test, const SimpleSet *against) {
    return set_is_subset_strict(against, test);
}

/*  Return an array of the elements in the set (NULL, with size 0, if memory
    can't be allocated); each element is a copy of the
    key followed by a terminating '\0' (a key that itself contains '\0'
    bytes will look truncated when read as a string)
    NOTE: Up to the caller to free the memory */
char** set_to_array(const SimpleSet *set, uint64_t *size);

/*  Compare two sets for equality (size, keys same, etc)

    Returns:
        SET_RIGHT_GREATER if left is less than right
        SET_LEFT_GREATER if right is less than left
        SET_EQUAL if left is the same size as right and keys match
        SET_UNEQUAL if size is the same but elements are different
*/
int set_cmp(const SimpleSet *left, const SimpleSet *right);

// void set_printf(SimpleSet *set);                                           /* TODO: implement */

#define SET_TRUE 0
#define SET_FALSE -1
#define SET_MALLOC_ERROR -2
#define SET_CIRCULAR_ERROR -3
#define SET_OCCUPIED_ERROR -4
#define SET_ALREADY_PRESENT 1

#define SET_RIGHT_GREATER 3
#define SET_LEFT_GREATER 1
#define SET_EQUAL 0
#define SET_UNEQUAL 2


#ifdef __cplusplus
} // extern "C"
#endif

#endif /* END SIMPLE SET HEADER */
