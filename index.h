/**
 *  index.h is basically the 'menu' for our inverted index
 * the header file
 */
#ifndef INDEX_H
#define INDEX_H

#include "document.h"

typedef struct Posting {
    int docID;
    int freq;
    struct Posting *next;
} Posting;

typedef struct TermNode {
    char *term;
    int docFreq;
    Posting *postings;
    Posting *tail;
    struct TermNode *next;
} TermNode;

typedef struct {
    TermNode *head;
    int term_count;
    int posting_count;
} Index;

void index_init(Index *idx);

int index_add_term(Index *idx, const char *term, int docID);

TermNode *index_lookup(const Index *idx, const char *term);

void index_free(Index *idx);

void index_print_stats(const Index *idx);

#define Index_File_Vers 1
#define Max_Saved 250

int index_save(const char *filename, const Document *docs, int doc_count, const Index *idx);

int index_load(const char *filename, Document **docs, int *doc_count, Index *idx);


#endif