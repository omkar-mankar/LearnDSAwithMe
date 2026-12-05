#include "co4_search_sort.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* =========================================================================
 * Section A: JSON Trace Logging Helpers (Separated from Core DSA Logic)
 * ========================================================================= */

static const char *getSearchTag(const char *action) {
    if (strcmp(action, "COMPARE") == 0 || strcmp(action, "SCAN") == 0 ||
        strcmp(action, "GO_LEFT") == 0 || strcmp(action, "GO_RIGHT") == 0 ||
        strcmp(action, "SHIFT_1") == 0 || strcmp(action, "SHIFT_2") == 0) {
        return "COMPARE";
    }
    return action;
}

static void logSearchStep(JsonBuf *steps, int *stepCount, int lineNumber, const char *algo,
                          const char *action, const char *explanation, const int *arr, int size,
                          int current, int low, int mid, int high, int offset,
                          int fibM, int fibM1, int fibM2, int comparisons,
                          int foundIndex, int sentinelVal) {
    if (*stepCount > 0) {
        jb_append_char(steps, ',');
    }
    (*stepCount)++;

    jb_appendf(steps, "{\"step\":%d,\"line\":%d,\"line_number\":%d,\"algo\":",
               *stepCount, lineNumber, lineNumber);
    jb_append_json_str(steps, algo);
    jb_append(steps, ",\"action\":");
    jb_append_json_str(steps, action);
    jb_append(steps, ",\"operation_tag\":");
    jb_append_json_str(steps, getSearchTag(action));
    jb_append(steps, ",\"message\":");
    jb_append_json_str(steps, explanation);
    jb_append(steps, ",\"explanation\":");
    jb_append_json_str(steps, explanation);
    jb_append(steps, ",\"array\":");
    jb_append_int_array(steps, arr, size);
    jb_appendf(steps,
               ",\"variables\":{\"current\":%d,\"low\":%d,\"mid\":%d,\"high\":%d,\"comparisons\":%d,\"foundIndex\":%d,\"fibM\":%d,\"offset\":%d}",
               current, low, mid, high, comparisons, foundIndex, fibM, offset);
    jb_appendf(steps,
               ",\"current\":%d,\"low\":%d,\"mid\":%d,\"high\":%d,\"offset\":%d,"
               "\"fibM\":%d,\"fibM1\":%d,\"fibM2\":%d,\"comparisons\":%d,\"foundIndex\":%d,\"sentinelVal\":%d}",
               current, low, mid, high, offset, fibM, fibM1, fibM2, comparisons, foundIndex, sentinelVal);
}

static const char *getSortTag(const char *action) {
    if (strcmp(action, "SCAN_MIN") == 0 || strcmp(action, "PICK_KEY") == 0) {
        return "COMPARE";
    }
    if (strcmp(action, "SHIFT") == 0 || strcmp(action, "MERGE_WRITE") == 0) {
        return "SWAP";
    }
    return action;
}

static void logSortStep(JsonBuf *steps, int *stepCount, int lineNumber, const char *algo,
                        const char *action, const char *explanation, const int *arr, int size,
                        int compareA, int compareB, int swapA, int swapB, int pivot,
                        int rangeLow, int rangeHigh, const int *sortedMask,
                        long long comparisons, long long swaps) {
    if (*stepCount > 0) {
        jb_append_char(steps, ',');
    }
    (*stepCount)++;

    jb_appendf(steps, "{\"step\":%d,\"line\":%d,\"line_number\":%d,\"algo\":",
               *stepCount, lineNumber, lineNumber);
    jb_append_json_str(steps, algo);
    jb_append(steps, ",\"action\":");
    jb_append_json_str(steps, action);
    jb_append(steps, ",\"operation_tag\":");
    jb_append_json_str(steps, getSortTag(action));
    jb_append(steps, ",\"message\":");
    jb_append_json_str(steps, explanation);
    jb_append(steps, ",\"explanation\":");
    jb_append_json_str(steps, explanation);
    jb_append(steps, ",\"array\":");
    jb_append_int_array(steps, arr, size);
    jb_appendf(steps, ",\"variables\":{\"comparisons\":%lld,\"swaps\":%lld,\"rangeLow\":%d,\"rangeHigh\":%d,\"pivot\":%d,\"compareA\":%d,\"compareB\":%d,\"swapA\":%d,\"swapB\":%d}",
               comparisons, swaps, rangeLow, rangeHigh, pivot, compareA, compareB, swapA, swapB);
    jb_appendf(steps, ",\"compareA\":%d,\"compareB\":%d,\"swapA\":%d,\"swapB\":%d,\"pivot\":%d,"
               "\"rangeLow\":%d,\"rangeHigh\":%d,\"comparisons\":%lld,\"swaps\":%lld,\"sorted\":",
               compareA, compareB, swapA, swapB, pivot, rangeLow, rangeHigh, comparisons, swaps);
    if (sortedMask != NULL) {
        jb_append_int_array(steps, sortedMask, size);
    } else {
        jb_append(steps, "[]");
    }
    jb_append_char(steps, '}');
}

/* =========================================================================
 * Section B: Searching Algorithms (Linear, Sentinel, Binary, Fibonacci)
 * ========================================================================= */

static int compareIntegers(const void *a, const void *b) {
    int first = *(const int *)a;
    int second = *(const int *)b;
    if (first < second) return -1;
    if (first > second) return 1;
    return 0;
}

/*
 * Sequential (Linear) Search
 * Core Idea: Checks each element one by one from index 0 until target is found or array ends.
 * Time Complexity: Best O(1) | Average O(N) | Worst O(N).
 * Real-World Analogy: Scanning every book on an unsorted shelf from left to right.
 */
static int linearSearchTrace(const int *arr, int size, int target, JsonBuf *steps,
                             int *stepCount, int *comparisons) {
    char msg[192];
    logSearchStep(steps, stepCount, __LINE__, "linear", "INIT",
                  "Start Linear Search from index 0.",
                  arr, size, 0, -1, -1, -1, -1, -1, -1, -1, *comparisons, -1, -1);

    for (int i = 0; i < size; ++i) {
        *comparisons = *comparisons + 1;
        if (arr[i] == target) {
            snprintf(msg, sizeof(msg), "arr[%d] (%d) == target (%d) -> FOUND!", i, arr[i], target);
            logSearchStep(steps, stepCount, __LINE__, "linear", "FOUND", msg,
                          arr, size, i, -1, -1, -1, -1, -1, -1, -1, *comparisons, i, -1);
            return i;
        }
        snprintf(msg, sizeof(msg), "Comparing arr[%d] (%d) with target (%d): not equal, move right.",
                 i, arr[i], target);
        logSearchStep(steps, stepCount, __LINE__, "linear", "COMPARE", msg,
                      arr, size, i, -1, -1, -1, -1, -1, -1, -1, *comparisons, -1, -1);
    }

    logSearchStep(steps, stepCount, __LINE__, "linear", "NOT_FOUND",
                  "Reached end of array -> target not found.",
                  arr, size, -1, -1, -1, -1, -1, -1, -1, -1, *comparisons, -1, -1);
    return -1;
}

/*
 * Sentinel Linear Search
 * Core Idea: Places target temporarily at the last slot so the loop needs no index bounds check.
 * Time Complexity: Best O(1) | Average O(N) | Worst O(N) (fewer loop comparisons).
 * Real-World Analogy: Putting a copy of the missing key at the end of the hallway so you know to stop.
 */
static int sentinelLinearSearchTrace(int *arr, int size, int target, JsonBuf *steps,
                                     int *stepCount, int *comparisons) {
    char msg[192];
    int lastElement = arr[size - 1];
    // Temporarily place target at the last index as a stop sentinel
    arr[size - 1] = target;

    snprintf(msg, sizeof(msg), "Saved last value (%d) and placed sentinel %d at arr[%d].",
             lastElement, target, size - 1);
    logSearchStep(steps, stepCount, __LINE__, "sentinel", "PLACE_SENTINEL", msg,
                  arr, size, 0, -1, -1, -1, -1, -1, -1, -1, *comparisons, -1, target);

    int i = 0;
    while (arr[i] != target) {
        *comparisons = *comparisons + 1;
        snprintf(msg, sizeof(msg), "arr[%d] (%d) != %d -> advance without checking i < size.",
                 i, arr[i], target);
        logSearchStep(steps, stepCount, __LINE__, "sentinel", "SCAN", msg,
                      arr, size, i, -1, -1, -1, -1, -1, -1, -1, *comparisons, -1, target);
        i = i + 1;
    }
    *comparisons = *comparisons + 1;

    // Restore original last element before deciding if we really found target
    arr[size - 1] = lastElement;

    if (i < size - 1 || arr[size - 1] == target) {
        snprintf(msg, sizeof(msg), "Restored arr[%d]=%d -> FOUND %d at index %d!",
                 size - 1, lastElement, target, i);
        logSearchStep(steps, stepCount, __LINE__, "sentinel", "FOUND", msg,
                      arr, size, i, -1, -1, -1, -1, -1, -1, -1, *comparisons, i, -1);
        return i;
    }

    snprintf(msg, sizeof(msg), "Restored arr[%d]=%d -> stopped at sentinel, target not found.",
             size - 1, lastElement);
    logSearchStep(steps, stepCount, __LINE__, "sentinel", "NOT_FOUND", msg,
                  arr, size, i, -1, -1, -1, -1, -1, -1, -1, *comparisons, -1, -1);
    return -1;
}

/*
 * Binary Search (on Sorted Array)
 * Core Idea: Checks the middle element (mid) and discards half of the search range each step.
 * Time Complexity: Best O(1) | Average O(log N) | Worst O(log N).
 * Real-World Analogy: Opening a dictionary in the middle and jumping left or right alphabetically.
 */
static int binarySearchTrace(const int *arr, int size, int target, JsonBuf *steps,
                             int *stepCount, int *comparisons) {
    int low = 0;
    int high = size - 1;
    char msg[192];

    logSearchStep(steps, stepCount, __LINE__, "binary", "INIT",
                  "Binary Search initialized: low = 0, high = size - 1.",
                  arr, size, -1, low, -1, high, -1, -1, -1, -1, *comparisons, -1, -1);

    while (low <= high) {
        int mid = low + (high - low) / 2;
        *comparisons = *comparisons + 1;

        if (arr[mid] == target) {
            snprintf(msg, sizeof(msg), "arr[mid=%d] (%d) == target (%d) -> FOUND!", mid, arr[mid], target);
            logSearchStep(steps, stepCount, __LINE__, "binary", "FOUND", msg,
                          arr, size, mid, low, mid, high, -1, -1, -1, -1, *comparisons, mid, -1);
            return mid;
        }

        if (arr[mid] < target) {
            snprintf(msg, sizeof(msg), "arr[mid=%d] (%d) < %d -> search right half (low = %d).",
                     mid, arr[mid], target, mid + 1);
            logSearchStep(steps, stepCount, __LINE__, "binary", "GO_RIGHT", msg,
                          arr, size, mid, low, mid, high, -1, -1, -1, -1, *comparisons, -1, -1);
            low = mid + 1;
        } else {
            snprintf(msg, sizeof(msg), "arr[mid=%d] (%d) > %d -> search left half (high = %d).",
                     mid, arr[mid], target, mid - 1);
            logSearchStep(steps, stepCount, __LINE__, "binary", "GO_LEFT", msg,
                          arr, size, mid, low, mid, high, -1, -1, -1, -1, *comparisons, -1, -1);
            high = mid - 1;
        }
    }

    logSearchStep(steps, stepCount, __LINE__, "binary", "NOT_FOUND",
                  "Search range is empty (low > high) -> target not found.",
                  arr, size, -1, low, -1, high, -1, -1, -1, -1, *comparisons, -1, -1);
    return -1;
}

/*
 * Fibonacci Search (on Sorted Array)
 * Core Idea: Divides the sorted array using Fibonacci numbers instead of division by 2.
 * Time Complexity: Best O(1) | Average O(log N) | Worst O(log N).
 * Real-World Analogy: Splitting a ruler at Fibonacci marks using only addition and subtraction.
 */
static int fibonacciSearchTrace(const int *arr, int size, int target, JsonBuf *steps,
                                int *stepCount, int *comparisons) {
    int fibM2 = 0;
    int fibM1 = 1;
    int fibM = fibM2 + fibM1;
    while (fibM < size) {
        fibM2 = fibM1;
        fibM1 = fibM;
        fibM = fibM2 + fibM1;
    }

    int offset = -1;
    char msg[192];
    snprintf(msg, sizeof(msg), "Smallest Fibonacci >= %d is fibM=%d (fibM1=%d, fibM2=%d).",
             size, fibM, fibM1, fibM2);
    logSearchStep(steps, stepCount, __LINE__, "fibonacci", "INIT", msg,
                  arr, size, -1, -1, -1, -1, offset, fibM, fibM1, fibM2, *comparisons, -1, -1);

    while (fibM > 1) {
        int probeIndex = offset + fibM2;
        if (probeIndex > size - 1) {
            probeIndex = size - 1;
        }

        *comparisons = *comparisons + 1;
        if (arr[probeIndex] < target) {
            snprintf(msg, sizeof(msg), "arr[%d] (%d) < %d -> move offset to %d and drop 1 Fibonacci step.",
                     probeIndex, arr[probeIndex], target, probeIndex);
            logSearchStep(steps, stepCount, __LINE__, "fibonacci", "SHIFT_1", msg,
                          arr, size, probeIndex, -1, probeIndex, -1, offset, fibM, fibM1, fibM2, *comparisons, -1, -1);
            fibM = fibM1;
            fibM1 = fibM2;
            fibM2 = fibM - fibM1;
            offset = probeIndex;
        } else if (arr[probeIndex] > target) {
            snprintf(msg, sizeof(msg), "arr[%d] (%d) > %d -> drop 2 Fibonacci steps to search left.",
                     probeIndex, arr[probeIndex], target);
            logSearchStep(steps, stepCount, __LINE__, "fibonacci", "SHIFT_2", msg,
                          arr, size, probeIndex, -1, probeIndex, -1, offset, fibM, fibM1, fibM2, *comparisons, -1, -1);
            fibM = fibM2;
            fibM1 = fibM1 - fibM2;
            fibM2 = fibM - fibM1;
        } else {
            snprintf(msg, sizeof(msg), "arr[%d] (%d) == target (%d) -> FOUND!", probeIndex, arr[probeIndex], target);
            logSearchStep(steps, stepCount, __LINE__, "fibonacci", "FOUND", msg,
                          arr, size, probeIndex, -1, probeIndex, -1, offset, fibM, fibM1, fibM2, *comparisons, probeIndex, -1);
            return probeIndex;
        }
    }

    if (fibM1 == 1 && offset + 1 < size) {
        *comparisons = *comparisons + 1;
        if (arr[offset + 1] == target) {
            int foundIdx = offset + 1;
            snprintf(msg, sizeof(msg), "Final element arr[%d] == %d -> FOUND!", foundIdx, target);
            logSearchStep(steps, stepCount, __LINE__, "fibonacci", "FOUND", msg,
                          arr, size, foundIdx, -1, foundIdx, -1, offset, fibM, fibM1, fibM2, *comparisons, foundIdx, -1);
            return foundIdx;
        }
    }

    logSearchStep(steps, stepCount, __LINE__, "fibonacci", "NOT_FOUND",
                  "Fibonacci Search finished -> target not found.",
                  arr, size, -1, -1, -1, -1, offset, fibM, fibM1, fibM2, *comparisons, -1, -1);
    return -1;
}

void co4_run_search(const char *payload, JsonBuf *out) {
    DsaTimer timer;
    dsa_timer_start(&timer);

    char algo[32] = "binary";
    char caseMode[32] = "custom";
    char arrStr[512] = "10, 15, 25, 30, 40";
    extract_kv_str(payload, "algo", algo, sizeof(algo));
    extract_kv_str(payload, "case", caseMode, sizeof(caseMode));
    extract_kv_str(payload, "array", arrStr, sizeof(arrStr));
    int target = extract_kv_int(payload, "target", 30);

    int arr[MAX_TRACE_ARR + 1];
    int size = parse_int_list(arrStr, arr, MAX_TRACE_ARR);
    if (size < 1) {
        int defaultArr[] = {10, 15, 25, 30, 40};
        size = 5;
        memcpy(arr, defaultArr, sizeof(defaultArr));
    }

    int autoSorted = 0;
    if (strcmp(algo, "binary") == 0 || strcmp(algo, "fibonacci") == 0) {
        qsort(arr, (size_t)size, sizeof(int), compareIntegers);
        autoSorted = 1;
    }

    if (strcmp(caseMode, "best") == 0) {
        if (strcmp(algo, "linear") == 0 || strcmp(algo, "sentinel") == 0) {
            target = arr[0];
        } else if (strcmp(algo, "binary") == 0) {
            target = arr[(size - 1) / 2];
        } else {
            int fibM2 = 0, fibM1 = 1, fibM = 1;
            while (fibM < size) {
                fibM2 = fibM1;
                fibM1 = fibM;
                fibM = fibM1 + fibM2;
            }
            int firstIdx = (fibM2 - 1 < size - 1) ? (fibM2 - 1) : (size - 1);
            if (firstIdx < 0) firstIdx = 0;
            target = arr[firstIdx];
        }
    } else if (strcmp(caseMode, "average") == 0) {
        target = arr[(size * 2) / 3];
    } else if (strcmp(caseMode, "worst") == 0) {
        target = 9999;
        for (int i = 0; i < size; ++i) {
            if (arr[i] >= target) {
                target = arr[i] + 17;
            }
        }
    }

    JsonBuf steps;
    jb_init(&steps);
    int stepCount = 0;
    int comparisons = 0;
    int foundIndex = -1;

    if (strcmp(algo, "linear") == 0) {
        foundIndex = linearSearchTrace(arr, size, target, &steps, &stepCount, &comparisons);
    } else if (strcmp(algo, "sentinel") == 0) {
        foundIndex = sentinelLinearSearchTrace(arr, size, target, &steps, &stepCount, &comparisons);
    } else if (strcmp(algo, "binary") == 0) {
        foundIndex = binarySearchTrace(arr, size, target, &steps, &stepCount, &comparisons);
    } else {
        strcpy(algo, "fibonacci");
        foundIndex = fibonacciSearchTrace(arr, size, target, &steps, &stepCount, &comparisons);
    }

    double clockMs = 0.0;
    double elapsedUs = dsa_timer_elapsed_us(&timer, &clockMs);

    jb_append(out, "{\"module\":\"co4_search_sort\",\"op\":\"search\",\"algo\":");
    jb_append_json_str(out, algo);
    jb_append(out, ",\"case\":");
    jb_append_json_str(out, caseMode);
    jb_appendf(out, ",\"target\":%d,\"autoSorted\":%s,\"foundIndex\":%d,\"comparisons\":%d,\"time_us\":%.3f,\"clock_ms\":%.4f,\"steps\":[",
               target, autoSorted ? "true" : "false", foundIndex, comparisons, elapsedUs, clockMs);
    jb_append(out, steps.data);
    jb_append(out, "]}");
    jb_free(&steps);
}

/* =========================================================================
 * Section C: Sorting Algorithms (Visual Step-by-Step Trace)
 * ========================================================================= */

static void swapElements(int *first, int *second) {
    int temp = *first;
    *first = *second;
    *second = temp;
}

/*
 * Bubble Sort
 * Core Idea: Repeatedly compares adjacent pairs and swaps them if out of order, bubbling the largest right.
 * Time Complexity: Best O(N) | Average O(N^2) | Worst O(N^2).
 * Real-World Analogy: Air bubbles rising to the top of water one pass at a time.
 */
static void bubbleSortTrace(int *arr, int size, int *sortedMask, JsonBuf *steps,
                            int *stepCount, long long *comparisons, long long *swaps) {
    char msg[160];
    for (int pass = 0; pass < size - 1; ++pass) {
        int swappedInPass = 0;
        for (int j = 0; j < size - pass - 1; ++j) {
            *comparisons = *comparisons + 1;
            if (arr[j] > arr[j + 1]) {
                swapElements(&arr[j], &arr[j + 1]);
                *swaps = *swaps + 1;
                swappedInPass = 1;
                snprintf(msg, sizeof(msg), "arr[%d] (%d) > arr[%d] (%d) -> swapped them.", j, arr[j + 1], j + 1, arr[j]);
                logSortStep(steps, stepCount, __LINE__, "bubble", "SWAP", msg,
                            arr, size, j, j + 1, j, j + 1, -1, 0, size - pass - 1, sortedMask, *comparisons, *swaps);
            } else {
                snprintf(msg, sizeof(msg), "Comparing arr[%d] (%d) <= arr[%d] (%d): already in order.", j, arr[j], j + 1, arr[j + 1]);
                logSortStep(steps, stepCount, __LINE__, "bubble", "COMPARE", msg,
                            arr, size, j, j + 1, -1, -1, -1, 0, size - pass - 1, sortedMask, *comparisons, *swaps);
            }
        }
        sortedMask[size - pass - 1] = 1;
        if (!swappedInPass) {
            for (int k = 0; k < size; ++k) {
                sortedMask[k] = 1;
            }
            return;
        }
    }
    sortedMask[0] = 1;
}

/*
 * Selection Sort
 * Core Idea: Finds the smallest remaining element in each pass and swaps it into position 'pass'.
 * Time Complexity: Best O(N^2) | Average O(N^2) | Worst O(N^2).
 * Real-World Analogy: Picking the shortest player from a group and placing them at the front.
 */
static void selectionSortTrace(int *arr, int size, int *sortedMask, JsonBuf *steps,
                               int *stepCount, long long *comparisons, long long *swaps) {
    char msg[160];
    for (int pass = 0; pass < size - 1; ++pass) {
        int minIndex = pass;
        for (int j = pass + 1; j < size; ++j) {
            *comparisons = *comparisons + 1;
            if (arr[j] < arr[minIndex]) {
                minIndex = j;
            }
            snprintf(msg, sizeof(msg), "Pass %d: checking arr[%d] (%d), smallest so far = %d at [%d].",
                     pass, j, arr[j], arr[minIndex], minIndex);
            logSortStep(steps, stepCount, __LINE__, "selection", "SCAN_MIN", msg,
                        arr, size, minIndex, j, -1, -1, minIndex, pass, size - 1, sortedMask, *comparisons, *swaps);
        }
        if (minIndex != pass) {
            swapElements(&arr[pass], &arr[minIndex]);
            *swaps = *swaps + 1;
            snprintf(msg, sizeof(msg), "Swapped minimum (%d) from index %d into index %d.", arr[pass], minIndex, pass);
            logSortStep(steps, stepCount, __LINE__, "selection", "SWAP", msg,
                        arr, size, -1, -1, pass, minIndex, -1, pass, size - 1, sortedMask, *comparisons, *swaps);
        }
        sortedMask[pass] = 1;
    }
    sortedMask[size - 1] = 1;
}

/*
 * Insertion Sort
 * Core Idea: Picks one 'key' at a time and shifts larger sorted elements right to insert it in place.
 * Time Complexity: Best O(N) | Average O(N^2) | Worst O(N^2).
 * Real-World Analogy: Sorting playing cards in your hand one card at a time.
 */
static void insertionSortTrace(int *arr, int size, int *sortedMask, JsonBuf *steps,
                               int *stepCount, long long *comparisons, long long *swaps) {
    char msg[160];
    sortedMask[0] = 1;

    for (int pass = 1; pass < size; ++pass) {
        int key = arr[pass];
        int j = pass - 1;

        snprintf(msg, sizeof(msg), "Picked key = arr[%d] (%d) to insert into sorted left side.", pass, key);
        logSortStep(steps, stepCount, __LINE__, "insertion", "PICK_KEY", msg,
                    arr, size, pass, j, -1, -1, pass, 0, pass, sortedMask, *comparisons, *swaps);

        while (j >= 0) {
            *comparisons = *comparisons + 1;
            if (arr[j] > key) {
                arr[j + 1] = arr[j];
                *swaps = *swaps + 1;
                snprintf(msg, sizeof(msg), "Comparing arr[%d] (%d) with key (%d): %d > %d, shifting right.",
                         j, arr[j], key, arr[j], key);
                logSortStep(steps, stepCount, __LINE__, "insertion", "SHIFT", msg,
                            arr, size, j, j + 1, j, j + 1, -1, 0, pass, sortedMask, *comparisons, *swaps);
                j = j - 1;
            } else {
                break;
            }
        }
        arr[j + 1] = key;
        for (int k = 0; k <= pass; ++k) {
            sortedMask[k] = 1;
        }
        snprintf(msg, sizeof(msg), "Placed key %d at index %d.", key, j + 1);
        logSortStep(steps, stepCount, __LINE__, "insertion", "INSERT", msg,
                    arr, size, -1, -1, j + 1, -1, -1, 0, pass, sortedMask, *comparisons, *swaps);
    }
}

static void mergeSubarrays(int *arr, int low, int mid, int high, int size, JsonBuf *steps,
                           int *stepCount, long long *comparisons, long long *swaps, int *sortedMask) {
    int leftSize = mid - low + 1;
    int rightSize = high - mid;
    int *leftArr = (int *)malloc((size_t)leftSize * sizeof(int));
    int *rightArr = (int *)malloc((size_t)rightSize * sizeof(int));

    for (int i = 0; i < leftSize; ++i) {
        leftArr[i] = arr[low + i];
    }
    for (int j = 0; j < rightSize; ++j) {
        rightArr[j] = arr[mid + 1 + j];
    }

    int i = 0;
    int j = 0;
    int k = low;
    char msg[160];

    while (i < leftSize && j < rightSize) {
        *comparisons = *comparisons + 1;
        if (leftArr[i] <= rightArr[j]) {
            arr[k] = leftArr[i++];
        } else {
            arr[k] = rightArr[j++];
            *swaps = *swaps + 1;
        }
        if (low == 0 && high == size - 1) {
            sortedMask[k] = 1;
        }
        snprintf(msg, sizeof(msg), "Merged [%d..%d] & [%d..%d]: wrote %d into arr[%d].",
                 low, mid, mid + 1, high, arr[k], k);
        logSortStep(steps, stepCount, __LINE__, "merge", "MERGE_WRITE", msg,
                    arr, size, low + i, mid + 1 + j, k, -1, -1, low, high, sortedMask, *comparisons, *swaps);
        k = k + 1;
    }

    while (i < leftSize) {
        arr[k] = leftArr[i++];
        if (low == 0 && high == size - 1) sortedMask[k] = 1;
        snprintf(msg, sizeof(msg), "Copied leftover left item %d into arr[%d].", arr[k], k);
        logSortStep(steps, stepCount, __LINE__, "merge", "MERGE_COPY", msg,
                    arr, size, k, -1, k, -1, -1, low, high, sortedMask, *comparisons, *swaps);
        k = k + 1;
    }

    while (j < rightSize) {
        arr[k] = rightArr[j++];
        if (low == 0 && high == size - 1) sortedMask[k] = 1;
        snprintf(msg, sizeof(msg), "Copied leftover right item %d into arr[%d].", arr[k], k);
        logSortStep(steps, stepCount, __LINE__, "merge", "MERGE_COPY", msg,
                    arr, size, k, -1, k, -1, -1, low, high, sortedMask, *comparisons, *swaps);
        k = k + 1;
    }

    free(leftArr);
    free(rightArr);
}

/*
 * Merge Sort (Divide & Conquer)
 * Core Idea: Splits the array in half recursively until size 1, then merges sorted halves back together.
 * Time Complexity: Best O(N log N) | Average O(N log N) | Worst O(N log N).
 * Real-World Analogy: Splitting a huge stack of papers among friends to sort and zipping them back together.
 */
static void mergeSortTrace(int *arr, int low, int high, int size, JsonBuf *steps,
                           int *stepCount, long long *comparisons, long long *swaps, int *sortedMask) {
    if (low >= high) {
        return;
    }
    int mid = low + (high - low) / 2;
    char msg[128];
    snprintf(msg, sizeof(msg), "Dividing range [%d..%d] at mid = %d.", low, high, mid);
    logSortStep(steps, stepCount, __LINE__, "merge", "DIVIDE", msg,
                arr, size, -1, -1, -1, -1, mid, low, high, sortedMask, *comparisons, *swaps);

    mergeSortTrace(arr, low, mid, size, steps, stepCount, comparisons, swaps, sortedMask);
    mergeSortTrace(arr, mid + 1, high, size, steps, stepCount, comparisons, swaps, sortedMask);
    mergeSubarrays(arr, low, mid, high, size, steps, stepCount, comparisons, swaps, sortedMask);
}

static int partitionArray(int *arr, int low, int high, int size, JsonBuf *steps,
                          int *stepCount, long long *comparisons, long long *swaps, int *sortedMask) {
    int pivot = arr[high];
    int smallerBoundary = low - 1;
    char msg[160];

    snprintf(msg, sizeof(msg), "Partitioning [%d..%d] with pivot arr[%d] = %d.", low, high, high, pivot);
    logSortStep(steps, stepCount, __LINE__, "quick", "PIVOT", msg,
                arr, size, -1, -1, -1, -1, high, low, high, sortedMask, *comparisons, *swaps);

    for (int j = low; j < high; ++j) {
        *comparisons = *comparisons + 1;
        if (arr[j] < pivot) {
            smallerBoundary = smallerBoundary + 1;
            if (smallerBoundary != j) {
                swapElements(&arr[smallerBoundary], &arr[j]);
                *swaps = *swaps + 1;
                snprintf(msg, sizeof(msg), "arr[%d] (%d) < pivot (%d): swapped indices %d and %d.",
                         j, arr[smallerBoundary], pivot, smallerBoundary, j);
                logSortStep(steps, stepCount, __LINE__, "quick", "SWAP", msg,
                            arr, size, j, high, smallerBoundary, j, high, low, high, sortedMask, *comparisons, *swaps);
            } else {
                snprintf(msg, sizeof(msg), "arr[%d] (%d) < pivot (%d): keep on left side.",
                         j, arr[j], pivot);
                logSortStep(steps, stepCount, __LINE__, "quick", "COMPARE", msg,
                            arr, size, j, high, -1, -1, high, low, high, sortedMask, *comparisons, *swaps);
            }
        } else {
            snprintf(msg, sizeof(msg), "arr[%d] (%d) >= pivot (%d): keep on right side.",
                     j, arr[j], pivot);
            logSortStep(steps, stepCount, __LINE__, "quick", "COMPARE", msg,
                        arr, size, j, high, -1, -1, high, low, high, sortedMask, *comparisons, *swaps);
        }
    }

    int pivotFinalIndex = smallerBoundary + 1;
    if (pivotFinalIndex != high) {
        swapElements(&arr[pivotFinalIndex], &arr[high]);
        *swaps = *swaps + 1;
    }
    sortedMask[pivotFinalIndex] = 1;

    snprintf(msg, sizeof(msg), "Placed pivot %d at its final sorted position [%d].", pivot, pivotFinalIndex);
    logSortStep(steps, stepCount, __LINE__, "quick", "PIVOT_PLACED", msg,
                arr, size, -1, -1, pivotFinalIndex, high, pivotFinalIndex, low, high, sortedMask, *comparisons, *swaps);
    return pivotFinalIndex;
}

/*
 * Quick Sort (Partition & Conquer)
 * Core Idea: Picks a pivot, puts smaller values left and larger values right, then sorts both sides.
 * Time Complexity: Best O(N log N) | Average O(N log N) | Worst O(N^2).
 * Real-World Analogy: Organizing books by picking one height, putting shorter left and taller right.
 */
static void quickSortTrace(int *arr, int low, int high, int size, JsonBuf *steps,
                           int *stepCount, long long *comparisons, long long *swaps, int *sortedMask) {
    if (low < high) {
        int pivotIndex = partitionArray(arr, low, high, size, steps, stepCount, comparisons, swaps, sortedMask);
        quickSortTrace(arr, low, pivotIndex - 1, size, steps, stepCount, comparisons, swaps, sortedMask);
        quickSortTrace(arr, pivotIndex + 1, high, size, steps, stepCount, comparisons, swaps, sortedMask);
    } else if (low == high && low >= 0 && low < size) {
        sortedMask[low] = 1;
    }
}

void co4_run_sort(const char *payload, JsonBuf *out) {
    DsaTimer timer;
    dsa_timer_start(&timer);

    char algo[32] = "quick";
    char arrStr[512] = "25, 10, 40, 15, 30";
    extract_kv_str(payload, "algo", algo, sizeof(algo));
    extract_kv_str(payload, "array", arrStr, sizeof(arrStr));

    int arr[MAX_TRACE_ARR];
    int size = parse_int_list(arrStr, arr, MAX_TRACE_ARR);
    if (size < 2) {
        int defaultArr[] = {25, 10, 40, 15, 30};
        size = 5;
        memcpy(arr, defaultArr, sizeof(defaultArr));
    }

    int sortedMask[MAX_TRACE_ARR] = {0};
    JsonBuf steps;
    jb_init(&steps);
    int stepCount = 0;
    long long comparisons = 0;
    long long swaps = 0;

    logSortStep(&steps, &stepCount, __LINE__, algo, "INIT",
                "Initial array loaded into C memory.",
                arr, size, -1, -1, -1, -1, -1, 0, size - 1, sortedMask, 0, 0);

    if (strcmp(algo, "bubble") == 0) {
        bubbleSortTrace(arr, size, sortedMask, &steps, &stepCount, &comparisons, &swaps);
    } else if (strcmp(algo, "selection") == 0) {
        selectionSortTrace(arr, size, sortedMask, &steps, &stepCount, &comparisons, &swaps);
    } else if (strcmp(algo, "insertion") == 0) {
        insertionSortTrace(arr, size, sortedMask, &steps, &stepCount, &comparisons, &swaps);
    } else if (strcmp(algo, "merge") == 0) {
        mergeSortTrace(arr, 0, size - 1, size, &steps, &stepCount, &comparisons, &swaps, sortedMask);
        for (int k = 0; k < size; ++k) sortedMask[k] = 1;
    } else {
        strcpy(algo, "quick");
        quickSortTrace(arr, 0, size - 1, size, &steps, &stepCount, &comparisons, &swaps, sortedMask);
        for (int k = 0; k < size; ++k) sortedMask[k] = 1;
    }

    logSortStep(&steps, &stepCount, __LINE__, algo, "DONE",
                "Sorting complete! All elements are in ascending order.",
                arr, size, -1, -1, -1, -1, -1, 0, size - 1, sortedMask, comparisons, swaps);

    double clockMs = 0.0;
    double elapsedUs = dsa_timer_elapsed_us(&timer, &clockMs);

    jb_append(out, "{\"module\":\"co4_search_sort\",\"op\":\"sort\",\"algo\":");
    jb_append_json_str(out, algo);
    jb_appendf(out, ",\"n\":%d,\"comparisons\":%lld,\"swaps\":%lld,\"time_us\":%.3f,\"clock_ms\":%.4f,\"steps\":[",
               size, comparisons, swaps, elapsedUs, clockMs);
    jb_append(out, steps.data);
    jb_append(out, "]}");
    jb_free(&steps);
}

/* =========================================================================
 * Section D: Empirical Benchmark Mode (N = 100 .. 10,000)
 * ========================================================================= */

static void benchmarkBubbleSort(int *arr, int size, SortStats *stats) {
    DsaTimer timer;
    dsa_timer_start(&timer);
    long long comparisons = 0;
    long long swaps = 0;

    for (int pass = 0; pass < size - 1; ++pass) {
        int swapped = 0;
        for (int j = 0; j < size - pass - 1; ++j) {
            comparisons = comparisons + 1;
            if (arr[j] > arr[j + 1]) {
                swapElements(&arr[j], &arr[j + 1]);
                swaps = swaps + 1;
                swapped = 1;
            }
        }
        if (!swapped) {
            break;
        }
    }
    stats->comparisons = comparisons;
    stats->swaps = swaps;
    stats->time_us = dsa_timer_elapsed_us(&timer, &stats->clock_ms);
}

static void benchmarkSelectionSort(int *arr, int size, SortStats *stats) {
    DsaTimer timer;
    dsa_timer_start(&timer);
    long long comparisons = 0;
    long long swaps = 0;

    for (int pass = 0; pass < size - 1; ++pass) {
        int minIndex = pass;
        for (int j = pass + 1; j < size; ++j) {
            comparisons = comparisons + 1;
            if (arr[j] < arr[minIndex]) {
                minIndex = j;
            }
        }
        if (minIndex != pass) {
            swapElements(&arr[pass], &arr[minIndex]);
            swaps = swaps + 1;
        }
    }
    stats->comparisons = comparisons;
    stats->swaps = swaps;
    stats->time_us = dsa_timer_elapsed_us(&timer, &stats->clock_ms);
}

static void benchmarkInsertionSort(int *arr, int size, SortStats *stats) {
    DsaTimer timer;
    dsa_timer_start(&timer);
    long long comparisons = 0;
    long long swaps = 0;

    for (int pass = 1; pass < size; ++pass) {
        int key = arr[pass];
        int j = pass - 1;
        while (j >= 0) {
            comparisons = comparisons + 1;
            if (arr[j] > key) {
                arr[j + 1] = arr[j];
                swaps = swaps + 1;
                j = j - 1;
            } else {
                break;
            }
        }
        arr[j + 1] = key;
    }
    stats->comparisons = comparisons;
    stats->swaps = swaps;
    stats->time_us = dsa_timer_elapsed_us(&timer, &stats->clock_ms);
}

static void benchmarkMergeRec(int *arr, int *temp, int low, int high,
                              long long *comparisons, long long *swaps) {
    if (low >= high) {
        return;
    }
    int mid = low + (high - low) / 2;
    benchmarkMergeRec(arr, temp, low, mid, comparisons, swaps);
    benchmarkMergeRec(arr, temp, mid + 1, high, comparisons, swaps);

    int i = low;
    int j = mid + 1;
    int k = low;
    while (i <= mid && j <= high) {
        *comparisons = *comparisons + 1;
        if (arr[i] <= arr[j]) {
            temp[k++] = arr[i++];
        } else {
            temp[k++] = arr[j++];
            *swaps = *swaps + 1;
        }
    }
    while (i <= mid) temp[k++] = arr[i++];
    while (j <= high) temp[k++] = arr[j++];
    for (int p = low; p <= high; ++p) {
        arr[p] = temp[p];
    }
}

static void benchmarkMergeSort(int *arr, int size, SortStats *stats) {
    int *temp = (int *)malloc((size_t)size * sizeof(int));
    DsaTimer timer;
    dsa_timer_start(&timer);
    long long comparisons = 0;
    long long swaps = 0;

    if (temp != NULL) {
        benchmarkMergeRec(arr, temp, 0, size - 1, &comparisons, &swaps);
    }
    stats->comparisons = comparisons;
    stats->swaps = swaps;
    stats->time_us = dsa_timer_elapsed_us(&timer, &stats->clock_ms);
    free(temp);
}

static void benchmarkQuickRec(int *arr, int low, int high,
                              long long *comparisons, long long *swaps) {
    while (low < high) {
        int mid = low + (high - low) / 2;
        if (arr[mid] < arr[low]) { swapElements(&arr[low], &arr[mid]); *swaps = *swaps + 1; }
        if (arr[high] < arr[low]) { swapElements(&arr[low], &arr[high]); *swaps = *swaps + 1; }
        if (arr[mid] < arr[high]) { swapElements(&arr[mid], &arr[high]); *swaps = *swaps + 1; }

        int pivot = arr[high];
        int smallerBoundary = low - 1;
        for (int j = low; j < high; ++j) {
            *comparisons = *comparisons + 1;
            if (arr[j] < pivot) {
                smallerBoundary = smallerBoundary + 1;
                if (smallerBoundary != j) {
                    swapElements(&arr[smallerBoundary], &arr[j]);
                    *swaps = *swaps + 1;
                }
            }
        }

        int pivotIndex = smallerBoundary + 1;
        if (pivotIndex != high) {
            swapElements(&arr[pivotIndex], &arr[high]);
            *swaps = *swaps + 1;
        }

        if (pivotIndex - low < high - pivotIndex) {
            benchmarkQuickRec(arr, low, pivotIndex - 1, comparisons, swaps);
            low = pivotIndex + 1;
        } else {
            benchmarkQuickRec(arr, pivotIndex + 1, high, comparisons, swaps);
            high = pivotIndex - 1;
        }
    }
}

static void benchmarkQuickSort(int *arr, int size, SortStats *stats) {
    DsaTimer timer;
    dsa_timer_start(&timer);
    long long comparisons = 0;
    long long swaps = 0;
    benchmarkQuickRec(arr, 0, size - 1, &comparisons, &swaps);
    stats->comparisons = comparisons;
    stats->swaps = swaps;
    stats->time_us = dsa_timer_elapsed_us(&timer, &stats->clock_ms);
}

static void fillBenchmarkArray(int *arr, int size, const char *order, unsigned int seed) {
    if (strcmp(order, "sorted") == 0) {
        for (int i = 0; i < size; ++i) {
            arr[i] = i + 1;
        }
    } else if (strcmp(order, "reverse") == 0) {
        for (int i = 0; i < size; ++i) {
            arr[i] = size - i;
        }
    } else {
        srand(seed);
        for (int i = 0; i < size; ++i) {
            arr[i] = (rand() % (size * 10)) + 1;
        }
    }
}

void co4_run_benchmark(const char *payload, JsonBuf *out) {
    DsaTimer totalTimer;
    dsa_timer_start(&totalTimer);

    char order[32] = "random";
    char sizesStr[128] = "100,500,1000,5000,10000";
    extract_kv_str(payload, "order", order, sizeof(order));
    extract_kv_str(payload, "sizes", sizesStr, sizeof(sizesStr));

    int sizes[10];
    int sizeCount = parse_int_list(sizesStr, sizes, 10);
    if (sizeCount == 0) {
        int defaults[] = {100, 500, 1000, 5000, 10000};
        sizeCount = 5;
        memcpy(sizes, defaults, sizeof(defaults));
    }

    jb_append(out, "{\"module\":\"co4_search_sort\",\"op\":\"benchmark\",\"order\":");
    jb_append_json_str(out, order);
    jb_append(out, ",\"results\":[");

    for (int i = 0; i < sizeCount; ++i) {
        int size = sizes[i];
        if (size < 10) size = 10;
        if (size > 25000) size = 25000;

        int *baseArr = (int *)malloc((size_t)size * sizeof(int));
        int *workArr = (int *)malloc((size_t)size * sizeof(int));
        if (baseArr == NULL || workArr == NULL) {
            free(baseArr);
            free(workArr);
            continue;
        }
        fillBenchmarkArray(baseArr, size, order, 42u + (unsigned int)size);

        SortStats stBubble, stSelection, stInsertion, stMerge, stQuick;
        memcpy(workArr, baseArr, (size_t)size * sizeof(int)); benchmarkBubbleSort(workArr, size, &stBubble);
        memcpy(workArr, baseArr, (size_t)size * sizeof(int)); benchmarkSelectionSort(workArr, size, &stSelection);
        memcpy(workArr, baseArr, (size_t)size * sizeof(int)); benchmarkInsertionSort(workArr, size, &stInsertion);
        memcpy(workArr, baseArr, (size_t)size * sizeof(int)); benchmarkMergeSort(workArr, size, &stMerge);
        memcpy(workArr, baseArr, (size_t)size * sizeof(int)); benchmarkQuickSort(workArr, size, &stQuick);

        if (i > 0) {
            jb_append_char(out, ',');
        }
        jb_appendf(out, "{\"n\":%d,\"algorithms\":{", size);
        jb_appendf(out, "\"Bubble\":{\"comparisons\":%lld,\"swaps\":%lld,\"time_us\":%.2f,\"clock_ms\":%.4f},",
                   stBubble.comparisons, stBubble.swaps, stBubble.time_us, stBubble.clock_ms);
        jb_appendf(out, "\"Selection\":{\"comparisons\":%lld,\"swaps\":%lld,\"time_us\":%.2f,\"clock_ms\":%.4f},",
                   stSelection.comparisons, stSelection.swaps, stSelection.time_us, stSelection.clock_ms);
        jb_appendf(out, "\"Insertion\":{\"comparisons\":%lld,\"swaps\":%lld,\"time_us\":%.2f,\"clock_ms\":%.4f},",
                   stInsertion.comparisons, stInsertion.swaps, stInsertion.time_us, stInsertion.clock_ms);
        jb_appendf(out, "\"Merge\":{\"comparisons\":%lld,\"swaps\":%lld,\"time_us\":%.2f,\"clock_ms\":%.4f},",
                   stMerge.comparisons, stMerge.swaps, stMerge.time_us, stMerge.clock_ms);
        jb_appendf(out, "\"Quick\":{\"comparisons\":%lld,\"swaps\":%lld,\"time_us\":%.2f,\"clock_ms\":%.4f}",
                   stQuick.comparisons, stQuick.swaps, stQuick.time_us, stQuick.clock_ms);
        jb_append(out, "}}");

        free(baseArr);
        free(workArr);
    }

    double clockMs = 0.0;
    double totalUs = dsa_timer_elapsed_us(&totalTimer, &clockMs);
    jb_appendf(out, "],\"total_time_us\":%.3f,\"total_clock_ms\":%.4f}", totalUs, clockMs);
}

#ifndef NO_MAIN
int main(int argc, char **argv) {
    const char *op = cli_get_arg(argc, argv, "--op");
    if (op == NULL) {
        op = "benchmark";
    }

    char *stdinBuf = NULL;
    const char *payload = cli_get_arg(argc, argv, "--payload");
    if (cli_has_flag(argc, argv, "--stdin")) {
        stdinBuf = read_stdin_all();
        payload = (stdinBuf != NULL) ? stdinBuf : "";
    } else if (payload == NULL) {
        payload = "";
    }

    JsonBuf out;
    jb_init(&out);

    if (strcmp(op, "search") == 0) {
        co4_run_search(payload, &out);
    } else if (strcmp(op, "sort") == 0) {
        co4_run_sort(payload, &out);
    } else if (strcmp(op, "benchmark") == 0) {
        co4_run_benchmark(payload, &out);
    } else {
        jb_append(&out, "{\"error\":\"Unknown op for co4_search_sort\"}");
    }

    printf("%s\n", out.data);
    jb_free(&out);
    free(stdinBuf);
    return 0;
}
#endif
