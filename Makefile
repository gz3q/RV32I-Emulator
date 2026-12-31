CC = gcc
SAN_FLAGS = -fsanitize=address
CFLAGS = -Wall -Wextra -g -O0

TEST_OBJECTS = test_decoder.o

.PHONY = all clean

all: main test_decoder

main: main.c instruction_decoder.c
	$(CC) $(SAN_FLAGS) $(CFLAGS) $^ -o $@

test_decoder: tests/test_decoder.c instruction_decoder.c
	$(CC) $(CFLAGS) -I. $^ -o $@

clean:
	rm -f main test_decoder



