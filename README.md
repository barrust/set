# set

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](https://opensource.org/licenses/MIT)
[![GitHub release](https://img.shields.io/github/v/release/barrust/set.svg)](https://github.com/barrust/set/releases)
[![C/C++ CI](https://github.com/barrust/set/workflows/C/C++%20CI/badge.svg?branch=master)](https://github.com/barrust/set/actions)
[![codecov](https://codecov.io/gh/barrust/set/branch/master/graph/badge.svg)](https://codecov.io/gh/barrust/set)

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

Due to the the overhead of enforcing thread safety, it is up to the user to
ensure that each thread has controlled access to the set. For **OpenMP** code,
the following should suffice.

``` c
#include "set.h"
#include <omp.h>

int main(int argc, char** argv) {
    SimpleSet set;
    set_init(&set);
    int i;
    #pragma omp parallel for private(i)
    for (i = 0; i < 500000; i++) {
        char key[KEY_LEN] = {0};
        sprintf(key, "%d", i);
        #pragma omp critical (set_lock)
        {
            set_add_str(&set, key);
        }
    }
    set_destroy(&set);
}
```

All but `set_contains` needs to be guarded against race conditions as the set
will grow as needed. Set comparison functions (union, intersect, etc.) should
be done on non-changing sets.

## Required Compile Flags:
   None

## Development

* `make test` builds the test suite and `make runtests` runs it
* `make sanitize` builds the tests with AddressSanitizer and UndefinedBehaviorSanitizer (then `make runtests`)
* `make test-alloc` runs the allocation-failure tests: every allocation the library makes is made to fail in turn, under the sanitizers
* `make check-headers` checks that the public header compiles on its own
* `make bench` builds and runs the benchmarks in `./benchmarks`
