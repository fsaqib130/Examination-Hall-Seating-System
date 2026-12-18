#pragma once
// Sorting and searching algorithms (generic, comparator based).
namespace Algo {

// Bubble sort. Time: O(n^2) worst/avg, O(n) best (already sorted). Space O(1). Stable.
template <typename T, typename Less>
void bubbleSort(T* a, int n, Less less) {
    for (int i = 0; i < n - 1; ++i) {
        bool swapped = false;
        for (int j = 0; j < n - 1 - i; ++j)
            if (less(a[j + 1], a[j])) { T t = a[j]; a[j] = a[j + 1]; a[j + 1] = t; swapped = true; }
        if (!swapped) break;
    }
}

// Insertion sort. Time: O(n^2) worst/avg, O(n) best. Space O(1). Stable. Great for tiny arrays.
template <typename T, typename Less>
void insertionSort(T* a, int n, Less less) {
    for (int i = 1; i < n; ++i) {
        T key = a[i];
        int j = i - 1;
        while (j >= 0 && less(key, a[j])) { a[j + 1] = a[j]; --j; }
        a[j + 1] = key;
    }
}

// Merge sort (RECURSIVE divide & conquer). Time: O(n log n) always. Space O(n). Stable.
template <typename T, typename Less>
void mergeSortRec(T* a, T* tmp, int lo, int hi, Less less) {
    if (lo >= hi) return;                                  // base case: 0 or 1 element
    int mid = lo + (hi - lo) / 2;
    mergeSortRec(a, tmp, lo, mid, less);                   // sort left half
    mergeSortRec(a, tmp, mid + 1, hi, less);               // sort right half
    int i = lo, j = mid + 1, k = lo;                       // merge the two sorted halves
    while (i <= mid && j <= hi) tmp[k++] = less(a[j], a[i]) ? a[j++] : a[i++];
    while (i <= mid) tmp[k++] = a[i++];
    while (j <= hi) tmp[k++] = a[j++];
    for (k = lo; k <= hi; ++k) a[k] = tmp[k];
}
template <typename T, typename Less>
void mergeSort(T* a, int n, Less less) {
    if (n < 2) return;
    T* tmp = new T[n];
    mergeSortRec(a, tmp, 0, n - 1, less);
    delete[] tmp;
}

// Linear search. Time: O(n). Works on unsorted data. Returns index or -1.
template <typename T, typename K, typename KeyOf>
int linearSearch(T* a, int n, const K& key, KeyOf keyOf) {
    for (int i = 0; i < n; ++i) if (keyOf(a[i]) == key) return i;
    return -1;
}

// Binary search (RECURSIVE). Array MUST be sorted by key. Time: O(log n). Returns index or -1.
template <typename T, typename K, typename KeyOf>
int binarySearchRec(T* a, int lo, int hi, const K& key, KeyOf keyOf) {
    if (lo > hi) return -1;
    int mid = lo + (hi - lo) / 2;
    K mk = keyOf(a[mid]);
    if (mk == key) return mid;
    if (key < mk) return binarySearchRec(a, lo, mid - 1, key, keyOf);
    return binarySearchRec(a, mid + 1, hi, key, keyOf);
}

} // namespace Algo
