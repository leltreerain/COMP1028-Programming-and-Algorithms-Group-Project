#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "document.h"
#include "index.h"
#include "search.h"

#define INPUT_SIZE 2048 
#define REPORT_FILE "report.txt"

typedef struct {
    Document *docs;
    int doc_count;
    Index index;
    int index_built;
    int words_in;
    double build_seconds;
    char last_query[INPUT_SIZE];
    Result *last_results;
    int last_matchcount;
    int last_topk;
} SearchEngine;

static int read_line(const char *prompt, char *buffer, int size) {
    printf("%s", prompt);

    if (fgets(buffer, size, stdin) == NULL) {
        return -1;
    }
    if (strchr(buffer, '\n') == NULL) {
        int ch;                          
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }
    buffer[strcspn(buffer, "\r\n")] = '\0';
    return 0;   

}


static int read_int(const char *prompt, int min, int max, int def_val, int *value) {
    char buffer[INPUT_SIZE];
    char *end;

    while (read_line(prompt, buffer, sizeof(buffer)) == 0) {
        if (buffer[0] == '\0') {
            *value = def_val;
            return 0;
        } 
        long number =  strtol(buffer, &end, 10);
        if (end != buffer && *end == '\0' && number >= min && number <= max) {
            *value = (int)number;
            return 0;
        }
        printf("pls enter a number from %d to %d\n", min, max);
    }
    return -1;
}

static void free_docs(SearchEngine *engine) {
    for (int i = 0; i < engine->doc_count; i++) {
        if (engine->docs[i].words != NULL) {
            free_document(&engine->docs[i]);
        }
    }
    free(engine->docs);
    engine->docs = NULL;
    engine->doc_count = 0;
}

static void clear_index(SearchEngine *engine) {
    index_free(&engine->index);
    engine->index_built = 0;
    free(engine->last_results);
    engine->last_results = NULL;
    engine->last_query[0] = '\0';
}

static void write_stats(FILE *out, const SearchEngine *engine) {
    long total_words = 0;
    for (int i = 0; i < engine->doc_count; i++) {
        total_words += engine->docs[i].word_count;
    }

    fprintf(out, "     Collection Stats         \n");
    fprintf(out, "documents: %d\n", engine->doc_count);
    fprintf(out, "total words: %ld\n", total_words);

    if (engine->index_built) {
        fprintf(out, "\n     Index Stats         \n");
        fprintf(out, "unique terms: %d\n", engine->index.term_count);
        fprintf(out, "posting entries: %d\n", engine->index.posting_count);
        fprintf(out, "index time: %.3f s\n", engine->build_seconds);
    }

    fprintf(out, "\n    Per-Doc Stats      \n");
    fprintf(out, "%-6s %-8s %-8s %s\n", "id", "words", "unique", "file");

    for (int i = 0; i < engine->doc_count; i++) {
        const Document *doc = &engine->docs[i];
        if (engine->words_in) {
            fprintf(out, "%-6d %-8d %-8d %s\n", doc->id, doc->word_count,
                    count_unique_words(doc), doc->filename);
        } else {
            fprintf(out, "%-6d %-8d %-8s %s\n", doc->id, doc->word_count,
                    "-", doc->filename);
        }
    }
}

static void write_res(FILE *out, const SearchEngine *engine) {
    fprintf(out, "     Search Results     \n");
    fprintf(out, "query: \"%s\"\n", engine->last_query);
    if (engine->last_matchcount == 0) {
        fprintf(out, "no matching documents.\n");
        return;
    }
    fprintf(out, "%-5s %-6s %-6s %s\n", "rank", "docID", "score", "file");
    for (int i = 0; i < engine->last_matchcount && i < engine->last_topk; i++) {
        const Result *r = &engine->last_results[i];
        fprintf(out, "%-5d %-6d %-6d %s\n", i + 1, r->docID, r->score, r->name);
    }
}

static int load_docs(SearchEngine *engine) {
    char list_file[INPUT_SIZE];

    if (read_line("List file (e.g. bbcsport_collection.txt): ", list_file, INPUT_SIZE) != 0) {
        return -1;
    }
    

    clear_index(engine);
    free_docs(engine);

    if (load_collection(list_file, &engine->docs, &engine->doc_count) != 0
        || engine->doc_count == 0) {
        printf("no docs loaded.\n");
        free_docs(engine);
        engine->words_in = 0;
        return 0;
    }    
    engine->words_in = 1;
    printf("loaded %d docs. choose 2 to build the index.\n", engine->doc_count);
    return 0;
}

static void build_index(SearchEngine *engine) {
    if (engine->doc_count == 0 || !engine->words_in) {
        printf("load a list file first\n");
        return;
    } 
    clear_index(engine);

    clock_t start = clock();
    for (int i = 0; i < engine->doc_count; i++) {
        for (int w = 0; w < engine->docs[i].word_count; w++) {
            if (!index_add_term(&engine->index, engine->docs[i].words[w], engine->docs[i].id)) {
                printf("Error: out of memory.\n");
                clear_index(engine);
                return;
            }
        }
    }
    engine->build_seconds = (double)(clock() - start) / CLOCKS_PER_SEC;
    engine->index_built = 1;
    printf("Index built in %.3f s.\n", engine->build_seconds);
    index_print_stats(&engine->index);
}


static int run_search(SearchEngine *engine) {
    char query[INPUT_SIZE];
    int top_k;

    if (!engine->index_built) {
        printf("build or load an index first\n");
        return 0;
    }
    if (read_line("Query: ", query, INPUT_SIZE) != 0
        || read_int("How many results? [Enter = 10]: ", 1, 100, 10, &top_k) != 0) {
        return -1;
    }

    free(engine->last_results);
    engine->last_results = malloc((size_t)engine->doc_count * sizeof(Result));

    if (engine->last_results == NULL) {
        printf("err: out of memory \n"); 
        return 0;
    }

    for (int i = 0; i < engine->doc_count; i++) {
        engine->last_results[i].docID = engine->docs[i].id;
        engine->last_results[i].name = engine->docs[i].filename;
        engine->last_results[i].score = 0;
    }

    clock_t start = clock();
    search(&engine->index, query, engine->last_results, engine->doc_count, top_k);
    double ms = (double)(clock() - start) * 1000.0 / CLOCKS_PER_SEC;

    int count = 0;
    while(count < engine->doc_count && engine->last_results[count].score > 0) {
        count++;
    }

    printf("%d matching documents, search took %.3f ms.\n", count, ms);

    strcpy(engine->last_query, query); 
    engine->last_matchcount = count;
    engine->last_topk = top_k;
    return 0;
}

static void save_report(const SearchEngine *engine) {
    FILE *out = fopen(REPORT_FILE, "w");
    if (out == NULL) {
        printf("err: cannot open %s\n", REPORT_FILE);
        return;
    }
    write_stats(out, engine);
    fprintf(out, "\n");
    if (engine->last_query[0] != '\0') {
        write_res(out, engine);
    }
    fclose(out);
    printf("report saved to %s\n", REPORT_FILE);
}

static int save_or_load(SearchEngine *engine, int save) {
    char filename[INPUT_SIZE];

    if (save && !engine->index_built) {
        printf("build an index first\n");
        return 0;
    }

    if (read_line("Index file name (e.g. index.dat): ", filename, INPUT_SIZE) != 0) {
        return -1;
    }

    if (save) {
        if (index_save(filename, engine->docs, engine->doc_count, &engine->index) == 0) {
            printf("index saved to %s\n", filename);
        }
        return 0;
    }

    clear_index(engine);
    free_docs(engine);
    clock_t start = clock();
    if (index_load(filename, &engine->docs, &engine->doc_count, &engine->index) == 0) {
        engine->build_seconds = (double)(clock() - start) / CLOCKS_PER_SEC;
        engine->index_built = 1;
        engine->words_in = 0;
        printf("Index loaded: %d documents.\n", engine->doc_count);
        index_print_stats(&engine->index);
    }
    return 0;
    
}

static int view_doc(const SearchEngine *engine) {
    int doc_id;
    const Document *doc = NULL;

    if (read_int("Document ID: ", 1, 1000000, 0, &doc_id) != 0) {
        return -1;
    }

    for (int i = 0; i < engine->doc_count; i++) {
        if (engine->docs[i].id == doc_id) {
            doc = &engine->docs[i];
        }
    }

    if (doc == NULL) {
        printf("no doc with this id \n");
        return 0;
    }

    FILE *fp = fopen(doc->filename, "r");
    if (fp == NULL) {
        printf("err: cannot open %s\n", doc->filename);
        return 0;
    }
    printf("    %s (%d words)    ", doc->filename, doc->word_count);
    int ch;
    while ((ch = fgetc(fp)) != EOF) {
        putchar(ch);
    }
    fclose(fp);
    return 0;
}

int main(void) {
    SearchEngine engine = {0};
    int choice;
    int status = 0;

    index_init(&engine.index);

    while (status == 0) {
        printf("\n===== Document Search System =====\n"
                "1. Load collection\n2. Build index\n3. Search\n"
                "4. Show statistics\n5. Save report\n6. Save index\n"
                "7. Load index\n8. View document\n0. Exit\n");
        if (read_int("Choice: ", 0, 8, -1, &choice) != 0 || choice == 0) {
            break;
        }

        if (choice == 1) {
            status = load_docs(&engine);
        }
        else if (choice == 2) {
            build_index(&engine);
        }
        else if(choice == 3) {
            status = run_search(&engine);
        }
        else if (choice == 6 || choice == 7) {
            status = save_or_load(&engine, choice == 6);
        }
        else if (choice == -1) {
            printf("please choose from the menu \n");
        }
        else if (engine.doc_count == 0) {
            printf("load a collection first \n");
        }
        else if (choice == 4) {
            write_stats(stdout, &engine);
        }
        else if (choice == 5) {
            save_report(&engine);
        } else {
            status = view_doc(&engine);
        }
    }

    clear_index(&engine);
    free_docs(&engine);
    printf("bye bye :(\n");
    return 0;
}