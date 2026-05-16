# Compiler & Flags Utama
CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -g

# File Source Code
SRC = arena.c arena_array.c arena_list.c arena_stack.c main.c

# Nama File Output
CLI_TARGET = arena_demo

# Library Flags
LDFLAGS_CLI = -lm

all: $(CLI_TARGET)

$(CLI_TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(CLI_TARGET) $(LDFLAGS_CLI)

run: $(CLI_TARGET)
	./$(CLI_TARGET)

clean:
	rm -f $(CLI_TARGET) *.o