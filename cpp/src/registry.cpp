// registry.cpp - THE MENU of algorithms. Owner: A.
// B and C only ever touch the marked table below (one line per algorithm).

#include "registry.h"
#include <algorithm>
#include "order.h"
#include "sorts_fast.h"
#include "radix.h"
namespace {

// Baseline from the STL. Allowed ONLY as a reference to compare against (README rule 10.1).
// Time O(n log n), Space O(log n).
void stdSort(Record* a, int n) { std::sort(a, a + n, before); }

// ===================== THE MENU =====================
// To register an algorithm:
//   1. #include its header at the top of this file.
//   2. Add ONE line to the table:  {"name-typed-after--algo", functionName, "B", "short description"},
// Examples (uncomment when the function exists):
//   {"insertion", insertionSort, "B", "Insertion sort"},
//   {"quick-median3", quickSortMedian3, "C", "Quick sort, median-of-3 pivot"},
const AlgoEntry TABLE[] = {
    {"std", stdSort, "A", "std::sort baseline (reference only)"},
    {"radix", radixSort, "A", "Radix sort (LSD): sbd, then total score"},
    // ---- B: add your lines below ----

    // Quick Sort - Member C
    {"quick-first", quickSortFirst, "C", "Quick sort, first pivot"},
    {"quick-median3", quickSortMedian3, "C", "Quick sort, median-of-three pivot"},
    {"quick-random", quickSortRandom, "C", "Quick sort, random pivot"},
};

}  // namespace

// Time O(1), Space O(1).
const AlgoEntry* algoTable() { return TABLE; }

// Time O(1), Space O(1).
int algoCount() { return static_cast<int>(sizeof(TABLE) / sizeof(TABLE[0])); }

// Time O(m) for m algorithms on the menu (m is tiny), Space O(1).
const AlgoEntry* findAlgo(const std::string& name) {
    for (int i = 0; i < algoCount(); ++i)
        if (name == TABLE[i].name) return &TABLE[i];
    return nullptr;
}
