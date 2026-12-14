
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>
#include "document.h"

// Add a word to the document
static int add_word(Document *doc, const char *word)
{
    // Increase capacity when the array is full
    if (doc->word_count == doc->capacity) {

        if (doc->capacity > INT_MAX / 2) {
            return 1;
        }

        int new_capacity;

        if (doc->capacity == 0) {
            new_capacity = 16;
        }
        else {
            new_capacity = doc->capacity * 2;
        }

        char **temp = realloc(
            doc->words,
            (size_t)new_capacity * sizeof(char *)
        );

        if (temp == NULL) {
            return 1;
        }

        doc->words = temp;
        doc->capacity = new_capacity;
    }

    // Allocate memory for the word
    char *copy = malloc(strlen(word) + 1);

    if (copy == NULL) {
        return 1;
    }

    // Copy the word into the array
    strcpy(copy, word);
    doc->words[doc->word_count] = copy;
    doc->word_count++;

    return 0;
}

// Read and tokenize a document
int read_document(Document *doc)
{
    FILE *fp;
    int ch;
    size_t length = 0;
    size_t buffer_size = 64;
    char *word;

    // Clear previously loaded words
    free_document(doc);

    // Open the file
    fp = fopen(doc->filename, "r");

    if (fp == NULL) {
        printf("Error: Unable to open %s\n",
               doc->filename);
        return 1;
    }

    word = malloc(buffer_size);

    if (word == NULL) {
        fclose(fp);
        return 1;
    }

    // Read the file character by character
    while ((ch = fgetc(fp)) != EOF) {

        if (isalpha(ch)) {

            // Increase word buffer if necessary
            if (length == buffer_size - 1) {

                if (buffer_size > (size_t)-1 / 2) {
                    goto error;
                }

                char *temp = realloc(
                    word, buffer_size * 2
                );

                if (temp == NULL) {
                    goto error;
                }

                word = temp;
                buffer_size *= 2;
            }

            word[length] = (char)tolower(ch);
            length++;
        }
        else if (length > 0) {

            // Finish and store the current word
            word[length] = '\0';

            if (add_word(doc, word) != 0) {
                goto error;
            }

            length = 0;
        }
    }

    // Check for file reading errors
    if (ferror(fp)) {
        goto error;
    }

    // Store the final word
    if (length > 0) {
        word[length] = '\0';

        if (add_word(doc, word) != 0) {
            goto error;
        }
    }

    free(word);
    fclose(fp);

    return 0;

error:
    printf("Error: Unable to process %s\n",
           doc->filename);

    free(word);
    fclose(fp);
    free_document(doc);

    return 1;
}

// Release dynamically allocated memory
void free_document(Document *doc)
{
    // Check for a NULL document pointer
    if (doc == NULL) {
        return;
    }

    // Release words only if the array exists
    if (doc->words != NULL) {
        for (int i = 0; i < doc->word_count; i++) {
            free(doc->words[i]);
        }

        free(doc->words);
    }

    // Reset document fields
    doc->words = NULL;
    doc->word_count = 0;
    doc->capacity = 0;
}

// Count unique words in a document
int count_unique_words(const Document *doc)
{
    int unique_count = 0;

    for (int i = 0; i < doc->word_count; i++) {

        int found = 0;

        for (int j = 0; j < i; j++) {

            if (strcmp(doc->words[i],
                       doc->words[j]) == 0) {
                found = 1;
                break;
            }
        }

        if (found == 0) {
            unique_count++;
        }
    }

    return unique_count;
}

// Release all documents in the collection
void free_collection(Document *docs, int count)
{
    for (int i = 0; i < count; i++) {
        free_document(&docs[i]);
    }

    free(docs);
}

// Load documents from a collection file
int load_collection(const char *list_file,
                    Document **docs, int *count)
{
    FILE *fp;
    char filename[MAX_FILENAME + 2];
    int capacity = 0;
    int next_id = 1;

    *docs = NULL;
    *count = 0;

    fp = fopen(list_file, "r");

    if (fp == NULL) {
        printf("Error: Unable to open %s\n", list_file);
        return 1;
    }

    while (fgets(filename, sizeof(filename), fp) != NULL) {

        // Check for an excessively long file path
        if (strchr(filename, '\n') == NULL && !feof(fp)) {
            goto collection_error;
        }

        // Remove newline characters
        filename[strcspn(filename, "\r\n")] = '\0';

        // Ignore empty lines
        if (filename[0] == '\0') {
            continue;
        }

        if (strlen(filename) >= MAX_FILENAME ||
            next_id == INT_MAX) {
            goto collection_error;
        }

        // Expand the document array
        if (*count == capacity) {

            if (capacity > INT_MAX / 2) {
                goto collection_error;
            }

            int new_capacity;

            if (capacity == 0) {
                new_capacity = 16;
            }
            else {
                new_capacity = capacity * 2;
            }

            if ((size_t)new_capacity >
                (size_t)-1 / sizeof(Document)) {
                goto collection_error;
            }

            Document *temp = realloc(
                *docs,
                (size_t)new_capacity * sizeof(Document)
            );

            if (temp == NULL) {
                goto collection_error;
            }

            *docs = temp;
            capacity = new_capacity;
        }

        // Initialize a new document
        Document doc = {0};

        doc.id = next_id++;
        strcpy(doc.filename, filename);


        // Load and store successful documents
        if (read_document(&doc) == 0) {

            // Report documents without searchable words
            if (doc.word_count == 0) {
                printf("Warning: No searchable words in %s\n",
                       doc.filename);
            }

            (*docs)[*count] = doc;
            (*count)++;
        }

    }

    if (ferror(fp)) {
        goto collection_error;
    }

    fclose(fp);

    return 0;

collection_error:

    printf("Error: Unable to process collection.\n");

    fclose(fp);
    free_collection(*docs, *count);

    *docs = NULL;
    *count = 0;

    return 1;
}
