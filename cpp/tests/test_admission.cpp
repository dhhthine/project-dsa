// test_admission.cpp - tests for admission.h (no external framework).
//   g++ -std=c++17 -O2 -Wall -Iinclude tests/test_admission.cpp src/admission.cpp -o test_admission

#include <cstdio>
#include <string>
#include <vector>

#include "admission.h"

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

// A candidate who took Toan, Ly, Hoa (block A00) with these scores (hundredths).
static Record a00(const char* sbd, int toan, int ly, int hoa, int priority = 0) {
    Record r;
    r.sbd = sbd;
    r.score[TOAN] = toan;
    r.score[LY] = ly;
    r.score[HOA] = hoa;
    r.priority_pts = priority;
    return r;
}

// A00 candidate whose three scores add up to `total` (each part at most 10.00).
static Record a00Total(const char* sbd, int total) {
    const int toan = total < 1000 ? total : 1000;
    const int rest = total - toan;
    const int ly = rest < 1000 ? rest : 1000;
    const int hoa = rest - ly;
    return a00(sbd, toan, ly, hoa);
}

static const Block& A00() { return *findBlock("A00"); }

// ---- blocks ----

static void test_find_block() {
    CHECK(findBlock("A00") != nullptr);
    CHECK(findBlock("a00") != nullptr);          // case does not matter
    CHECK(findBlock("D01") != nullptr);
    CHECK(findBlock("Z99") == nullptr);
    CHECK(findBlock("") == nullptr);
    CHECK(findBlock("A0") == nullptr);           // a prefix is not a match
    CHECK(findBlock("A000") == nullptr);         // neither is something longer
}

static void test_block_subjects() {
    const Block& a = *findBlock("A00");
    CHECK(a.subject[0] == TOAN && a.subject[1] == LY && a.subject[2] == HOA);
    const Block& d = *findBlock("D01");
    CHECK(d.subject[0] == TOAN && d.subject[1] == VAN && d.subject[2] == NGOAI_NGU);
    CHECK(blockCount() >= 5);
}

// ---- admissionScore / hasBlock ----

static void test_score_sums_three_subjects_and_priority() {
    const Record r = a00("1", 825, 700, 920, 25);       // 8.25 + 7.0 + 9.2 + 0.25
    CHECK(admissionScore(r, A00()) == 825 + 700 + 920 + 25);
    CHECK(admissionScore(a00("2", 500, 500, 500), A00()) == 1500);   // priority 0
}

static void test_score_ignores_other_subjects() {
    Record r = a00("1", 800, 800, 800);
    r.score[VAN] = 1000;                                 // not part of A00
    CHECK(admissionScore(r, A00()) == 2400);
    CHECK(admissionScore(r, *findBlock("D01")) == NO_SCORE);   // D01 needs NGOAI_NGU, missing
}

static void test_missing_subject_means_no_score() {
    Record r = a00("1", 900, 900, 900, 50);
    r.score[HOA] = NO_SCORE;                              // did not take Hoa
    CHECK(!hasBlock(r, A00()));
    CHECK(admissionScore(r, A00()) == NO_SCORE);          // priority points do not rescue it
}

static void test_zero_points_is_still_taken() {
    const Record r = a00("1", 0, 0, 0);
    CHECK(hasBlock(r, A00()));
    CHECK(admissionScore(r, A00()) == 0);                 // 0 points, not "missing"
}

// ---- filterByBlock ----

static void test_filter_keeps_only_eligible_in_order() {
    std::vector<Record> v;
    v.push_back(a00("1", 800, 800, 800));                 // eligible
    Record notEligible = a00("2", 900, 900, 900);
    notEligible.score[LY] = NO_SCORE;
    v.push_back(notEligible);                             // not eligible
    v.push_back(a00("3", 100, 100, 100));                 // eligible
    const std::vector<int> idx = filterByBlock(v, A00());
    CHECK(idx.size() == 2);
    if (idx.size() == 2) CHECK(idx[0] == 0 && idx[1] == 2);
    CHECK(filterByBlock(std::vector<Record>(), A00()).empty());
}

// ---- findCutoff ----

static void test_cutoff_tie_at_boundary_admits_everyone_tied() {
    // totals: 30.00, 29.00, 29.00, 28.00, 20.00 ; quota 2 -> the 2nd place is tied
    std::vector<Record> v = {a00Total("1", 3000), a00Total("2", 2900), a00Total("3", 2900),
                             a00Total("4", 2800), a00Total("5", 2000)};
    const CutoffResult r = findCutoff(v, A00(), 2);
    CHECK(r.valid && r.eligible == 5);
    CHECK(r.cutoff == 2900);
    CHECK(r.admitted == 3);                               // quota 2, but the tie admits 3
    CHECK(r.quotaFilled);
}

static void test_cutoff_exact_quota_no_tie() {
    std::vector<Record> v = {a00Total("1", 3000), a00Total("2", 2900), a00Total("3", 2800)};
    const CutoffResult r = findCutoff(v, A00(), 1);
    CHECK(r.valid && r.cutoff == 3000 && r.admitted == 1 && r.quotaFilled);
    const CutoffResult r3 = findCutoff(v, A00(), 3);
    CHECK(r3.valid && r3.cutoff == 2800 && r3.admitted == 3 && r3.quotaFilled);
}

static void test_cutoff_quota_larger_than_candidates() {
    std::vector<Record> v = {a00Total("1", 3000), a00Total("2", 2900), a00Total("3", 2000)};
    const CutoffResult r = findCutoff(v, A00(), 10);
    CHECK(r.valid);
    CHECK(r.eligible == 3 && r.admitted == 3);            // everybody is admitted
    CHECK(r.cutoff == 2000);                              // the lowest score
    CHECK(!r.quotaFilled);                                // and we say the quota was not filled
}

static void test_cutoff_nobody_eligible_or_bad_quota() {
    CHECK(!findCutoff(std::vector<Record>(), A00(), 5).valid);          // empty list
    Record r = a00Total("1", 3000);
    r.score[HOA] = NO_SCORE;
    CHECK(!findCutoff(std::vector<Record>{r}, A00(), 1).valid);          // nobody took the block
    std::vector<Record> v = {a00Total("1", 3000)};
    CHECK(!findCutoff(v, A00(), 0).valid);                               // quota must be >= 1
    CHECK(!findCutoff(v, A00(), -5).valid);
}

static void test_cutoff_ignores_candidates_without_the_block() {
    std::vector<Record> v = {a00Total("1", 1000), a00Total("2", 900)};
    Record strongButMissing = a00Total("3", 3000);
    strongButMissing.score[LY] = NO_SCORE;                // great marks, but no Ly
    v.push_back(strongButMissing);
    const CutoffResult r = findCutoff(v, A00(), 1);
    CHECK(r.eligible == 2);
    CHECK(r.cutoff == 1000 && r.admitted == 1);           // the missing-Ly candidate is not counted
}

static void test_cutoff_all_equal_scores() {
    std::vector<Record> v = {a00Total("1", 2000), a00Total("2", 2000), a00Total("3", 2000)};
    const CutoffResult r = findCutoff(v, A00(), 1);
    CHECK(r.valid && r.cutoff == 2000);
    CHECK(r.admitted == 3);                               // all tied at the cut-off
}

static void test_cutoff_priority_changes_the_result() {
    std::vector<Record> v = {a00("1", 800, 800, 800, 0),      // 24.00
                             a00("2", 700, 800, 800, 200)};   // 23.00 + 2.00 = 25.00
    const CutoffResult r = findCutoff(v, A00(), 1);
    CHECK(r.cutoff == 2500 && r.admitted == 1);
}

static void test_cutoff_extreme_scores() {
    std::vector<Record> v = {a00("1", 1000, 1000, 1000, 1000),   // 40.00 = the maximum
                             a00("2", 0, 0, 0, 0)};               // 0.00 = the minimum
    const CutoffResult top = findCutoff(v, A00(), 1);
    CHECK(top.cutoff == MAX_ADMISSION_SCORE && top.admitted == 1);
    const CutoffResult both = findCutoff(v, A00(), 2);
    CHECK(both.cutoff == 0 && both.admitted == 2 && both.quotaFilled);
}

int main() {
    struct T { const char* name; void (*fn)(); };
    const T tests[] = {
        {"findBlock", test_find_block},
        {"block subjects", test_block_subjects},
        {"score = 3 subjects + priority", test_score_sums_three_subjects_and_priority},
        {"score ignores other subjects", test_score_ignores_other_subjects},
        {"missing subject -> NO_SCORE", test_missing_subject_means_no_score},
        {"zero points is still taken", test_zero_points_is_still_taken},
        {"filterByBlock", test_filter_keeps_only_eligible_in_order},
        {"cutoff: tie at the boundary", test_cutoff_tie_at_boundary_admits_everyone_tied},
        {"cutoff: exact quota, no tie", test_cutoff_exact_quota_no_tie},
        {"cutoff: quota larger than candidates", test_cutoff_quota_larger_than_candidates},
        {"cutoff: nobody eligible / bad quota", test_cutoff_nobody_eligible_or_bad_quota},
        {"cutoff: ignores candidates without the block", test_cutoff_ignores_candidates_without_the_block},
        {"cutoff: all equal scores", test_cutoff_all_equal_scores},
        {"cutoff: priority points matter", test_cutoff_priority_changes_the_result},
        {"cutoff: extreme scores", test_cutoff_extreme_scores},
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
