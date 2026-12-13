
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
    for (int i = 0; i < doc->word_count; i++) {
        free(doc->words[i]);
    }

    free(doc->words);

    doc->words = NULL;
    doc->word_count = 0;
    doc->capacity = 0;
}
