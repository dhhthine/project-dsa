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

// ==================== INTROSORT HELPERS ====================

// Time: O(n) best, O(n^2) average/worst | Space: O(1)
static void insertionRange(Record* a, int n,
                           Counters& c, const Block* block) {
    for (int i = 1; i < n; ++i) {
        int j = i;

        while (j > 0 && comesBefore(a[j], a[j - 1], c, block)) {
            swapAt(a, j, j - 1, c);
            --j;
        }
    }
}

// Time: O(1) best, O(log n) worst | Space: O(1)
static void siftDown(Record* a, int root, int n,
                     Counters& c, const Block* block) {
    while (root < n / 2) {
        int child = 2 * root + 1;

        // Keep the record that belongs last at the root.
        if (child + 1 < n &&
            comesBefore(a[child], a[child + 1], c, block))
            ++child;

        if (!comesBefore(a[root], a[child], c, block))
            break;

        swapAt(a, root, child, c);

        root = child;
    }
}

// Time: O(n log n) upper bound | Space: O(1)
static void heapRange(Record* a, int n,
                      Counters& c, const Block* block) {
    // Build heap
    for (int i = n / 2 - 1; i >= 0; --i)
        siftDown(a, i, n, c, block);

    // Extract elements from heap
    for (int end = n - 1; end > 0; --end) {
        swapAt(a, 0, end, c);

        siftDown(a, 0, end, c, block);
    }
}

// Time: O(n) best, O(n log n) average, O(n^2) worst for plain Quick Sort
// Introsort worst: O(n log n) | Stack: O(log n) for both
static void quickRange(Record* a, int left, int right,
                       Counters& c, PivotStrategy strategy,
                       const Block* block, int depth = -1) {
    while (right - left > 1) {

        // -1 keeps the original Quick Sort behavior.
        if (depth >= 0) {
            int size = right - left;

            // Small partition: use Insertion Sort
            if (size <= 16) {
                insertionRange(a + left, size, c, block);
                return;
            }

            // Depth limit reached: use Heap Sort
            if (depth == 0) {
                heapRange(a + left, size, c, block);
                return;
            }

            --depth;
        }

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
            quickRange(a, left, lt, c, strategy, block, depth);

            left = gt;
        }
        else {
            quickRange(a, gt, right, c, strategy, block, depth);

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

// ==================== INTROSORT ====================

// Time: O(n) best, O(n log n) average/worst
// Space: O(log n)
void introSort(Record* a, int n, Counters& c,
               const Block* block) {
    if (n < 2)
        return;

    int depth = 0;

    for (int k = n; k > 1; k /= 2)
        depth += 2;

    quickRange(a, 0, n, c, PivotStrategy::First, block, depth);
}

// Time: O(n) best, O(n log n) average/worst
// Space: O(log n)
void introSortCli(Record* a, int n) {
    Counters c;

    introSort(a, n, c);
}

