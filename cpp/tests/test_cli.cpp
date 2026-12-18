// test_cli.cpp - tests for cli.h, registry.h and order.h (no external framework).
//   g++ -std=c++17 -O2 -Wall -Iinclude tests/test_cli.cpp src/cli.cpp src/registry.cpp src/csv_io.cpp -o test_cli

#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "cli.h"
#include "csv_io.h"
#include "order.h"
#include "registry.h"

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

static const char* IN_FILE = "test_tmp_cli_in.csv";
static const char* OUT_FILE = "test_tmp_cli_out.csv";

// Build argv from strings and run parseArgs / runCli.
struct Args {
    std::vector<std::string> store;
    std::vector<const char*> ptrs;
    explicit Args(std::vector<std::string> a) : store(std::move(a)) {
        store.insert(store.begin(), "topic10");
        for (const std::string& s : store) ptrs.push_back(s.c_str());
    }
    int argc() const { return static_cast<int>(ptrs.size()); }
};

static bool parse(std::vector<std::string> a, CliOptions& opt, std::string& err) {
    Args args(std::move(a));
    return parseArgs(args.argc(), args.ptrs.data(), opt, err);
}

static int run(std::vector<std::string> a) {
    Args args(std::move(a));
    std::vector<char*> argv;
    for (const char* p : args.ptrs) argv.push_back(const_cast<char*>(p));
    return runCli(args.argc(), argv.data());
}

static Record make(const char* sbd, int toan, int van) {
    Record r;
    r.sbd = sbd;
    r.name = "X";
    r.province = "01";
    r.score[TOAN] = toan;
    r.score[VAN] = van;
    return r;
}

// ---- order.h ----

static void test_total_score_skips_missing() {
    Record r;                                  // nothing taken
    CHECK(totalScore(r) == 0);
    r.score[TOAN] = 825;
    r.score[GDCD] = 100;
    CHECK(totalScore(r) == 925);
}

static void test_before_order() {
    const Record hi = make("2", 900, 900);     // 1800
    const Record lo = make("1", 500, 500);     // 1000
    CHECK(before(hi, lo) && !before(lo, hi));  // higher total first, whatever the sbd
    const Record a = make("1", 800, 0);        // 800
    const Record b = make("2", 800, NO_SCORE); // 800 as well (missing subject adds nothing)
    CHECK(before(a, b) && !before(b, a));      // tie -> smaller sbd first
    CHECK(!before(a, a));                      // never "before itself"
}

static void test_is_sorted_helper() {
    std::vector<Record> v = {make("1", 900, 0), make("2", 800, 0), make("3", 700, 0)};
    CHECK(isSortedByBefore(v.data(), 3));
    CHECK(isSortedByBefore(v.data(), 0));                 // empty is sorted
    std::swap(v[0], v[2]);
    CHECK(!isSortedByBefore(v.data(), 3));
}

// ---- registry ----

static void test_registry_lookup() {
    CHECK(algoCount() >= 1);
    const AlgoEntry* e = findAlgo("std");
    CHECK(e != nullptr && e->fn != nullptr);
    CHECK(findAlgo("no-such-algorithm") == nullptr);
    CHECK(findAlgo("") == nullptr);
}

static void test_registry_every_algorithm_sorts() {
    // Every algorithm on the menu (also the ones B and C add later) must pass this.
    for (int k = 0; k < algoCount(); ++k) {
        const AlgoEntry& e = algoTable()[k];
        std::vector<Record> v = {make("5", 100, 0), make("3", 900, 0), make("4", 900, 0),
                                 make("1", 500, 0), make("2", 500, 0), make("6", 0, 0)};
        e.fn(v.data(), static_cast<int>(v.size()));
        CHECK(isSortedByBefore(v.data(), static_cast<int>(v.size())));
        CHECK(v[0].sbd == "3" && v[1].sbd == "4");          // tie on 900 -> sbd order

        std::vector<Record> empty;
        e.fn(empty.data(), 0);                              // n = 0 must not crash
        std::vector<Record> one = {make("1", 100, 0)};
        e.fn(one.data(), 1);
        CHECK(one[0].sbd == "1");
    }
}

// ---- parseArgs ----

static void test_parse_ok() {
    CliOptions o;
    std::string err;
    CHECK(parse({"--algo", "std", "--input", "a.csv", "--output", "b.csv"}, o, err));
    CHECK(o.algo == "std" && o.input == "a.csv" && o.output == "b.csv");
    CHECK(!o.benchmark && o.runs == 5);
}

static void test_parse_benchmark() {
    CliOptions o;
    std::string err;
    CHECK(parse({"--algo", "std", "--input", "a.csv", "--benchmark", "--runs", "7"}, o, err));
    CHECK(o.benchmark && o.runs == 7 && o.output.empty());
}

static void test_parse_missing_things() {
    CliOptions o;
    std::string err;
    CHECK(!parse({"--input", "a.csv", "--output", "b.csv"}, o, err));               // no --algo
    CHECK(!parse({"--algo", "std", "--output", "b.csv"}, o, err));                  // no --input
    CHECK(!parse({"--algo", "std", "--input", "a.csv"}, o, err));                   // no output, no benchmark
    CHECK(!parse({"--algo", "std", "--input"}, o, err));                            // value missing
    CHECK(!err.empty());
}

static void test_parse_bad_values() {
    CliOptions o;
    std::string err;
    CHECK(!parse({"--algo", "std", "--input", "a", "--benchmark", "--runs", "abc"}, o, err));
    CHECK(!parse({"--algo", "std", "--input", "a", "--benchmark", "--runs", "0"}, o, err));
    CHECK(!parse({"--algo", "std", "--input", "a", "--benchmark", "--runs", "1001"}, o, err));
    CHECK(!parse({"--algo", "std", "--input", "a", "--benchmark", "--runs", "-3"}, o, err));
    CHECK(!parse({"--bogus"}, o, err));
    CHECK(!parse({"stray"}, o, err));
}

static void test_parse_help_and_list() {
    CliOptions o;
    std::string err;
    CHECK(parse({"--help"}, o, err) && o.help);
    CHECK(parse({"--list"}, o, err) && o.list);
    CHECK(parse({}, o, err) == false);                      // nothing at all is a usage error
}

// ---- runCli end to end ----

static void test_run_sorts_file() {
    std::vector<Record> in = {make("00000003", 500, 0), make("00000001", 900, 0),
                              make("00000004", 900, 0), make("00000002", 100, 0)};
    std::string err;
    CHECK(writeCSV(IN_FILE, in, &err));
    CHECK(run({"--algo", "std", "--input", IN_FILE, "--output", OUT_FILE}) == 0);

    ReadResult res = readCSV(OUT_FILE);
    CHECK(res.ok && res.records.size() == 4);
    if (res.records.size() == 4) {
        CHECK(res.records[0].sbd == "00000001");
        CHECK(res.records[1].sbd == "00000004");
        CHECK(res.records[2].sbd == "00000003");
        CHECK(res.records[3].sbd == "00000002");
    }
    std::remove(IN_FILE);
    std::remove(OUT_FILE);
}

static void test_run_benchmark_and_errors() {
    std::vector<Record> in = {make("00000001", 900, 0), make("00000002", 100, 0)};
    std::string err;
    CHECK(writeCSV(IN_FILE, in, &err));
    CHECK(run({"--algo", "std", "--input", IN_FILE, "--benchmark", "--runs", "3"}) == 0);
    CHECK(run({"--algo", "nope", "--input", IN_FILE, "--benchmark"}) == 2);          // unknown algo
    CHECK(run({"--algo", "std", "--input", "missing_file.csv", "--benchmark"}) == 1); // cannot read
    CHECK(run({"--algo", "std"}) == 2);                                              // usage error
    CHECK(run({"--list"}) == 0);
    CHECK(run({"--help"}) == 0);
    std::remove(IN_FILE);
}

int main() {
    struct T { const char* name; void (*fn)(); };
    const T tests[] = {
        {"totalScore skips missing subjects", test_total_score_skips_missing},
        {"before() order and tie-break", test_before_order},
        {"isSortedByBefore helper", test_is_sorted_helper},
        {"registry lookup", test_registry_lookup},
        {"every registered algorithm sorts correctly", test_registry_every_algorithm_sorts},
        {"parseArgs ok", test_parse_ok},
        {"parseArgs benchmark", test_parse_benchmark},
        {"parseArgs missing things", test_parse_missing_things},
        {"parseArgs bad values", test_parse_bad_values},
        {"parseArgs help and list", test_parse_help_and_list},
        {"runCli sorts a file", test_run_sorts_file},
        {"runCli benchmark and error codes", test_run_benchmark_and_errors},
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
