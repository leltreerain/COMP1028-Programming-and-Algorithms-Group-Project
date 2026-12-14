/**
 * test_index.c is basically a unit test for the inverted index
 * 
 * builds a tiny index by hand so the result can be worked out and 
 * compared with what the program prints
 * it does not test index_save and index_load
 * 
 * expected output:
 * energy (docFreq 2):  Doc 1|1 Doc 2|3
 * renewable (docFreq 2):  Doc 1|1 Doc 2|1
 * the term quantumbanana was not found in the index
 * Unique terms: 2
 * Posting entries: 4
 */

#include <stdio.h>
#include "index.h"

/**
 * looks up term and prints its docFreq and every posting as "Doc docid|freq"
 * or not found message if index_lookup returns null
 */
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