#include "../include/sorts_fast.h"
#include <vector>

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