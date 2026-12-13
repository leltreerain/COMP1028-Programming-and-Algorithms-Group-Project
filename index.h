/**
 *  index.h is basically the 'menu' for our inverted index
 * the header file
 */
#ifndef INDEX_H
#define INDEX_H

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

#endif