// order.h - the ONE ordering every sorting algorithm in this project must produce.
// Thu tu duy nhat ma moi thuat toan sap xep trong du an phai tao ra.
//
// For now the sort key is a placeholder: total of all subjects the candidate took
// (highest first); ties are broken by sbd (smallest first).
// B and C: write your sorts against before() and never against your own comparison;
// then every algorithm gives exactly the same output as the std::sort baseline.
// If A later changes how the key is computed (e.g. admission blocks), only this file changes.
#pragma once

#include "record.h"
#include "admission.h"

// Time O(1) (9 subjects), Space O(1). Sum of the subjects taken, in hundredths; NO_SCORE is skipped.
inline int totalScore(const Record& r) {
    int sum = 0;
    for (int i = 0; i < NUM_SUBJECTS; ++i)
        if (r.score[i] != NO_SCORE) sum += r.score[i];
    return sum;
}

// Time O(1) + one string comparison, Space O(1).
// true when x must come BEFORE y: higher total first, then smaller sbd first.
// (sbd strings have the same length, so text order = numeric order.)
inline bool before(const Record& x, const Record& y) {
    const int tx = totalScore(x), ty = totalScore(y);
    if (tx != ty) return tx > ty;
    return x.sbd < y.sbd;
}

// Time O(n), Space O(1). true when a[0..n-1] is already in the order defined by before().
inline bool isSortedByBefore(const Record* a, int n) {
    for (int i = 1; i < n; ++i)
        if (before(a[i], a[i - 1])) return false;
    return true;
}

// Time: O(1) for fixed-width IDs | Space: O(1)
inline bool beforeAdmission(const Record& x,
                            const Record& y,
                            const Block& block) {

    const int sx = admissionScore(x, block);
    const int sy = admissionScore(y, block);

    if (sx != sy)
        return sx > sy;

    if (x.score[TOAN] != y.score[TOAN])
        return x.score[TOAN] > y.score[TOAN];

    return x.sbd < y.sbd;
}