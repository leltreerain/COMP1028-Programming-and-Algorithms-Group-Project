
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

// Release document memory
void free_document(Document *doc);

#endif
