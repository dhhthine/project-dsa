// test_hash_table.cpp - tests for hash_table.h (no external framework).
//   g++ -std=c++17 -O2 -Wall -Iinclude tests/test_hash_table.cpp src/hash_table.cpp -o test_hash_table

#include <cstdio>
#include <string>
#include <vector>

#include "hash_table.h"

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

// "01000001", "01000002", ... : 8 digits like a real sbd.
static std::string sbdOf(int i) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%08d", 1000000 + i);
    return buf;
}

static void test_empty_table() {
    HashTable t;
    CHECK(t.size() == 0);
    CHECK(t.find("01000001") == nullptr);
    CHECK(t.loadFactor() == 0.0);
    CHECK(t.longestChain() == 0);
}

static void test_insert_then_find() {
    HashTable t;
    CHECK(t.insert("01000123", 7));
    const int* v = t.find("01000123");
    CHECK(v != nullptr && *v == 7);
    CHECK(t.size() == 1);
    CHECK(t.find("01000124") == nullptr);
}

static void test_duplicate_key_keeps_first_value() {
    HashTable t;
    CHECK(t.insert("A", 1));
    CHECK(!t.insert("A", 2));                         // refused
    CHECK(t.size() == 1);
    CHECK(*t.find("A") == 1);                         // value unchanged
}

static void test_leading_zeros_are_part_of_the_key() {
    HashTable t;
    CHECK(t.insert("01", 1));
    CHECK(t.insert("1", 2));
    CHECK(t.insert("001", 3));
    CHECK(*t.find("01") == 1 && *t.find("1") == 2 && *t.find("001") == 3);
}

static void test_empty_string_key() {
    HashTable t;
    CHECK(t.insert("", 5));
    CHECK(t.find("") != nullptr && *t.find("") == 5);
}

static void test_many_keys_all_found_after_growth() {
    HashTable t(4);                                   // tiny start: forces many rehashes
    const int n = 20000;
    for (int i = 0; i < n; ++i) CHECK(t.insert(sbdOf(i), i));
    CHECK(t.size() == static_cast<std::size_t>(n));
    bool allFound = true;
    for (int i = 0; i < n; ++i) {
        const int* v = t.find(sbdOf(i));
        if (v == nullptr || *v != i) allFound = false;
    }
    CHECK(allFound);
    bool noneInvented = true;
    for (int i = n; i < n + 2000; ++i)
        if (t.find(sbdOf(i)) != nullptr) noneInvented = false;
    CHECK(noneInvented);
}

static void test_table_grows_and_stays_under_max_load() {
    HashTable t(2, 0.75);
    const std::size_t startBuckets = t.bucketCount();
    bool alwaysUnder = true;
    for (int i = 0; i < 5000; ++i) {
        t.insert(sbdOf(i), i);
        if (t.loadFactor() > 0.75) alwaysUnder = false;
    }
    CHECK(alwaysUnder);
    CHECK(t.bucketCount() > startBuckets);
}
static void test_small_max_load_is_respected() {
    HashTable t(1, 0.1);                              // tiny threshold: one doubling is not enough
    bool alwaysUnder = true;
    for (int i = 0; i < 2000; ++i) {
        t.insert(sbdOf(i), i);
        if (t.loadFactor() > 0.1) alwaysUnder = false;
    }
    CHECK(alwaysUnder);
    CHECK(*t.find(sbdOf(1999)) == 1999);
}
static void test_load_factor_value() {
    HashTable t(8, 10.0);                             // never grows
    for (int i = 0; i < 4; ++i) t.insert(sbdOf(i), i);
    CHECK(t.bucketCount() == 8);
    CHECK(t.loadFactor() == 0.5);                     // 4 keys / 8 buckets
}

static void test_all_keys_in_one_chain() {
    HashTable t(1, 1000.0);                           // 1 bucket and never grows: everything collides
    for (int i = 0; i < 50; ++i) CHECK(t.insert(sbdOf(i), i));
    CHECK(t.bucketCount() == 1);
    CHECK(t.longestChain() == 50);
    bool allFound = true;
    for (int i = 0; i < 50; ++i) {
        const int* v = t.find(sbdOf(i));
        if (v == nullptr || *v != i) allFound = false;
    }
    CHECK(allFound);
    CHECK(t.find("not-there") == nullptr);            // walks the whole chain and says no
}

static void test_chain_lengths_add_up() {
    HashTable t(8, 1000.0);
    for (int i = 0; i < 100; ++i) t.insert(sbdOf(i), i);
    const std::vector<int> lens = t.chainLengths();
    CHECK(lens.size() == t.bucketCount());
    int total = 0, longest = 0;
    for (int len : lens) {
        total += len;
        if (len > longest) longest = len;
    }
    CHECK(total == 100);
    CHECK(static_cast<std::size_t>(longest) == t.longestChain());
}

static void test_bad_constructor_arguments() {
    HashTable zero(0, -1.0);                          // 0 buckets and a negative load: fixed silently
    CHECK(zero.bucketCount() >= 1);
    for (int i = 0; i < 100; ++i) zero.insert(sbdOf(i), i);
    CHECK(zero.size() == 100);
    CHECK(*zero.find(sbdOf(42)) == 42);
}

static void test_reserve_avoids_repeated_growth() {
    HashTable t(4);
    t.reserve(10000);
    const std::size_t afterReserve = t.bucketCount();
    for (int i = 0; i < 10000; ++i) t.insert(sbdOf(i), i);
    CHECK(t.bucketCount() == afterReserve);           // no further rehash was needed
    CHECK(t.loadFactor() <= 0.75);
    HashTable big(1000);
    big.reserve(10);                                  // smaller than what it has: must do nothing
    CHECK(big.bucketCount() == 1000);
}

static void test_chains_stay_short_with_a_good_hash() {
    HashTable t;
    for (int p = 1; p <= 30; ++p)                     // sbd = 2-digit province + 6-digit number
        for (int i = 1; i <= 3000; ++i) {
            char buf[32];
            std::snprintf(buf, sizeof buf, "%02d%06d", p, i);
            t.insert(buf, p * 10000 + i);
        }
    CHECK(t.size() == 90000);
    CHECK(t.loadFactor() <= 0.75);
    CHECK(t.longestChain() <= 20);                    // with 0.75 keys per bucket on average, 20 would be terrible
}

static void test_build_sbd_index() {
    std::vector<Record> v(4);
    v[0].sbd = "01000001";
    v[1].sbd = "01000002";
    v[2].sbd = "01000001";                            // duplicate of record 0
    v[3].sbd = "01000003";
    HashTable t;
    const std::size_t dup = buildSbdIndex(v, t);
    CHECK(dup == 1);
    CHECK(t.size() == 3);
    CHECK(*t.find("01000001") == 0);                  // the FIRST one wins
    CHECK(*t.find("01000002") == 1);
    CHECK(*t.find("01000003") == 3);
    CHECK(t.find("99999999") == nullptr);
}

static void test_build_sbd_index_empty() {
    HashTable t;
    CHECK(buildSbdIndex(std::vector<Record>(), t) == 0);
    CHECK(t.size() == 0);
}

int main() {
    struct T { const char* name; void (*fn)(); };
    const T tests[] = {
        {"empty table", test_empty_table},
        {"insert then find", test_insert_then_find},
        {"duplicate key keeps the first value", test_duplicate_key_keeps_first_value},
        {"leading zeros are part of the key", test_leading_zeros_are_part_of_the_key},
        {"empty string key", test_empty_string_key},
        {"20000 keys all found after growth", test_many_keys_all_found_after_growth},
        {"grows and stays under max load", test_table_grows_and_stays_under_max_load},
        {"small max load is respected", test_small_max_load_is_respected},
        {"load factor value", test_load_factor_value},
        {"all keys in one chain", test_all_keys_in_one_chain},
        {"chain lengths add up", test_chain_lengths_add_up},
        {"bad constructor arguments", test_bad_constructor_arguments},
        {"reserve avoids repeated growth", test_reserve_avoids_repeated_growth},
        {"chains stay short with a good hash", test_chains_stay_short_with_a_good_hash},
        {"buildSbdIndex keeps the first duplicate", test_build_sbd_index},
        {"buildSbdIndex on an empty list", test_build_sbd_index_empty},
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
