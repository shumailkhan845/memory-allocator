
CC = gcc

CFLAGS = -Wall -Wextra -g -Iinclude

SRC = src/allocator.c
TEST = tests/test_allocator.c

OUT = test_allocator

all:
	$(CC) $(CFLAGS) $(SRC) $(TEST) -o $(OUT)

run: all
	./$(OUT)

clean:
	rm -f $(OUT)

.PHONY: all run clean
