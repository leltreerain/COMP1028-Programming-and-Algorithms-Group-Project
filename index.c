#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "index.h"

void index_init(Index *idx) {
    idx->head = NULL;
    idx->term_count = 0;
    idx->posting_count = 0;
}

TermNode *index_lookup(const Index *idx, const char *term) {
    for (TermNode *t = idx->head; t != NULL; t = t->next) {
        if (strcmp(t->term, term) == 0) {
            return t;
        }
    }
    return NULL;
}

static int appendPosting(Index *idx, TermNode *t, int docID) {
    Posting *p = malloc(sizeof(Posting));
    if (p == NULL) {
        return 0;
    }
    p->docID = docID;
    p->freq = 1;
    p->next = NULL;

    if (t->tail == NULL) {
        t->postings = p;
    } else {
        t->tail->next = p;
    }
    t->tail = p;
    t->docFreq++;
    idx->posting_count++;
    return 1;
}

