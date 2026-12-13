
#ifndef DOCUMENT_H
#define DOCUMENT_H

#define MAX_FILENAME 256

typedef struct {
    int id;
    char filename[MAX_FILENAME];
    int word_count;
    char **words;
    int capacity;
} Document;

// Read and tokenize a document
int read_document(Document *doc);

// Count unique words in a document
int count_unique_words(const Document *doc);

// Release document memory
void free_document(Document *doc);

// Load documents from a collection file
int load_collection(const char *list_file,
                    Document **docs, int *count);

// Release all documents
void free_collection(Document *docs, int count);

#endif
