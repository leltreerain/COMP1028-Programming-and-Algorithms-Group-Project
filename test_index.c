#include <stdio.h>
#include "index.h"

static void print_term(const Index *idx, const char *term) {
    TermNode *t = index_lookup(idx, term);
    if (t == NULL) {
        printf("the term %s was not found in the index \n", term);
        return;
    } else {
        printf("%s (docFreq %d): ", t->term, t->docFreq);
        for (Posting *p = t->postings; p != NULL; p = p->next) {
            printf(" Doc %d|%d", p->docID, p->freq);
        }
        printf("\n");
    }
}

int main(void) {
    Index idx;
    index_init(&idx);

    index_add_term(&idx, "renewable", 1);
    index_add_term(&idx, "energy", 1);
    index_add_term(&idx, "energy", 2);
    index_add_term(&idx, "renewable", 2);
    index_add_term(&idx, "energy", 2);
    index_add_term(&idx, "energy", 2);

    print_term(&idx, "energy");
    print_term(&idx, "renewable");
    print_term(&idx, "quantumbanana");
    index_print_stats(&idx);
    index_free(&idx);
    return 0;
}