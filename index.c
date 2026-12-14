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

/**
 * the saving and loading the index (the persistent index)
 * at first i was planning to make another file for this part, index_file but decided
 * not to and merge it into the index.c so the project has less files in total but with the
 * same functionality
 * 
 * saving walks the term list from head to tail, but only one line per term
 * and loading rebuilds the same linked lists directly. it doesnt call 
 * index_add_term because that searches the whole term list for every word and would be
 * slow as rebuilding from the documents and that is too slow.
 */

int index_save(const char *filename, const Document *docs, int doc_count, const Index *idx) {
    FILE *fp = fopen(filename, "w");
    if (fp == NULL) {
        printf("error: unable to create %s\n", filename);
        return 1;
    }
    fprintf(fp, "DSIR_INDEX %d\n", Index_File_Vers);

    fprintf(fp, "DOCS %d\n", doc_count);
    for (int i = 0; i < doc_count; i++) {
        const Document *doc = &docs[i];
        fprintf(fp, "%d %d %s\n", doc->id, doc->word_count, doc->filename);
    }

    for (TermNode *node = idx->head; node != NULL; node = node->next){
        if (strlen(node->term) > Max_Saved) {
            printf("error: a term is longer than %d leters, cannot save \n", Max_Saved);
            fclose(fp);
            return 1;
        }
    }
    fprintf(fp, "TERMS %d\n", idx->term_count);
    for (TermNode *node = idx->head; node != NULL; node = node->next) {
        fprintf(fp, "%s %d", node->term, node->docFreq);
        for (Posting *p = node->postings; p != NULL; p = p->next) {
            fprintf(fp, " %d:%d", p->docID, p->freq);
        }
        fprintf(fp, "\n");
    }
    fprintf(fp, "END\n");

    int write_err = ferror(fp);
    if (fclose(fp) != 0) {
        write_err = 1;
    }
    if (write_err) {
        printf("error: writing %s failed\n", filename);
        return 1;
    }
    return 0;
}

 /**
  * this reads the document list part into a new array and only id, filename
  * and word_count are stored and words stays NULL and finally returns 0
  * on success and on failed *docs may hold a partial array
  */

static int load_documents(FILE *fp, Document **docs, int *doc_count) {
    int count;
    char line[MAX_FILENAME + 64];
    if (fscanf(fp, " DOCS %d", &count) != 1 || count < 0) {
        return 1;
    }
    if (fgets(line, sizeof(line), fp) == NULL) {
        return 1;
    }

    *docs = calloc((size_t)count + 1, sizeof(Document));
    if (*docs == NULL) {
        return 1;
    }

    for (int i = 0; i < count; i++) {
        int doc_id, word_count, name_start = 0;

        if (fgets(line, sizeof(line), fp) == NULL) {
            return 1;
        }

        line[strcspn(line, "\r\n")] = '\0'; //removing the new line

        if (sscanf(line, "%d %d %n", &doc_id, &word_count, &name_start) != 2
            || name_start == 0 || word_count < 0
            || strlen(line + name_start) >= MAX_FILENAME) {
            return 1;
        }

        if (i > 0 && doc_id <= (*docs)[i - 1].id) {
            return 1;
        }

        (*docs)[i].id = doc_id;
        (*docs)[i].word_count = word_count;
        strcpy((*docs)[i].filename, line + name_start);
        *doc_count = i + 1;
    }
    return 0;
  }

static int load_terms(FILE *fp, Index *idx, int largest_id) {
    int term_count;
    char term[Max_Saved + 1];
    TermNode *last_term = NULL; 

    if (fscanf(fp, " TERMS %d", &term_count) != 1 || term_count < 0) {
        return 1;
    }

    for (int i = 0; i < term_count; i++) {
        int doc_freq;

        if (fscanf(fp, "%250s %d", term, &doc_freq) != 2 || doc_freq < 1) {
            return 1;
        }

        TermNode *node = malloc(sizeof(TermNode));
        if (node == NULL) {
            return 1;
        }
        node->term = malloc(strlen(term) + 1);
        if (node->term == NULL) {
            free(node);
            return 1;
        }
        strcpy(node->term, term);
        node->docFreq = 0;
        node->postings = NULL;
        node->tail = NULL;
        node->next = NULL;
        
        if (last_term == NULL) {
            idx->head = node;
        } else {
            last_term->next = node;
        }
        last_term = node;
        idx->term_count++;

        for (int j = 0; j < doc_freq; j++) {
            int doc_id, freq;
            if (fscanf(fp, " %d:%d", &doc_id, &freq) != 2
                || doc_id < 1 || doc_id > largest_id || freq < 1) {
                return 1;
            }
            Posting *p = malloc(sizeof(Posting));
            if (p == NULL) {
                return 1;
            }
            p->docID = doc_id;
            p->freq = freq;
            p->next = NULL;
            if (node->tail == NULL) {
                node->postings = p;
            } else {
                node->tail->next = p;
            }
            node->tail = p;
            node->docFreq++;
            idx->posting_count++;
        }
    } 
    if (fscanf(fp, " %250s",  term) != 1 || strcmp(term, "END") != 0) {
        return 1;
    }   
    return 0;
}

int index_load(const char *filename, Document **docs, int *doc_count, Index *idx) {
    int vers;
    FILE *fp = fopen(filename, "r");

    *docs = NULL;
    *doc_count = 0;

    if (fp == NULL) {
        printf("err: cannot open %s\n", filename);
        return 1;
    }

    if (fscanf(fp, "DSIR_INDEX %d", &vers) != 1 || vers != Index_File_Vers) {
        printf("Error: %s is not an index file saved by this program.\n", filename);
        fclose(fp);
        return 1;
    }

    int okay = (load_documents(fp, docs, doc_count) == 0);
    if (okay) {
        int largest = (*doc_count > 0) ? (*docs)[*doc_count - 1].id : 0;
        okay = (load_terms(fp, idx, largest) == 0); 
    }
    if (!okay) {
        printf("err: %s damaged or incomplete \n", filename);
        free(*docs);
        *docs = NULL;
        *doc_count = 0;
        index_free(idx);
        fclose(fp);
        return 1;
    }

    fclose(fp);
    return 0;
}


