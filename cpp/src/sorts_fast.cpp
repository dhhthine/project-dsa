#include "../include/sorts_fast.h"
#include <random>
#include <utility>
#include <vector>

// ==================== MERGE SORT ====================

// Time: O(n) | Space: O(1) beyond shared buffer
static void mergeRanges(Record* a, Record* temp,
                        int left, int mid, int right,
                        Counters& c, const Block* block) {
    int i = left, j = mid, k = left;

    while (i < mid && j < right) {
        ++c.comparisons;

        const bool takeRight = block
            ? beforeAdmission(a[j], a[i], *block)
            : before(a[j], a[i]);

        if (takeRight) {
            temp[k++] = a[j++];
        } else {
            temp[k++] = a[i++];
        }
    }

    while (i < mid)
        temp[k++] = a[i++];

    while (j < right)
        temp[k++] = a[j++];

    for (int p = left; p < right; ++p)
        a[p] = temp[p];
}

// Time: O(n log n) | Stack: O(log n), buffer shared
static void sortRange(Record* a, Record* temp,
                      int left, int right,
                      Counters& c, const Block* block) {
    if (right - left <= 1)
        return;

    int mid = left + (right - left) / 2;

    sortRange(a, temp, left, mid, c, block);
    sortRange(a, temp, mid, right, c, block);

    mergeRanges(a, temp, left, mid, right, c, block);
}

// Time: O(n log n) best/average/worst | Space: O(n)
void mergeSort(Record* a, int n, Counters& c,
               const Block* block) {
    if (n <= 1)
        return;

    std::vector<Record> temp(n);

    sortRange(a, temp.data(), 0, n, c, block);
}

// ==================== QUICK SORT ====================

// Time: O(1) for fixed-width IDs | Space: O(1)
static bool comesBefore(const Record& x, const Record& y,
                        Counters& c, const Block* block) {
    ++c.comparisons;

    return block
        ? beforeAdmission(x, y, *block)
        : before(x, y);
}

// Time: O(1) | Space: O(1)
static void swapAt(Record* a, int i, int j, Counters& c) {
    if (i == j)
        return;

    Record temp = std::move(a[i]);
    a[i] = std::move(a[j]);
    a[j] = std::move(temp);

    ++c.swaps;
}

// Time: O(1) expected | Space: O(1)
// Range: [left, right)
static int choosePivot(const Record* a, int left, int right,
                       PivotStrategy strategy,
                       Counters& c, const Block* block,
                       std::minstd_rand& rng) {
    // Strategy 1: First element
    if (strategy == PivotStrategy::First)
        return left;

    // Strategy 2: Random pivot with fixed seed
    if (strategy == PivotStrategy::Random) {
        return std::uniform_int_distribution<int>(
            left, right - 1
        )(rng);
    }

    // Strategy 3: Median-of-three
    if (right - left < 3)
        return left;

    int x = left;
    int y = left + (right - left) / 2;
    int z = right - 1;

    if (comesBefore(a[y], a[x], c, block))
        std::swap(x, y);

    if (comesBefore(a[z], a[y], c, block))
        std::swap(y, z);

    if (comesBefore(a[y], a[x], c, block))
        std::swap(x, y);

    return y;
}

// Time: O(n) | Space: O(1)
// Hoare partition on [left, right)
static int partitionHoare(Record* a, int left, int right,
                          int pivot, Counters& c,
                          const Block* block) {
    swapAt(a, left, pivot, c);

    const Record key = a[left];

    int i = left;
    int j = right - 1;

    while (true) {
        while (comesBefore(a[i], key, c, block))
            ++i;

        while (comesBefore(key, a[j], c, block))
            --j;

        if (i >= j)
            return j + 1;

        swapAt(a, i, j, c);

        ++i;
        --j;
    }
}

// Time: O(n log n) best/average, O(n^2) worst
// Space: O(log n) recursion stack
static void quickRange(Record* a, int left, int right,
                       Counters& c, PivotStrategy strategy,
                       const Block* block,
                       std::minstd_rand& rng) {
    while (right - left > 1) {
        int pivot = choosePivot(
            a, left, right, strategy, c, block, rng
        );

        int p = partitionHoare(
            a, left, right, pivot, c, block
        );

        // Recurse on the smaller partition.
        // Process the larger partition using the loop.
        if (p - left < right - p) {
            quickRange(a, left, p, c, strategy, block, rng);

            left = p;
        }
        else {
            quickRange(a, p, right, c, strategy, block, rng);

            right = p;
        }
    }
}

// Time: O(n log n) best/average, O(n^2) worst
// Space: O(log n)
void quickSort(Record* a, int n, Counters& c,
               PivotStrategy strategy, const Block* block) {
    if (n < 2)
        return;

    std::minstd_rand rng(42);

    quickRange(a, 0, n, c, strategy, block, rng);
}

// Time: O(n log n) best/average, O(n^2) worst
// Space: O(log n)
void quickSortFirst(Record* a, int n) {
    Counters c;

    quickSort(a, n, c, PivotStrategy::First);
}

// Time: O(n log n) best/average, O(n^2) worst
// Space: O(log n)
void quickSortMedian3(Record* a, int n) {
    Counters c;

    quickSort(a, n, c, PivotStrategy::Median3);
}

// Time: O(n log n) best/average, O(n^2) worst
// Space: O(log n)
void quickSortRandom(Record* a, int n) {
    Counters c;

    quickSort(a, n, c, PivotStrategy::Random);
}