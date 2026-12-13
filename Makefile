CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -g
SRC_DIR ?= ..
CPPFLAGS = -I. -I$(SRC_DIR)

CORPUS ?= $(SRC_DIR)/bbcsport

OBJS = main.o index_file.o document.o index.o search.o

.PHONY: default all tests clean bbcsport_collection.txt

default: search_engine

all: search_engine tests

tests: test_document test_index

search_engine: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

test_document: $(SRC_DIR)/test_document.c document.o
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ $^

test_index: $(SRC_DIR)/test_index.c index.o
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

document.o: $(SRC_DIR)/document.c $(SRC_DIR)/document.h
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@


index.o: $(SRC_DIR)/index.c $(SRC_DIR)/index.h
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

search.o: $(SRC_DIR)/search.c $(SRC_DIR)/search.h $(SRC_DIR)/index.h
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

main.o: main.c index_file.h
index_file.o: index_file.c index_file.h

bbcsport_collection.txt:
	find $(CORPUS) -name '*.txt' ! -name '.*' | LC_ALL=C sort > $@
	@echo "Wrote $$(wc -l < $@) paths to $@"

clean:
	rm -f *.o search_engine test_document test_index
	