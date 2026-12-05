#ifndef CO4_SEARCH_SORT_H
#define CO4_SEARCH_SORT_H

#include "common.h"

#define MAX_TRACE_ARR 64

typedef struct {
    long long comparisons;
    long long swaps;
    double time_us;
    double clock_ms;
} SortStats;

/* Module Runners producing JSON trace */
void co4_run_search(const char *payload, JsonBuf *out);
void co4_run_sort(const char *payload, JsonBuf *out);
void co4_run_benchmark(const char *payload, JsonBuf *out);

#endif /* CO4_SEARCH_SORT_H */
