#include "sorts_fast.h"
#include "registry.h"
#include <algorithm>
#include <iostream>
#include <vector>

// Time: O(n log n) | Space: O(n)
static bool check(int n) {
    std::vector<Record> a(n);

    // Generate reversed records
    for (int i = 0; i < n; ++i)
        a[i].sbd = std::to_string(10000000 + n - i);

    // Reference result
    auto expected = a;

    std::sort(expected.begin(), expected.end(), before);

    Counters c;

    introSort(a.data(), n, c);

    // Compare with std::sort
    for (int i = 0; i < n; ++i)
        if (a[i].sbd != expected[i].sbd)
            return false;

    // Check counters for two elements
    if (n == 2)
        return c.comparisons == 1 && c.swaps == 1;

    // Guard against quadratic degeneration
    if (n == 100000)
        return c.comparisons > 0 &&
               c.comparisons < 100LL * n;

    return true;
}

// Time: O(n log n) worst | Space: O(n)
int main() {
    // Test 1: Empty array, single element,
    // small arrays and large reversed input
    for (int n : {0, 1, 2, 16, 17, 100000}) {
        if (!check(n)) {
            std::cerr << "FAIL n=" << n << '\n';
            return 1;
        }
    }

    // Test 2: CLI registration
    const AlgoEntry* entry = findAlgo("intro");

    if (!entry)
        return 1;

    // Test 3: Mixed scores
    std::vector<Record> a(1000);

    for (int i = 0; i < 1000; ++i) {
        a[i].sbd = std::to_string(10000000 + i);

        a[i].score[TOAN] = (37 * i % 11) * 100;
        a[i].score[LY] = 700;
        a[i].score[HOA] = 700;

        a[i].priority_pts = (i % 3) * 100;
    }

    entry->fn(a.data(), 1000);

    if (!isSortedByBefore(a.data(), 1000))
        return 1;

    // Test 4: Admission ordering
    const Block* block = findBlock("A00");

    if (!block)
        return 1;

    Counters c;

    introSort(a.data(), 1000, c, block);

    for (int i = 1; i < 1000; ++i)
        if (beforeAdmission(a[i], a[i - 1], *block))
            return 1;

    // Test 5: Identical records
    a.assign(1000, Record{});

    c = {};

    introSort(a.data(), 1000, c);

    if (c.swaps != 0 || c.comparisons != 2000)
        return 1;

    std::cout << "PASS Introsort\n";

    return 0;
}