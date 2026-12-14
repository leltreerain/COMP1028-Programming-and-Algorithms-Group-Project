# COMP1028-Programming-and-Algorithms-Group-Project

Team:
1. Huang Guoming 20802056 - Document loader and Tokenizer (document.c, document.h, test_document.c)
2. Shi Aoru 20900126 - Main menu (main.c)
3. Guangxin Li 20900768 - Query processing and ranked search (search.c, search.h)
4. Asad Bakshi 20900931 - Inverted index, save/load and makefile (index.c, index.h, test_index.c and makefile)

Files:
1. main.c : menu and program flow 
2. document.c/.h : file loader, reads a list file and gives each document a unique ID and also tokenizes text
3. index.c/.h : inverted index (terms, postings) plus saving and loading the index
4. search.c/.h : query processor and ranking
5. test_document.c, test_index.c : small test programs for the modules
6. makefile : build instructions
7. bbcsport/ : document collection (the corpus)
8. collection.txt, documents/ : small sample collection for testing


Build: 
requires gcc and make
make 
make tests # optional
test_document and test_index

Without make:
gcc -std=c11 - Wall -Wextra -g -o search_engine main.c document.c
index.c search.c

Run:
make bbcsport_collection.txt
./search_engine

Menu:
Option   :   Action
    1       Load collection (enter a list file)
    2       Build index
    3       Search (enter query and how many results to show)
    4       Show stats
    5       Save report to report.txt
    6       Save index to a file
    7       Load index from a file
    8       View a document by ID
    0       Exit

How it works:
File loader -> Tokenizer -> Inverted index -> Query processor

1. the loader reads each file listed in the collection file and gives it a unique id. missing, empty or unreadable files are reported and skipped.
2. the tokenizer splits text into lowercase words.
3. the index stores for each term, the documents it appears in and how often
4. a query is tokenized the same way. matching documents are scored by term frequency and shown in ranked order with document id, score and file name

Known limiitations: 
1. Building the index takes a longer time because term lookup uses a linked list.

Other:
1. AI assistance is recorded in the AI usage log 
2. Engineering evidence also recorded in the provided file
3. Final report in the 



