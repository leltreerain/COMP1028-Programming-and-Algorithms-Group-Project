/**
 * index.c (the inverted index)
 * 
 * builds, searches, frees, saves and loads the inverted index described in index.h
 * 
 * every word is a termnode in one linked list and each termnode has its own
 * linked list of postings (one per document the word appears in)
 * 
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "index.h"

/**
 * sets the index to empty, it doed not free anything, so only call it on a new index
 * or one that has been freed
 */
void index_init(Index *idx) {
    idx->head = NULL;
    idx->term_count = 0;
    idx->posting_count = 0;
}

/**
 * the walker: walks the term list from the head and compares each word with strcmp
 * returns the matching termnode or null if the word is not in the index
 * this is a linear search, O(w), where w is the no. of unique words
 */
TermNode *index_lookup(const Index *idx, const char *term) {
    for (TermNode *t = idx->head; t != NULL; t = t->next) {
        if (strcmp(t->term, term) == 0) {
            return t;
        }
    }
    return NULL;
}

/**
 * adds a new posting for docID
 * we use the tail pointer so we dont have to walk the whole list to find the end
 */
static int append_posting(Index *idx, TermNode *t, int docID) {
    Posting *p = malloc(sizeof(Posting));
    if (p == NULL) {
        return 0;
    }
    p->docID = docID;
    p->freq = 1;
    p->next = NULL;

    if (t->tail == NULL) {
        t->postings = p; // list was empty so p is the first posting
    } else {
        t->tail->next = p; // else link after the current last posting
    }
    t->tail = p;
    t->docFreq++;
    idx->posting_count++;
    return 1;
}

/**
 * records one occurence of term in document docID, there are 3 cases:
 * 1. the word is new -> make a new termnode and give it one posting, put it at the head.
 * 2. the word exists and the last posting is the same document -> just freq++
 * 3. the word exists but this is a new document -> add a new posting at the end.
 */
int index_add_term(Index *idx, const char *term, int docID) {
    TermNode *t = index_lookup(idx, term);

    if (t == NULL) {
        // case 1: new word
        t = malloc(sizeof(TermNode));
        if (t == NULL) {
            return 0;
        }
        t->term = malloc(strlen(term) + 1); // +1 for the '\0' at the end
        if (t->term == NULL) {
            free(t);
            return 0;
        }
        strcpy(t->term, term); // own copy, so the index doesnt depend on the document's memory
        t->docFreq = 0;
        t->postings = NULL;
        t->tail = NULL;

        if(!append_posting(idx, t, docID)) {
            // undo the node we just made so nothing leaks
            free(t->term);
            free(t);
            return 0;
        }
        // insert at the head, O(1) 
        t->next = idx->head;
        idx->head = t;
        idx->term_count++;
        return 1;
    }

    // case 2: same doc as last time, just count it again
    if (t->term != NULL && t->tail->docID == docID) {
        t->tail->freq++;
        return 1;
    }
    // case 3:  word seen before, but in a diff document
    return append_posting(idx, t, docID);
}

/**
 * frees everything the index owns: every posting, every term, string and every
 * termnode, but we save the pointer before freeing cus after free() we are not allowed to
 * read t->next or p->next, the index is reset to empty at the end so it can be reused safely
 */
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

// prints the counters kept in the index struct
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
    fprintf(fp, "DSIR_INDEX %d\n", Index_File_Vers); // header so load can check its our file

    fprintf(fp, "DOCS %d\n", doc_count);
    for (int i = 0; i < doc_count; i++) {
        const Document *doc = &docs[i];
        fprintf(fp, "%d %d %s\n", doc->id, doc->word_count, doc->filename);
    }

    // check every term first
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

    // ferror catches failed fprintf and fclose can also fail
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

    // calloc zeroes the array, so words = null for every doc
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

/**
 * reads the terms part and rebuilds the termnode and posting lists directly and in the same
 * order they were saved using last_term and the tail pointer
 */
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
    // the file must finish with END otherwise it was cutoff or edited
    if (fscanf(fp, " %250s",  term) != 1 || strcmp(term, "END") != 0) {
        return 1;
    }   
    return 0;
}

/**
 * opens filename, checks the header and then loads the documents and the terms
 * returns 0 on success or any error it prints a message and frees everything
 */
int index_load(const char *filename, Document **docs, int *doc_count, Index *idx) {
    int vers;
    FILE *fp = fopen(filename, "r");

    *docs = NULL;
    *doc_count = 0;

    if (fp == NULL) {
        printf("err: cannot open %s\n", filename);
        return 1;
    }

    // checks the header first so we dont try to read some random file as an index
    if (fscanf(fp, "DSIR_INDEX %d", &vers) != 1 || vers != Index_File_Vers) {
        printf("Error: %s is not an index file saved by this program.\n", filename);
        fclose(fp);
        return 1;
    }

    int okay = (load_documents(fp, docs, doc_count) == 0);
    if (okay) {

        // ids are in increasing order, so the last doc has the largest id
        int largest = (*doc_count > 0) ? (*docs)[*doc_count - 1].id : 0;
        okay = (load_terms(fp, idx, largest) == 0); 
    }
    if (!okay) {
        // clean up the partial load, so nothing leaks
        printf("err: %s damaged or incomplete \n", filename);
        free(*docs); // words is null for loaded docs, so one free is enough
        *docs = NULL;
        *doc_count = 0;
        index_free(idx);
        fclose(fp);
        return 1;
    }

    fclose(fp);
    return 0;
}


