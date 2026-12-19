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
                       Counters& c, const Block* block) {
    // Strategy 1: First element
    if (strategy == PivotStrategy::First)
        return left;

    // Strategy 2: Random pivot
    if (strategy == PivotStrategy::Random) {
        static thread_local std::mt19937 rng(std::random_device{}());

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

    // Order the three indices without moving records.
    if (comesBefore(a[y], a[x], c, block))
        std::swap(x, y);

    if (comesBefore(a[z], a[y], c, block))
        std::swap(y, z);

    if (comesBefore(a[y], a[x], c, block))
        std::swap(x, y);

    return y;
}

// Time: O(n) best, O(n log n) average, O(n^2) worst
// Space: O(log n) recursion stack
static void quickRange(Record* a, int left, int right,
                       Counters& c, PivotStrategy strategy,
                       const Block* block) {
    while (right - left > 1) {
        // Copy the pivot because its position may change.
        const Record pivot = a[
            choosePivot(a, left, right, strategy, c, block)
        ];

        int lt = left;
        int i = left;
        int gt = right;

        // Three-way partition
        while (i < gt) {
            if (comesBefore(a[i], pivot, c, block)) {
                swapAt(a, lt, i, c);

                ++lt;
                ++i;
            }
            else if (comesBefore(pivot, a[i], c, block)) {
                --gt;

                swapAt(a, i, gt, c);

                // The new element at i still needs checking.
            }
            else {
                ++i;
            }
        }

        // Recurse on the smaller side.
        // Process the larger side using the loop.
        if (lt - left < right - gt) {
            quickRange(a, left, lt, c, strategy, block);

            left = gt;
        }
        else {
            quickRange(a, gt, right, c, strategy, block);

            right = lt;
        }
    }
}

// Time: O(n) best, O(n log n) average, O(n^2) worst
// Space: O(log n)
void quickSort(Record* a, int n, Counters& c,
               PivotStrategy strategy, const Block* block) {
    if (n < 2)
        return;

    quickRange(a, 0, n, c, strategy, block);
}

// Time: O(n) best, O(n log n) average, O(n^2) worst
// Space: O(log n)
void quickSortFirst(Record* a, int n) {
    Counters c;

    quickSort(a, n, c, PivotStrategy::First);
}

// Time: O(n) best, O(n log n) average, O(n^2) worst
// Space: O(log n)
void quickSortMedian3(Record* a, int n) {
    Counters c;

    quickSort(a, n, c, PivotStrategy::Median3);
}

// Time: O(n) best, O(n log n) expected, O(n^2) worst
// Space: O(log n)
void quickSortRandom(Record* a, int n) {
    Counters c;

    quickSort(a, n, c, PivotStrategy::Random);
}