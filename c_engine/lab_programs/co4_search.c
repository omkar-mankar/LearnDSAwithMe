#include <stdio.h>

// 1. Sequential (Linear) Search
int linearSearch(int arr[], int n, int target) {
    for (int i = 0; i < n; i++) {
        if (arr[i] == target) {
            return i;
        }
    }
    return -1;
}

// 2. Sentinel Linear Search
int sentinelSearch(int arr[], int n, int target) {
    int last = arr[n - 1];
    arr[n - 1] = target;

    int i = 0;
    while (arr[i] != target) {
        i++;
    }
    arr[n - 1] = last;

    if (i < n - 1 || arr[n - 1] == target) {
        return i;
    }
    return -1;
}

// 3. Binary Search (on Sorted Array)
int binarySearch(int arr[], int n, int target) {
    int low = 0, high = n - 1;
    while (low <= high) {
        int mid = (low + high) / 2;
        if (arr[mid] == target) {
            return mid;
        } else if (arr[mid] < target) {
            low = mid + 1;
        } else {
            high = mid - 1;
        }
    }
    return -1;
}

// 4. Fibonacci Search (on Sorted Array)
int fibonacciSearch(int arr[], int n, int target) {
    int fibM2 = 0, fibM1 = 1, fibM = 1;
    while (fibM < n) {
        fibM2 = fibM1;
        fibM1 = fibM;
        fibM = fibM2 + fibM1;
    }

    int offset = -1;
    while (fibM > 1) {
        int i = (offset + fibM2 < n - 1) ? (offset + fibM2) : (n - 1);
        if (arr[i] < target) {
            fibM = fibM1;
            fibM1 = fibM2;
            fibM2 = fibM - fibM1;
            offset = i;
        } else if (arr[i] > target) {
            fibM = fibM2;
            fibM1 = fibM1 - fibM2;
            fibM2 = fibM - fibM1;
        } else {
            return i;
        }
    }
    if (fibM1 && offset + 1 < n && arr[offset + 1] == target) {
        return offset + 1;
    }
    return -1;
}

int main(void) {
    int arr[] = {10, 15, 25, 30, 40};
    int n = 5, target = 30;

    printf("Linear Search    : index %d\n", linearSearch(arr, n, target));
    printf("Sentinel Search  : index %d\n", sentinelSearch(arr, n, target));
    printf("Binary Search    : index %d\n", binarySearch(arr, n, target));
    printf("Fibonacci Search : index %d\n", fibonacciSearch(arr, n, target));

    return 0;
}
