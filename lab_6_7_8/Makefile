CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -O2 -D_POSIX_C_SOURCE=200809L
ifeq ($(shell uname),Darwin)
CFLAGS += -D_DARWIN_C_SOURCE -I/opt/homebrew/include -I/usr/local/include
LDFLAGS += -L/opt/homebrew/lib -L/usr/local/lib
endif

.PHONY: all clean test
all: build/controller

build/controller: src/controller.c src/network.c src/worker.c src/network.h
	mkdir -p build
	$(CC) $(CFLAGS) src/controller.c src/network.c src/worker.c $(LDFLAGS) -lzmq -o $@

test: all
	printf 'create 10 -1\ncreate 20 10\nexec 10 start\nexec 20 time\nping 20\nremove 10\nping 20\nremove 20\n' | ./build/controller

clean:
	rm -rf build
