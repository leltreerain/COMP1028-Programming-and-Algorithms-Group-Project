#include "search.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>
void search(const Index *idx, const char *query, Result results[], int n, int top) {
    char words[256][256];
    int count = 0, i, j, k;
    for (i = 0; i < n; i++) results[i].score = 0;
    while (*query) {
        char word[256]; int len = 0, duplicate = 0;
        while (*query && !isalpha((unsigned char)*query)) query++;
        while (*query && isalpha((unsigned char)*query)) {
            if (len < 255) word[len++] = (char)tolower((unsigned char)*query);
            query++;
        }
        word[len] = '\0';
        if (!len) continue;
        for (i = 0; i < count; i++) if (!strcmp(words[i], word)) duplicate = 1;
        if (duplicate) continue;
        if (count == 256) { puts("Too many query terms."); return; }
        strcpy(words[count++], word);
        const TermNode *t = index_lookup(idx, word);
        if (!t) continue;
        const Posting *p = t->postings;
        while (p != NULL) {
            for (k = 0; k < n; k++) {
                if (results[k].docID == p->docID) {
                    results[k].score += p->freq;
                    break;
                }
            }
            p = p->next;
        }
    }
    if (!count) { puts("Empty query."); return; }
    for (i = 0; i < n - 1; i++) {
        for (j = 0; j < n - 1 - i; j++) {
            if (results[j].score < results[j+1].score ||
                (results[j].score == results[j+1].score && results[j].docID > results[j+1].docID)) {
                Result temp = results[j]; results[j] = results[j+1]; results[j+1] = temp;
            }
        }
    }
    if (!n || !results[0].score) { puts("No matching documents."); return; }
    puts("Rank  File          Score");
    for (i = 0; i < n && i < top && results[i].score > 0; i++)
        printf("%d     %-13s %d\n", i+1, results[i].name, results[i].score);
}
