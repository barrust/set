# set

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](https://opensource.org/licenses/MIT)
[![GitHub release](https://img.shields.io/github/v/release/barrust/set.svg)](https://github.com/barrust/set/releases)
[![C/C++ CI](https://github.com/barrust/set/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/barrust/set/actions/workflows/ci.yml)
[![codecov](https://codecov.io/gh/barrust/set/branch/main/graph/badge.svg)](https://codecov.io/gh/barrust/set)

A simple set implementation in **C**

Sets allow for quick checks for inclusion and exclusion

This implementation provides a simple and generally quick method to get set functionality into a C program quickly. It was developed to provide a basis for testing and benchmarking performance along with providing a purposeful, low overhead library. There are two groups of functions for handling individual members. For strings, there is `set_add_str`, `set_contains_str` and `set_remove_str`. For arbitrary data, there is `set_add`, `set_contains` and `set_remove`. The string functions expect a NUL-terminated string while the other functions accept a key and a length — `set_add_str(&set, "black")` and `set_add(&set, "black", 5)` perform the same operation.

To use the library, copy the `src/set.h` and `src/set.c` files into your project and include it where needed.

## License
MIT 2016

# Main Features

* Union, intersection, difference, and semantic difference
* Standard and Strict subset and superset checks
* Simple method to change the hashing function if desired
* Add, check, and remove elements in a the set

## Future Enhancements

* In place union - add to an already created Set
* Print statistics about the set


## Usage:
``` c
// Defining key size type is optional but can be used to optimize memory usage.
#define SET_KEY_SIZE_TYPE uint16_t
#include "set.h"

#include <stdio.h>

int main(int argc, char** argv) {
    SimpleSet set;
    set_init(&set);
    set_add_str(&set, "orange");
    set_add_str(&set, "blue");
    set_add_str(&set, "red");
    set_add_str(&set, "green");
    set_add_str(&set, "yellow");

    // Or `set_add(&set, "yellow", strlen("yellow"));`

    if (set_contains_str(&set, "yellow") == SET_TRUE) {
        printf("Set contains 'yellow'!\n");
    } else {
        printf("Set does not contains 'yellow'!\n");
    }

    if (set_contains_str(&set, "purple") == SET_TRUE) {
        printf("Set contains 'purple'!\n");
    } else {
        printf("Set does not contains 'purple'!\n");
    }

    set_destroy(&set);
}
```

## Thread safety

The set does no locking of its own: the caller decides how threads share it.
The rules are:

* Functions that take a `const SimpleSet*` only read the set:
  `set_contains`, `set_contains_str`, `set_length`, `set_to_array`,
  `set_cmp`, the subset / superset checks, and the input sets of
  `set_union`, `set_intersection`, `set_difference` and
  `set_symmetric_difference`. Any number of threads can call these at the
  same time, **as long as no thread is changing that set**.
* Everything else changes the set (`set_add`, `set_remove`, `set_clear`,
  `set_destroy`, and the result set of the set operations). Adding can grow
  the table and removing moves elements, so while one thread is changing a
  set no other thread may use it at all, even to read.
* Different sets are independent: threads can change different sets at the
  same time without any locking.

For **OpenMP** code, guard the changes with a critical section (or a lock):

``` c
#include <stdio.h>
#include "set.h"

int main(void) {
    SimpleSet set;
    set_init(&set);
    int i;
    #pragma omp parallel for
    for (i = 0; i < 500000; i++) {
        char key[32];
        snprintf(key, sizeof(key), "%d", i);  /* expensive work: outside the lock */
        #pragma omp critical (set_lock)
        set_add_str(&set, key);
    }
    set_destroy(&set);
    return 0;
}
```

Adding to a set is fast (tens of nanoseconds) and only one thread can change
a set at a time, so extra threads don't make adding itself faster; they help
when producing the keys is the expensive part. Keep that work outside the
critical section, as above.

## Required Compile Flags:
   None

## Development

* `make test` builds the test suite and `make runtests` runs it
* `make sanitize` builds the tests with AddressSanitizer and UndefinedBehaviorSanitizer (then `make runtests`)
* `make test-alloc` runs the allocation-failure tests: every allocation the library makes is made to fail in turn, under the sanitizers
* `make check-headers` checks that the public header compiles on its own
* `make bench` builds and runs the benchmarks in `./benchmarks`
