CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -O2 -D_POSIX_C_SOURCE=200809L
LIBFLAGS = -shared -fPIC
RPATH = -Wl,-rpath,'$$ORIGIN'
DL = -ldl

ifeq ($(shell uname),Darwin)
LIBFLAGS = -dynamiclib -install_name @rpath/$(notdir $@)
RPATH = -Wl,-rpath,@loader_path
DL =
endif

.PHONY: all test clean
all: build/linked build/dynamic build/libsecond.so

build:
	mkdir -p build

build/lib%.so: src/%.c src/contract.h | build
	$(CC) $(CFLAGS) $(LIBFLAGS) $< -o $@ -lm

build/linked: src/linked.c src/commands.c src/commands.h src/contract.h build/libfirst.so
	$(CC) $(CFLAGS) src/linked.c src/commands.c -Lbuild -lfirst $(RPATH) -o $@

build/dynamic: src/dynamic.c src/commands.c src/commands.h | build
	$(CC) $(CFLAGS) src/dynamic.c src/commands.c $(DL) -o $@

test: all
	printf '1 0 3.141593 0.1\n2 5 -1 3 3\n' | ./build/linked
	printf '1 0 3.141593 0.1\n2 5 -1 3 3\n0\n1 0 3.141593 0.1\n2 5 -1 3 3\n0\n' | ./build/dynamic

clean:
	rm -rf build
