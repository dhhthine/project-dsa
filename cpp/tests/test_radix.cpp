// test_radix.cpp - tests for radix.h, always compared with std::sort / std::stable_sort.
//   g++ -std=c++17 -O2 -Wall -Iinclude tests/test_radix.cpp src/radix.cpp -o test_radix

#include <algorithm>
#include <cstdio>
#include <random>
#include <string>
#include <vector>

#include "order.h"
#include "radix.h"

static int g_failed = 0;
static int g_checks = 0;

#define CHECK(cond)                                                              \
    do {                                                                         \
        ++g_checks;                                                              \
        if (!(cond)) {                                                           \
            ++g_failed;                                                          \
            std::printf("    FAILED %s:%d  %s\n", __FILE__, __LINE__, #cond);    \
        }                                                                        \
    } while (0)

static bool sameRecord(const Record& x, const Record& y) {
    if (x.sbd != y.sbd || x.name != y.name || x.province != y.province || x.priority_pts != y.priority_pts)
        return false;
    for (int i = 0; i < NUM_SUBJECTS; ++i)
        if (x.score[i] != y.score[i]) return false;
    return true;
}

static bool sameList(const std::vector<Record>& x, const std::vector<Record>& y) {
    if (x.size() != y.size()) return false;
    for (std::size_t i = 0; i < x.size(); ++i)
        if (!sameRecord(x[i], y[i])) return false;
    return true;
}

// n random candidates with UNIQUE 8-digit sbd (in random order) and scores in steps of 0.25.
static std::vector<Record> randomData(int n, unsigned seed, int scoreSteps = 41) {
    std::mt19937 rng(seed);
    std::vector<int> ids(n);
    for (int i = 0; i < n; ++i) ids[i] = i;
    std::shuffle(ids.begin(), ids.end(), rng);
    std::vector<Record> v(n);
    for (int i = 0; i < n; ++i) {
        char buf[32];
        std::snprintf(buf, sizeof buf, "%08d", 1000000 + ids[i]);
        v[i].sbd = buf;
        v[i].name = "N" + std::to_string(i);
        v[i].province = "01";
        for (int s = 0; s < NUM_SUBJECTS; ++s)
            v[i].score[s] = (rng() % 6 == 0) ? NO_SCORE : static_cast<int>(rng() % scoreSteps) * 25;
        v[i].priority_pts = static_cast<int>(rng() % 3) * 25;
    }
    return v;
}

static Record withSbd(const char* sbd, const char* name = "x") {
    Record r;
    r.sbd = sbd;
    r.name = name;
    return r;
}

// ---- trivial sizes ----

static void test_empty_and_single() {
    radixSort(nullptr, 0);
    radixSortBySbd(nullptr, 0);
    radixSortByTotalScoreDesc(nullptr, 0);
    std::vector<Record> one = {withSbd("01000001", "only")};
    radixSort(one.data(), 1);
    CHECK(one[0].name == "only");
}

// ---- sbd ----

static void test_sbd_matches_std_sort() {
    std::vector<Record> v = randomData(20000, 1);
    std::vector<Record> expected = v;
    std::sort(expected.begin(), expected.end(), [](const Record& x, const Record& y) { return x.sbd < y.sbd; });
    radixSortBySbd(v.data(), static_cast<int>(v.size()));
    CHECK(sameList(v, expected));
}

static void test_sbd_different_lengths_and_leading_zeros() {
    std::vector<Record> v = {withSbd("10"), withSbd("2"), withSbd("1"), withSbd(""), withSbd("100"),
                             withSbd("01"), withSbd("1"), withSbd("09")};
    std::vector<Record> expected = v;
    std::stable_sort(expected.begin(), expected.end(), [](const Record& x, const Record& y) { return x.sbd < y.sbd; });
    radixSortBySbd(v.data(), static_cast<int>(v.size()));
    CHECK(sameList(v, expected));
    CHECK(v[0].sbd == "");                              // the empty text is the smallest
}

static void test_sbd_equal_keys_keep_original_order() {
    std::vector<Record> v = {withSbd("5", "first"), withSbd("3", "a"), withSbd("5", "second"), withSbd("5", "third")};
    radixSortBySbd(v.data(), static_cast<int>(v.size()));
    CHECK(v[0].sbd == "3");
    CHECK(v[1].name == "first" && v[2].name == "second" && v[3].name == "third");   // stable
}

// ---- scores ----

static void test_score_desc_matches_stable_sort() {
    std::vector<Record> v = randomData(20000, 2, 5);     // only 5 score values per subject: many ties
    std::vector<Record> expected = v;
    std::stable_sort(expected.begin(), expected.end(),
                     [](const Record& x, const Record& y) { return totalScore(x) > totalScore(y); });
    radixSortByTotalScoreDesc(v.data(), static_cast<int>(v.size()));
    CHECK(sameList(v, expected));                        // equal totals keep the original order too
}

static void test_score_extremes() {
    std::vector<Record> v(3);
    v[0].sbd = "1"; v[1].sbd = "2"; v[2].sbd = "3";
    for (int s = 0; s < NUM_SUBJECTS; ++s) {
        v[0].score[s] = 0;                               // total 0
        v[1].score[s] = MAX_SCORE;                       // total 9000 = the maximum
    }
    // v[2] took nothing: total 0 as well
    radixSortByTotalScoreDesc(v.data(), 3);
    CHECK(v[0].sbd == "2");                              // 9000 first
    CHECK(v[1].sbd == "1" && v[2].sbd == "3");           // the two zeros keep their order
}

// ---- the project order ----

static void test_full_order_matches_std_sort_with_before() {
    std::vector<Record> v = randomData(30000, 3);
    std::vector<Record> expected = v;
    std::sort(expected.begin(), expected.end(), before);
    radixSort(v.data(), static_cast<int>(v.size()));
    CHECK(sameList(v, expected));
    CHECK(isSortedByBefore(v.data(), static_cast<int>(v.size())));
}

static void test_full_order_with_many_ties() {
    std::vector<Record> v = randomData(30000, 4, 3);     // very few distinct scores
    std::vector<Record> expected = v;
    std::sort(expected.begin(), expected.end(), before);
    radixSort(v.data(), static_cast<int>(v.size()));
    CHECK(sameList(v, expected));
}

static void test_already_sorted_reversed_and_identical() {
    std::vector<Record> v = randomData(5000, 5);
    std::sort(v.begin(), v.end(), before);
    std::vector<Record> sortedCopy = v;
    radixSort(v.data(), static_cast<int>(v.size()));
    CHECK(sameList(v, sortedCopy));                      // already sorted: nothing changes

    std::reverse(v.begin(), v.end());
    radixSort(v.data(), static_cast<int>(v.size()));
    CHECK(sameList(v, sortedCopy));                      // reversed: restored

    std::vector<Record> same(1000, withSbd("01000001", "twin"));
    radixSort(same.data(), 1000);
    CHECK(same[0].name == "twin" && same[999].name == "twin" && isSortedByBefore(same.data(), 1000));
}

static void test_duplicate_sbd_keeps_original_order() {
    std::vector<Record> v = {withSbd("2", "a"), withSbd("1", "b"), withSbd("2", "c"), withSbd("1", "d")};
    radixSort(v.data(), 4);                              // equal score and equal sbd: stable
    CHECK(v[0].name == "b" && v[1].name == "d" && v[2].name == "a" && v[3].name == "c");
}

static void test_all_other_fields_travel_with_the_record() {
    std::vector<Record> v = randomData(2000, 6);
    std::vector<Record> expected = v;
    std::sort(expected.begin(), expected.end(), before);
    radixSort(v.data(), static_cast<int>(v.size()));
    bool intact = true;
    for (std::size_t i = 0; i < v.size(); ++i)
        if (!sameRecord(v[i], expected[i])) intact = false;   // name, province, all 9 scores, priority
    CHECK(intact);
}

static void test_large_input() {
    std::vector<Record> v = randomData(200000, 7);
    std::vector<Record> expected = v;
    std::sort(expected.begin(), expected.end(), before);
    radixSort(v.data(), static_cast<int>(v.size()));
    CHECK(sameList(v, expected));
}

int main() {
    struct T { const char* name; void (*fn)(); };
    const T tests[] = {
        {"empty and single element", test_empty_and_single},
        {"sbd: same result as std::sort", test_sbd_matches_std_sort},
        {"sbd: different lengths and leading zeros", test_sbd_different_lengths_and_leading_zeros},
        {"sbd: equal keys keep the original order", test_sbd_equal_keys_keep_original_order},
        {"score: same result as std::stable_sort", test_score_desc_matches_stable_sort},
        {"score: extreme totals", test_score_extremes},
        {"full order: same result as std::sort(before)", test_full_order_matches_std_sort_with_before},
        {"full order: many ties", test_full_order_with_many_ties},
        {"already sorted, reversed, identical", test_already_sorted_reversed_and_identical},
        {"duplicate sbd keeps the original order", test_duplicate_sbd_keeps_original_order},
        {"every field travels with its record", test_all_other_fields_travel_with_the_record},
        {"200000 records", test_large_input},
    };
    int failedTests = 0;
    for (const T& t : tests) {
        const int before_ = g_failed;
        t.fn();
        const bool ok = (g_failed == before_);
        if (!ok) ++failedTests;
        std::printf("[%s] %s\n", ok ? "PASS" : "FAIL", t.name);
    }
    std::printf("\n%d tests, %d failed; %d checks, %d failed\n",
                static_cast<int>(sizeof(tests) / sizeof(tests[0])), failedTests, g_checks, g_failed);
    return g_failed == 0 ? 0 : 1;
}
