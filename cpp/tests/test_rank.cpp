// test_rank.cpp - tests for radixRankByBlock() (radix.h), compared with std::sort.
//   g++ -std=c++17 -O2 -Wall -Iinclude tests/test_rank.cpp src/radix.cpp src/admission.cpp -o test_rank

#include <algorithm>
#include <cstdio>
#include <random>
#include <string>
#include <vector>

#include "admission.h"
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

// n random candidates with unique sbd; many blanks and many equal scores.
static std::vector<Record> randomData(int n, unsigned seed) {
    std::mt19937 rng(seed);
    std::vector<int> ids(n);
    for (int i = 0; i < n; ++i) ids[i] = i;
    std::shuffle(ids.begin(), ids.end(), rng);
    std::vector<Record> v(n);
    for (int i = 0; i < n; ++i) {
        char buf[32];
        std::snprintf(buf, sizeof buf, "%08d", 1000000 + ids[i]);
        v[i].sbd = buf;
        for (int s = 0; s < NUM_SUBJECTS; ++s)
            v[i].score[s] = (rng() % 7 == 0) ? NO_SCORE : static_cast<int>(rng() % 5) * 250;
        v[i].priority_pts = static_cast<int>(rng() % 3) * 25;
    }
    return v;
}

// The reference answer: eligible positions sorted with std::sort and beforeAdmission().
static std::vector<int> expectedRank(const std::vector<Record>& v, const Block& block) {
    std::vector<int> idx = filterByBlock(v, block);
    std::sort(idx.begin(), idx.end(), [&](int a, int b) { return beforeAdmission(v[a], v[b], block); });
    return idx;
}

static Record a00(const char* sbd, int toan, int ly, int hoa) {
    Record r;
    r.sbd = sbd;
    r.score[TOAN] = toan;
    r.score[LY] = ly;
    r.score[HOA] = hoa;
    return r;
}

static void test_empty_and_nobody_eligible() {
    const Block& blk = *findBlock("A00");
    CHECK(radixRankByBlock(std::vector<Record>(), blk).empty());
    std::vector<Record> v = {a00("1", 800, 800, NO_SCORE)};    // no Hoa: not eligible
    CHECK(radixRankByBlock(v, blk).empty());
}

static void test_single_eligible() {
    std::vector<Record> v = {a00("1", NO_SCORE, 800, 800), a00("2", 800, 800, 800)};
    const std::vector<int> rank = radixRankByBlock(v, *findBlock("A00"));
    CHECK(rank.size() == 1 && rank[0] == 1);
}

static void test_score_then_toan_then_sbd() {
    std::vector<Record> v = {
        a00("10000005", 500, 600, 900),    // 20.00, Toan 5
        a00("10000001", 700, 700, 700),    // 21.00
        a00("10000003", 900, 600, 500),    // 20.00, Toan 9
        a00("10000004", 500, 900, 600),    // 20.00, Toan 5 (sbd before 10000005)
    };
    const std::vector<int> rank = radixRankByBlock(v, *findBlock("A00"));
    const std::vector<int> want = {1, 2, 3, 0};
    CHECK(rank == want);
}

static void test_priority_points_count() {
    std::vector<Record> v = {a00("1", 800, 800, 800), a00("2", 700, 800, 800)};
    v[1].priority_pts = 200;                                     // 23.00 + 2.00 = 25.00 > 24.00
    const std::vector<int> rank = radixRankByBlock(v, *findBlock("A00"));
    CHECK(rank.size() == 2 && rank[0] == 1 && rank[1] == 0);
}

static void test_block_without_toan_puts_missing_toan_last_on_a_tie() {
    const Block& blk = *findBlock("C00");                        // Van, Su, Dia
    std::vector<Record> v(2);
    for (Record& r : v) r.score[VAN] = r.score[SU] = r.score[DIA] = 700;
    v[0].sbd = "1";                                              // did not take Toan
    v[1].sbd = "2";
    v[1].score[TOAN] = 0;                                        // took Toan and got 0
    const std::vector<int> rank = radixRankByBlock(v, blk);
    CHECK(rank.size() == 2 && rank[0] == 1 && rank[1] == 0);
}

static void test_same_as_std_sort_for_every_block() {
    for (unsigned seed = 1; seed <= 20; ++seed) {
        const std::vector<Record> v = randomData(500, seed);
        for (int b = 0; b < blockCount(); ++b) {
            const Block& blk = blockTable()[b];
            CHECK(radixRankByBlock(v, blk) == expectedRank(v, blk));
        }
    }
}

static void test_records_are_not_changed() {
    const std::vector<Record> v = randomData(100, 30);
    std::vector<Record> copy = v;
    radixRankByBlock(copy, *findBlock("A00"));
    bool same = true;
    for (std::size_t i = 0; i < v.size(); ++i)
        if (v[i].sbd != copy[i].sbd) same = false;
    CHECK(same);
}

// The ranking and the cut-off must tell the same story, including ties and quota > candidates.
static void test_ranking_agrees_with_cutoff() {
    const std::vector<Record> v = randomData(2000, 40);
    const Block& blk = *findBlock("A00");
    const std::vector<int> rank = radixRankByBlock(v, blk);
    const int eligible = static_cast<int>(rank.size());
    for (int quota : {1, 2, 10, 100, eligible, eligible + 50}) {
        const CutoffResult cut = findCutoff(v, blk, quota);
        CHECK(cut.valid);
        CHECK(cut.admitted >= 1 && cut.admitted <= eligible);
        CHECK(admissionScore(v[rank[cut.admitted - 1]], blk) == cut.cutoff);      // last admitted
        if (cut.admitted < eligible)
            CHECK(admissionScore(v[rank[cut.admitted]], blk) < cut.cutoff);       // first rejected
    }
}

static void test_large_input() {
    const std::vector<Record> v = randomData(200000, 50);
    const Block& blk = *findBlock("D01");
    CHECK(radixRankByBlock(v, blk) == expectedRank(v, blk));
}

int main() {
    struct T { const char* name; void (*fn)(); };
    const T tests[] = {
        {"empty list and nobody eligible", test_empty_and_nobody_eligible},
        {"single eligible candidate", test_single_eligible},
        {"score, then Toan, then sbd", test_score_then_toan_then_sbd},
        {"priority points count", test_priority_points_count},
        {"block without Toan", test_block_without_toan_puts_missing_toan_last_on_a_tie},
        {"same as std::sort for every block", test_same_as_std_sort_for_every_block},
        {"records are not changed", test_records_are_not_changed},
        {"ranking agrees with the cut-off", test_ranking_agrees_with_cutoff},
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
