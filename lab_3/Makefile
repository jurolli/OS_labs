CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -O2 -pthread
LDFLAGS = -pthread
SRC = src
BUILD = build
OBJS = $(BUILD)/arrays.o $(BUILD)/sum_threads.o

.PHONY: all clean run test

all: $(BUILD)/sum_arrays

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/sum_arrays: $(OBJS) | $(BUILD)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LDFLAGS)

$(BUILD)/arrays.o: $(SRC)/arrays.c $(SRC)/arrays.h | $(BUILD)
	$(CC) $(CFLAGS) -c $(SRC)/arrays.c -o $@

$(BUILD)/sum_threads.o: $(SRC)/sum_threads.c $(SRC)/arrays.h | $(BUILD)
	$(CC) $(CFLAGS) -I$(SRC) -c $(SRC)/sum_threads.c -o $@

run: $(BUILD)/sum_arrays
	./$(BUILD)/sum_arrays 4 8 2000000

clean:
	rm -rf $(BUILD)

test: all
	./build/sum_arrays 4 8 10
	./build/sum_arrays 3 10 4
