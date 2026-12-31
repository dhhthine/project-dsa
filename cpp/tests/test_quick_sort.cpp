#include "sorts_fast.h"
#include "registry.h"

#include <algorithm>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#define CHECK(cond) do { \
    if (!(cond)) { \
        std::cerr << __FILE__ << ':' << __LINE__ \
                  << " FAIL " << #cond << '\n'; \
        return false; \
    } \
} while (0)

// Time: O(1) for fixed-size data | Space: O(1)
static Record candidate(int id, int math,
                        int physics, int chemistry) {
    Record r;

    r.sbd = std::to_string(10000000 + id);
    r.score[TOAN] = math;
    r.score[LY] = physics;
    r.score[HOA] = chemistry;

    return r;
}

// Time: O(n log n) average, O(n^2) worst
// Space: O(n)
static bool testStrategy(PivotStrategy strategy,
                         const char* name) {
    Counters c;

    // Test 1: Empty array
    quickSort(nullptr, 0, c, strategy);

    CHECK(c.comparisons == 0 && c.swaps == 0);

    // Test 2: CLI registration
    const AlgoEntry* entry = findAlgo(name);

    CHECK(entry != nullptr);

    // Fixed seed for reproducible test data
    std::mt19937 gen(42);

    // Test 3: Small arrays and random input
    for (int n : {1, 2, 3, 4, 513}) {
        std::vector<Record> data;

        for (int i = 0; i < n; ++i) {
            data.push_back(
                candidate(i, (gen() % 11) * 100, 700, 800)
            );
        }

        std::shuffle(data.begin(), data.end(), gen);

        auto expected = data;

        std::sort(expected.begin(), expected.end(), before);

        entry->fn(data.data(), n);

        for (int i = 0; i < n; ++i)
            CHECK(data[i].sbd == expected[i].sbd);

        // Test 4: Reversed input
        std::reverse(data.begin(), data.end());

        c = {};

        quickSort(data.data(), n, c, strategy);

        for (int i = 0; i < n; ++i)
            CHECK(data[i].sbd == expected[i].sbd);

        // Test 5: Counters
        if (n == 1)
            CHECK(c.comparisons == 0 && c.swaps == 0);

        if (n == 2 && strategy == PivotStrategy::First)
            CHECK(c.comparisons > 0 && c.swaps == 1);
    }

    // Test 6: Admission score and multi-key ordering
    const Block* block = findBlock("A00");

    CHECK(block != nullptr);

    Record group[] = {
        candidate(2, 900, 800, 800),
        candidate(3, 800, 900, 800),
        candidate(1, 900, 800, 800),
        candidate(4, 700, 900, 900)
    };

    group[3].priority_pts = 25;

    quickSort(group, 4, c, strategy, block);

    CHECK(group[0].sbd == "10000004");
    CHECK(group[1].sbd == "10000001");
    CHECK(group[2].sbd == "10000002");
    CHECK(group[3].sbd == "10000003");

    // Test 7: 100,000 identical records
    const int n = 100000;

    std::vector<Record> a(
        n, candidate(1, 900, 800, 700)
    );

    quickSort(a.data(), n, c, strategy);

    CHECK(isSortedByBefore(a.data(), n));

    // Test 8: 100,000 already sorted records
    for (int i = 0; i < n; ++i)
        a[i].sbd = std::to_string(10000000 + i);

    c = {};

    quickSort(a.data(), n, c, strategy);

    for (int i = 0; i < n; ++i)
        CHECK(a[i].sbd == std::to_string(10000000 + i));

    CHECK(c.comparisons > 0);

    return true;
}

// Time: O(n^2) worst per dataset | Space: O(n)
int main() {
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