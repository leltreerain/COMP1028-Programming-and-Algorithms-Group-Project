
#include <stdio.h>
#include "document.h"

int main(void)
{
    Document *docs = NULL;
    int count = 0;
    long long total_words = 0;

    printf("===== Document Loading =====\n");

    // Load the document collection
    if (load_collection("collection.txt",
                        &docs, &count) != 0) {
        return 1;
    }

    // Display document statistics
    for (int i = 0; i < count; i++) {

        printf("\n--------------------\n");

        printf("Document ID: %d\n", docs[i].id);

        printf("File name: %s\n", docs[i].filename);

        printf("Total words: %d\n",
               docs[i].word_count);

        printf("Unique words: %d\n",
               count_unique_words(&docs[i]));

        total_words += docs[i].word_count;
    }

    printf("\n===== Collection Statistics =====\n");
    printf("Documents loaded: %d\n", count);
    printf("Total words: %lld\n", total_words);

    // Release all allocated memory
    free_collection(docs, count);

    return 0;
}
