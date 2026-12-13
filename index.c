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

static int append_posting(Index *idx, TermNode *t, int docID) {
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

int index_add_term(Index *idx, const char *term, int docID) {
    TermNode *t = index_lookup(idx, term);

    if (t == NULL) {
        t = malloc(sizeof(TermNode));
        if (t == NULL) {
            return 0;
        }
        t->term = malloc(strlen(term) + 1);
        if (t->term == NULL) {
            free(t);
            return 0;
        }
        strcpy(t->term, term);
        t->docFreq = 0;
        t->postings = NULL;
        t->tail = NULL;

        if(!append_posting(idx, t, docID)) {
            free(t->term);
            free(t);
            return 0;
        }
        t->next = idx->head;
        idx->head = t;
        idx->term_count++;
        return 1;
    }

    if (t->term != NULL && t->tail->docID == docID) {
        t->tail->freq++;
        return 1;
    }
    return append_posting(idx, t, docID);
}

void index_free(Index *idx) {
    TermNode *t = idx->head;
    while (t != NULL) {
        TermNode *next_term = t->next;
        Posting *p = t->postings;
        while (p != NULL) {
            Posting *next_p = p->next;
            free(p);
            p = next_p;
        }
        free(t->term);
        free(t);
        t = next_term;
    }
    index_init(idx);
}

void index_print_stats(const Index *idx) {
    printf("Unique terms: %d\n", idx->term_count);
    printf("Posting entries: %d\n", idx->posting_count);
}

