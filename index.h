/**
 *  index.h is basically the 'menu' for our inverted index
 * it lists the structs and the functions that the rest of the program can use
 * 
 * an inverted index maps each word (term) to the list of docs it appears
 * in, so a search can jump straight to the docs for a word instead 
 * of reading every document again
 * 
 */

#ifndef INDEX_H
#define INDEX_H

#include "document.h" // used by index_save and index_load

// one posting = "this word appears in doc docid, freq times"
typedef struct Posting {
    int docID; // id of document the word was found in
    int freq; // and this is how many times the word appears in the doc
    struct Posting *next; // next posting for the same word (NULL at the end)
} Posting;


// one TermNode per unique word in the whole collection
typedef struct TermNode {
    char *term; // the word itself, malloc'd copy so the index owns it
    int docFreq; // no. of documents the word is in (lt of the postings list)
    Posting *postings; // head of the postings list
    Posting *tail; // last posting, kept so adding is O(1) and not O(n)
    struct TermNode *next; // next word in index
} TermNode;

typedef struct {
    TermNode *head; // first word in the index
    int term_count; // no. of unique words
    int posting_count; // total no. of postings across all words
} Index;

void index_init(Index *idx); // sets an index to empty, call before using a new index

int index_add_term(Index *idx, const char *term, int docID);
// adds one occurence of term in doc docid, returns 1 on success and 0 iff malloc fails

TermNode *index_lookup(const Index *idx, const char *term);
// finds the termnode for term, or null if the word is not in the index

void index_free(Index *idx);
// frees every termnode, posting and termstring, then resets index to empty

void index_print_stats(const Index *idx);
// prints the number of unique terms and postings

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

#define Index_File_Vers 1 // version number in the header, load rejects any other vers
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