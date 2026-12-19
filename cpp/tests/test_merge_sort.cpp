#include "../include/sorts_fast.h"
#include <iostream>

// Time: O(1) for fixed-size test data | Space: O(1)
Record makeRecord(const char* id, const char* name,
                  int toan, int ly, int hoa) {
    Record r;

    r.sbd = id;
    r.name = name;
    r.score[TOAN] = toan;
    r.score[LY] = ly;
    r.score[HOA] = hoa;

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

    // Get admission block A00
    const Block* a00 = findBlock("A00");

    if (a00 == nullptr) {
        std::cerr << "Block A00 not found!\n";
        return 1;
    }

    // Test 1: Empty array
    mergeSort(nullptr, 0, c, a00);

    errors += check(
        c.comparisons == 0,
        "empty"
    );

    // Test 2: Single element
    Record one = makeRecord("01000001", "An", 700, 800, 900);

    mergeSort(&one, 1, c, a00);

    errors += check(
        one.name == "An" && c.comparisons == 0,
        "single"
    );

    // Test 3: Admission score priority
    Record pair[] = {
        makeRecord("01000001", "An", 1000, 700, 700),
        makeRecord("01000002", "Binh", 700, 900, 900)
    };

	mergeSort(pair, 2, c, a00);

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
        makeRecord("01000002", "Z", 800, 800, 900),
        makeRecord("01000001", "Lan", 700, 900, 900),
        makeRecord("01000009", "Minh", 600, 1000, 1000),
        makeRecord("01000002", "A", 800, 800, 900),
        makeRecord("01000001", "Hoa", 800, 800, 900)
    };

    c = Counters{};

    mergeSort(a, 5, c, a00);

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

    // Test 7: Already sorted by total score
    Record sorted[] = {
        makeRecord("01000003", "An", 900, 800, 800),
        makeRecord("01000002", "Binh", 800, 800, 800),
        makeRecord("01000001", "Chi", 700, 800, 800)
    };

    c = {};

    mergeSort(sorted, 3, c);

    errors += check(
        sorted[0].name == "An" &&
        sorted[1].name == "Binh" &&
        sorted[2].name == "Chi",
        "already sorted"
    );

    // Test 8: Reverse order
    Record reversed[] = {
        sorted[2],
        sorted[1],
        sorted[0]
    };

    c = {};

    mergeSort(reversed, 3, c);

    errors += check(
        reversed[0].name == "An" &&
        reversed[1].name == "Binh" &&
        reversed[2].name == "Chi",
        "reversed"
    );

    // Test 9: Equal keys must preserve the original order
    Record equal[] = {
        makeRecord("01000001", "Z", 800, 800, 800),
        makeRecord("01000001", "A", 800, 800, 800),
        makeRecord("01000001", "M", 800, 800, 800)
    };

    c = {};

    mergeSort(equal, 3, c, a00);

    errors += check(
        equal[0].name == "Z" &&
        equal[1].name == "A" &&
        equal[2].name == "M",
        "all equal keys - stable"
    );

    return errors == 0 ? 0 : 1;
}