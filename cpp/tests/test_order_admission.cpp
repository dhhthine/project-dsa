// test_order_admission.cpp - checks the multi-key order beforeAdmission() in order.h:
//   admission score DOWN, then Toan DOWN, then sbd UP   (README, stable multi-key sort).
//   g++ -std=c++17 -O2 -Wall -Iinclude tests/test_order_admission.cpp src/admission.cpp -o test_order_admission

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "admission.h"
#include "order.h"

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

static Record a00(const char* sbd, int toan, int ly, int hoa, int priority = 0) {
    Record r;
    r.sbd = sbd;
    r.score[TOAN] = toan;
    r.score[LY] = ly;
    r.score[HOA] = hoa;
    r.priority_pts = priority;
    return r;
}

static const Block& A00() { return *findBlock("A00"); }

static void test_admission_score_first() {
    const Record hi = a00("2", 500, 900, 900);        // 23.00
    const Record lo = a00("1", 900, 500, 500);        // 19.00: better Toan, smaller sbd, lower score
    CHECK(beforeAdmission(hi, lo, A00()));
    CHECK(!beforeAdmission(lo, hi, A00()));
}

static void test_toan_breaks_score_tie() {
    const Record bigToan = a00("9", 900, 600, 500);   // 20.00, Toan 9.00
    const Record smallToan = a00("1", 500, 600, 900); // 20.00, Toan 5.00, smaller sbd
    CHECK(beforeAdmission(bigToan, smallToan, A00()));
    CHECK(!beforeAdmission(smallToan, bigToan, A00()));
}

static void test_sbd_breaks_full_tie() {
    const Record first = a00("10000001", 800, 800, 800);
    const Record second = a00("10000002", 800, 800, 800);
    CHECK(beforeAdmission(first, second, A00()));
    CHECK(!beforeAdmission(second, first, A00()));
    CHECK(!beforeAdmission(first, first, A00()));     // never before itself
}

static void test_priority_counts() {
    const Record withPriority = a00("2", 700, 800, 800, 200);   // 23.00 + 2.00 = 25.00
    const Record without = a00("1", 800, 800, 800, 0);          // 24.00
    CHECK(beforeAdmission(withPriority, without, A00()));
}

static void test_candidates_without_the_block_go_last() {
    Record missing = a00("1", 1000, 1000, 1000, 1000);
    missing.score[HOA] = NO_SCORE;                    // no A00 score at all
    const Record weak = a00("2", 0, 0, 0);            // 0.00 but eligible
    CHECK(beforeAdmission(weak, missing, A00()));
    CHECK(!beforeAdmission(missing, weak, A00()));
}

static void test_sorting_a_list() {
    std::vector<Record> v = {a00("5", 700, 700, 700), a00("3", 900, 800, 700), a00("4", 800, 800, 800),
                             a00("1", 900, 700, 800), a00("2", 600, 900, 900)};
    std::sort(v.begin(), v.end(), [](const Record& x, const Record& y) { return beforeAdmission(x, y, A00()); });
    const char* expected[] = {"1", "3", "4", "2", "5"};   // 24.00: Toan 9 (sbd 1, 3), Toan 8, Toan 6; then 21.00
    for (int i = 0; i < 5; ++i) CHECK(v[i].sbd == expected[i]);
}

int main() {
    struct T { const char* name; void (*fn)(); };
    const T tests[] = {
        {"admission score first", test_admission_score_first},
        {"Toan breaks a score tie", test_toan_breaks_score_tie},
        {"sbd breaks a full tie", test_sbd_breaks_full_tie},
        {"priority points count", test_priority_counts},
        {"candidates without the block go last", test_candidates_without_the_block_go_last},
        {"sorting a list", test_sorting_a_list},
    };
    int failedTests = 0;
    for (const T& t : tests) {
        const int before = g_failed;
        t.fn();
        const bool ok = (g_failed == before);
        if (!ok) ++failedTests;
        std::printf("[%s] %s\n", ok ? "PASS" : "FAIL", t.name);
    }
    std::printf("\n%d tests, %d failed; %d checks, %d failed\n",
                static_cast<int>(sizeof(tests) / sizeof(tests[0])), failedTests, g_checks, g_failed);
    return g_failed == 0 ? 0 : 1;
}