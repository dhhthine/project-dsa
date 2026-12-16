#include "../include/sorts_fast.h"
#include <iostream>

// Time: O(1) for fixed-size test data | Space: O(1)
Record makeRecord(const char* id, const char* name,
                  double score, double math) {
    Record r;

    r.sbd = id;
    r.name = name;
    r.diem_xet_tuyen = score;
    r.toan = math;

    return r;
}

// Time: O(1) | Space: O(1)
int check(bool ok, const char* label) {
    std::cout << (ok ? "PASS " : "FAIL ")
              << label << '\n';

    return ok ? 0 : 1;
}

// Time: O(n log n) per dataset | Space: O(n)
int main() {
    int errors = 0;
    Counters c{};

    // Test 1: Empty array
    mergeSort(nullptr, 0, c);

    errors += check(
        c.comparisons == 0,
        "empty"
    );

    // Test 2: Single element
    Record one = makeRecord("01000001", "An", 24, 7);

    mergeSort(&one, 1, c);

    errors += check(
        one.name == "An" && c.comparisons == 0,
        "single"
    );

    // Test 3: Admission score priority
    Record pair[] = {
        makeRecord("01000001", "An", 24, 10),
        makeRecord("01000002", "Binh", 25, 7)
    };

    mergeSort(pair, 2, c);

    errors += check(
        pair[0].name == "Binh" &&
        pair[1].name == "An",
        "admission score"
    );

    // Test 4: Comparison and swap counters
    errors += check(
        c.comparisons == 1 && c.swaps == 0,
        "counters"
    );

    // Test 5: Multi-key sorting
    Record a[] = {
        makeRecord("01000002", "Z", 25, 8),
        makeRecord("01000001", "Lan", 25, 7),
        makeRecord("01000009", "Minh", 26, 6),
        makeRecord("01000002", "A", 25, 8),
        makeRecord("01000001", "Hoa", 25, 8)
    };

    c = Counters{};

    mergeSort(a, 5, c);

    errors += check(
        a[0].name == "Minh" &&
        a[1].name == "Hoa" &&
        a[4].name == "Lan",
        "three keys"
    );

    // Test 6: Stability
    errors += check(
        a[2].name == "Z" &&
        a[3].name == "A",
        "stability"
    );

    return errors == 0 ? 0 : 1;
}