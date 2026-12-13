#ifndef SEARCH_H
#define SEARCH_H
#include "index.h"
typedef struct { int docID; const char *name; int score; } Result;
void search(const Index *idx, const char *query, Result results[], int n, int top);
#endif
