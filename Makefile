CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -O2
CPPFLAGS = -Iinclude

APP = huffman
TEST = test_huffman
SOURCES = src/main.c src/huffman.c
TEST_SOURCE = tests/test_huffman.c

.PHONY: all run test clean

all: $(APP)

$(APP): $(SOURCES) include/huffman.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) -o $(APP)

run: $(APP)
	./$(APP)

$(TEST): $(TEST_SOURCE) src/huffman.c include/huffman.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(TEST_SOURCE) src/huffman.c -o $(TEST)

test: $(TEST)
	./$(TEST)

clean:
	rm -f $(APP) $(TEST) $(APP).exe $(TEST).exe
