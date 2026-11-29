CC=gcc
COMPFLAGS=-Wall -Wpedantic -Winline -Wextra -Wno-long-long
SRCDIR=src
DISTDIR=dist
TESTDIR=tests


all: set
	$(CC) ./$(DISTDIR)/set.o $(CFLAGS) $(COMPFLAGS) ./$(TESTDIR)/set_test.c -o ./$(DISTDIR)/s

debug: COMPFLAGS += -g
debug: all

release: COMPFLAGS += -O3
release: all

# build the tests with AddressSanitizer + UndefinedBehaviorSanitizer; any
# sanitizer report makes the test binary exit non-zero (use `make runtests`)
sanitize: COMPFLAGS += -g -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=undefined
sanitize: test

test: COMPFLAGS += --coverage
test: set
	$(CC) $(DISTDIR)/set.o $(TESTDIR)/testsuite.c $(CCFLAGS) $(COMPFLAGS) -o ./$(DISTDIR)/test -g

set:
	$(CC) -c ./$(SRCDIR)/set.c -o ./$(DISTDIR)/set.o $(COMPFLAGS) $(CFLAGS)

# Allocation-failure tests: the library is compiled with tests/alloc_override.h
# force-included, so its malloc/calloc/realloc calls can be made to fail on
# demand, then tests/alloc_set_test.c sweeps its operations under
# ASan/UBSan (LeakSanitizer on Linux). The harness (tests/alloc_fail.*,
# tests/alloc_override.h) is shared with barrust/c-utils.
ALLOCFLAGS=-g -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=undefined
test-alloc:
	$(CC) $(ALLOCFLAGS) $(COMPFLAGS) $(CCFLAGS) -include $(TESTDIR)/alloc_override.h -c $(SRCDIR)/set.c -o $(DISTDIR)/alloc-set.o
	$(CC) $(ALLOCFLAGS) $(COMPFLAGS) $(CCFLAGS) $(DISTDIR)/alloc-set.o $(TESTDIR)/alloc_fail.c $(TESTDIR)/alloc_set_test.c -lm -o $(DISTDIR)/alloc_test
	./$(DISTDIR)/alloc_test

# The public header must compile on its own (include what it uses)
check-headers:
	$(CC) $(COMPFLAGS) $(CCFLAGS) -Wno-unused-function -fsyntax-only -x c $(SRCDIR)/set.h
	@ echo "header compiles on its own"

# Build (with optimizations) and run the benchmarks in ./benchmarks
BENCHFLAGS=-O2
bench:
	$(CC) $(BENCHFLAGS) $(COMPFLAGS) $(CCFLAGS) benchmarks/set_bench.c $(SRCDIR)/set.c -lm -o $(DISTDIR)/bench
	./$(DISTDIR)/bench

runtests:
	@ if [ -f "./$(DISTDIR)/test" ]; then ./$(DISTDIR)/test; fi

clean:
	if [ -f "./$(DISTDIR)/set.o" ]; then rm -r ./$(DISTDIR)/set.o; fi
	if [ -f "./$(DISTDIR)/s" ]; then rm -r ./$(DISTDIR)/s; fi
	if [ -f "./$(DISTDIR)/test" ]; then rm -rf ./$(DISTDIR)/*.gcno; fi
	if [ -f "./$(DISTDIR)/test" ]; then rm -rf ./$(DISTDIR)/*.gcda; fi
	if [ -f "./$(DISTDIR)/test" ]; then rm -r ./$(DISTDIR)/test; fi
	rm -f ./$(DISTDIR)/alloc-set.o ./$(DISTDIR)/alloc_test ./$(DISTDIR)/bench
	rm -f ./*.gcno
	rm -f ./*.gcda
	rm -f ./*.gcov
