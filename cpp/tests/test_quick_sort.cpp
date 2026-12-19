#include "sorts_fast.h"
#include "registry.h"
#include <algorithm>
#include <iostream>
#include <vector>

// Time: O(1) for fixed-size test data | Space: O(1)
static Record candidate(int id, int math,
                        int physics, int chemistry) {
    Record r;

    r.sbd = std::to_string(10000000 + id);
    r.score[TOAN] = math;
    r.score[LY] = physics;
    r.score[HOA] = chemistry;

    return r;
}

// Time: O(n) best, O(n log n) average, O(n^2) worst
// Space: O(n)
static bool testStrategy(PivotStrategy strategy,
                         const char* name) {
    Counters c;

    // Test 1: Empty array
    quickSort(nullptr, 0, c, strategy);

    // Test 2: Single element
    Record one = candidate(1, 900, 800, 700);

    quickSort(&one, 1, c, strategy);

    if (c.comparisons || c.swaps || one.sbd != "10000001")
        return false;

    // Test 3: Check algorithm registration
    const AlgoEntry* entry = findAlgo(name);

    if (!entry)
        return false;

    // Test 4: Compare with std::sort
    std::vector<Record> data;

    for (int i = 0; i < 513; ++i)
        data.push_back(
            candidate(i, (i * 37 % 11) * 100, 700, 800)
        );

    auto expected = data;

    std::sort(expected.begin(), expected.end(), before);

    entry->fn(data.data(), static_cast<int>(data.size()));

    for (int i = 0; i < 513; ++i)
        if (data[i].sbd != expected[i].sbd)
            return false;

    // Test 5: Reversed input
    std::reverse(data.begin(), data.end());

    quickSort(data.data(), 513, c, strategy);

    if (!isSortedByBefore(data.data(), 513))
        return false;

    // Test 6: Admission score and multi-key ordering
    const Block* block = findBlock("A00");

    if (!block)
        return false;

    Record group[] = {
        candidate(2, 900, 800, 800),
        candidate(3, 800, 900, 800),
        candidate(1, 900, 800, 800),
        candidate(4, 700, 900, 900)
    };

    group[3].priority_pts = 25;

    quickSort(group, 4, c, strategy, block);

    if (group[0].sbd != "10000004" ||
        group[1].sbd != "10000001" ||
        group[2].sbd != "10000002" ||
        group[3].sbd != "10000003")
        return false;

    // Test 7: 100,000 identical records
    data.assign(100000, one);

    c = {};

    quickSort(data.data(), 100000, c, strategy);

    if (c.swaps != 0 || c.comparisons > 200003)
        return false;

    // Test 8: 100,000 already sorted records
    for (int i = 0; i < 100000; ++i)
        data[i].sbd = std::to_string(10000000 + i);

    c = {};

    quickSort(data.data(), 100000, c, strategy);

    for (int i = 0; i < 100000; ++i)
        if (data[i].sbd != std::to_string(10000000 + i))
            return false;

    return c.comparisons > 0;
}

// Time: O(n log n) average, O(n^2) worst per dataset
// Space: O(n)
int main() {
    // Test 9: Comparison and swap counters
    Record pair[] = {
        candidate(2, 700, 800, 800),
        candidate(1, 900, 800, 800)
    };

    Counters c;

    quickSort(pair, 2, c, PivotStrategy::First);

    if (c.comparisons != 3 ||
        c.swaps != 1 ||
        !isSortedByBefore(pair, 2)) {

        std::cerr << "FAIL comparison/swap counters\n";

        return 1;
    }

    const PivotStrategy strategies[] = {
        PivotStrategy::First,
        PivotStrategy::Median3,
        PivotStrategy::Random
    };

    const char* names[] = {
        "quick-first",
        "quick-median3",
        "quick-random"
    };

    int failures = 0;

    for (int i = 0; i < 3; ++i) {
        bool ok = testStrategy(strategies[i], names[i]);

        std::cout << (ok ? "PASS " : "FAIL ")
                  << names[i] << '\n';

        if (!ok)
            ++failures;
    }

    return failures;
}