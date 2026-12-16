#include "../include/sorts_fast.h"
#include <vector>

// Time: O(1) for fixed-width IDs | Space: O(1)
bool ranksBefore(const Record& a, const Record& b) {
    if (a.diem_xet_tuyen != b.diem_xet_tuyen)
        return a.diem_xet_tuyen > b.diem_xet_tuyen;

    if (a.toan != b.toan)
        return a.toan > b.toan;

    return a.sbd < b.sbd;
}

// Time: O(n) | Space: O(1) beyond shared buffer
static void mergeRanges(Record* a, Record* temp, int left,
                        int mid, int right, Counters& c) {
    int i = left, j = mid, k = left;

    while (i < mid && j < right) {
        ++c.comparisons;

        if (ranksBefore(a[j], a[i])) {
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
static void sortRange(Record* a, Record* temp, int left,
                      int right, Counters& c) {
    if (right - left <= 1)
        return;

    int mid = left + (right - left) / 2;

    sortRange(a, temp, left, mid, c);
    sortRange(a, temp, mid, right, c);

    mergeRanges(a, temp, left, mid, right, c);
}

// Time: O(n log n) best/average/worst | Space: O(n)
void mergeSort(Record* a, int n, Counters& c) {
    if (n <= 1)
        return;

    std::vector<Record> temp(n);

    sortRange(a, temp.data(), 0, n, c);
}