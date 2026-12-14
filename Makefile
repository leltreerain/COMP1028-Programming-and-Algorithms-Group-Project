# makefile - builds the search engine and the unit tests
# usage -> README

CC = gcc
# compiler and flags

CFLAGS = -std=c11 -Wall -Wextra -g
SRC_DIR ?= . 
# -I tells the gcc which folders to look in for the .h files

CPPFLAGS = -I. -I$(SRC_DIR)

CORPUS ?= $(SRC_DIR)/bbcsport
# folder with the bccsport docs, used by bbcsport_collection.txt target

OBJS = main.o document.o index.o search.o
# obj files that are linked together into search_engine

.PHONY: default all tests clean bbcsport_collection.txt


default: search_engine
# the first target is what plain make builds

all: search_engine tests

tests: test_document test_index

search_engine: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)
# link all the obj files into the file program and $@ = target name

test_document: $(SRC_DIR)/test_document.c document.o
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ $^

test_index: $(SRC_DIR)/test_index.c index.o
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@
# general rule: any .o is compiled from the .c with the same name 
# $< is the first requisite, -c = compile only, dont link

document.o: $(SRC_DIR)/document.c $(SRC_DIR)/document.h
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@


index.o: $(SRC_DIR)/index.c $(SRC_DIR)/index.h
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

search.o: $(SRC_DIR)/search.c $(SRC_DIR)/search.h $(SRC_DIR)/index.h
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@



main.o: main.c document.h index.h search.h
# this line just adds the headers so main.o is rebuilt when of them changes


bbcsport_collection.txt:
	find $(CORPUS) -name '*.txt' ! -name '.*' | LC_ALL=C sort > $@
	@echo "Wrote $$(wc -l < $@) paths to $@"

# delete everything make built
clean:
	rm -f *.o search_engine test_document test_index
	