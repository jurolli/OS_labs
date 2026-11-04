CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -O2 -D_POSIX_C_SOURCE=200809L -I../common

.PHONY: all clean test
all: build/parent build/child

build/%: src/%.c ../common/division.c ../common/division.h src/shared.h
	mkdir -p build
	$(CC) $(CFLAGS) $< ../common/division.c -o $@

test: all
	printf 'testdata/input.txt\n' | ./build/parent
	@printf 'testdata/zero.txt\n' | ./build/parent ; test $$? -eq 1

clean:
	rm -rf build
