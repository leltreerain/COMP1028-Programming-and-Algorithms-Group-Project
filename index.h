/**
 *  index.h is basically the 'menu' for our inverted index
 * the header file
 */

#ifndef INDEX_H
#define INDEX_H

#include "document.h" // used by index_save and index_load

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

/**
 * Persistent Index: basically saving and loading the index
 * 
 * The index is saved as a plain txt file so it can be reloaded without
 * reading every document again and the file format is like
 * DSIR_INDEX 1
 * DOCS -> this is the number of documents 
 * 1 312 bbcsport/athletics/001.txt -> docID, wordcount and filename
 * ...
 * TERMS 13579 -> and this is the number of unique terms
 * energy 2 1:1 2:3
 * ...
 * END
 */

#define Index_File_Vers 1
#define Max_Saved 250 // this is the longest term that can be saved.

// this basically just writes the document list and the index, and returns 0 on success.
int index_save(const char *filename, const Document *docs, int doc_count, const Index *idx);



/**
 * read filename, and *docs is set to a new array of doc_count documents that hold only id, filename
 * and word_count (words = NULL) and the idx is filled
 * idx must be empty and on failure everything read so far is freed
 * and finally return 0 on success
 */
int index_load(const char *filename, Document **docs, int *doc_count, Index *idx);


#endif