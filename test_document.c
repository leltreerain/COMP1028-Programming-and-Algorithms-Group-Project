
#include <stdio.h>
#include "document.h"

int main(void)
{
    Document docs[] = {
        {1, "documents/doc01.txt", 0, NULL, 0},
        {2, "documents/doc02.txt", 0, NULL, 0},
        {3, "documents/doc03.txt", 0, NULL, 0},
        {4, "documents/empty.txt", 0, NULL, 0},
        {5, "documents/missing.txt", 0, NULL, 0}
    };

    int total_words = 0;
    int loaded = 0;
    int count = sizeof(docs) / sizeof(docs[0]);

    printf("===== Document Loading =====\n");

    for (int i = 0; i < count; i++) {

        printf("\n--------------------\n");

        if (read_document(&docs[i]) == 0) {

            loaded++;
            total_words += docs[i].word_count;

            printf("Document ID: %d\n", docs[i].id);
            printf("File name: %s\n", docs[i].filename);
            printf("Tokens:\n");

            for (int j = 0; j < docs[i].word_count; j++) {
                printf("%s\n", docs[i].words[j]);
            }

            if (docs[i].word_count == 0) {
                printf("No searchable words found.\n");
            }

            printf("Total words: %d\n",
                   docs[i].word_count);
        }
    }

    printf("\n===== Collection Statistics =====\n");
    printf("Documents loaded: %d\n", loaded);
    printf("Total words: %d\n", total_words);

    // Release all document memory
    for (int i = 0; i < count; i++) {
        free_document(&docs[i]);
    }

    return 0;
}
