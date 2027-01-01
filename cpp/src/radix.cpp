// radix.cpp - LSD radix sort. Owner: A.
//
// DESIGN: we do not move the big Record objects at every pass. We sort a small array of INDEXES
// (`order`) and move every Record only ONCE at the very end. k = 256 and d are explained in radix.h.

#include "radix.h"

#include <cstdint>
#include <utility>
#include <vector>

#include "order.h"

namespace {

constexpr int RADIX = 256;                                      // k: values of one digit (one byte)
constexpr int MAX_TOTAL_SCORE = NUM_SUBJECTS * MAX_SCORE;       // 9000: highest possible totalScore

// One pass = a STABLE counting sort. digit[j] (0..255) is the digit of the element in[j].
// Writes the elements of `in` into `out`, grouped by digit, keeping the old order inside a group.
// Returns false (and leaves `out` untouched) when every element has the same digit: nothing to move.
// Time O(n + k) with k = 256, Space O(k) (the counters; `out` is given by the caller).
bool countingPass(const std::vector<int>& in, std::vector<int>& out,
                  const std::vector<unsigned char>& digit) {
    int start[RADIX + 1] = {0};
    for (std::size_t j = 0; j < in.size(); ++j) ++start[digit[j] + 1];   // how many elements per digit
    if (start[digit[0] + 1] == static_cast<int>(in.size())) return false; // all in one group: skip the pass
    for (int d = 0; d < RADIX; ++d) start[d + 1] += start[d];            // start[d] = first position of digit d
    for (std::size_t j = 0; j < in.size(); ++j) out[start[digit[j]]++] = in[j];
    return true;
}

// Passes over the sbd characters, from the LAST character to the first.
// A character past the end of a shorter sbd counts as 0, so a shorter sbd comes before a longer one
// that starts with it (the same rule as std::string comparison).
// Time O(d * (n + k)) with d = longest sbd, Space O(n + k).
void passesBySbd(const Record* a, std::vector<int>& order, std::vector<int>& tmp) {
    const std::size_t n = order.size();
    std::size_t longest = 0;
    for (std::size_t i = 0; i < n; ++i)
                if (a[order[i]].sbd.size() > longest) longest = a[order[i]].sbd.size();
    std::vector<unsigned char> digit(n);
    for (std::size_t pos = longest; pos-- > 0;) {
        for (std::size_t j = 0; j < n; ++j) {
            const std::string& s = a[order[j]].sbd;
            digit[j] = pos < s.size() ? static_cast<unsigned char>(s[pos]) : 0;
        }
        if (countingPass(order, tmp, digit)) order.swap(tmp);
    }
}

// Two passes over the score key. key = 9000 - total, so a SMALL key means a HIGH score:
// sorting the key ascending gives the total score descending.
// Time O(2 * (n + k)) = O(n), Space O(n + k).
void passesByTotalScoreDesc(const Record* a, std::vector<int>& order, std::vector<int>& tmp) {
    const std::size_t n = order.size();
    std::vector<std::uint32_t> key(n);                           // key[i] belongs to record i
    for (std::size_t i = 0; i < n; ++i) {
        int total = totalScore(a[i]);
        if (total > MAX_TOTAL_SCORE) total = MAX_TOTAL_SCORE;    // only for data that broke the 0..10 rule
        key[i] = static_cast<std::uint32_t>(MAX_TOTAL_SCORE - total);
    }
    std::vector<unsigned char> digit(n);
    for (int shift = 0; shift <= 8; shift += 8) {                // low byte first, then high byte
        for (std::size_t j = 0; j < n; ++j)
            digit[j] = static_cast<unsigned char>((key[order[j]] >> shift) & 0xFF);
        if (countingPass(order, tmp, digit)) order.swap(tmp);
    }
}

// Put the records in the order given by `order` (order[j] = index of the record that goes to place j).
// Every Record is moved twice in total, not once per pass. Time O(n), Space O(n) records.
void applyOrder(Record* a, int n, const std::vector<int>& order) {
    std::vector<Record> sorted;
    sorted.reserve(n);
    for (int j = 0; j < n; ++j) sorted.push_back(std::move(a[order[j]]));
    for (int j = 0; j < n; ++j) a[j] = std::move(sorted[j]);
}

std::vector<int> identityOrder(int n) {
    std::vector<int> order(n);
    for (int i = 0; i < n; ++i) order[i] = i;
    return order;
}

}  // namespace

// Time O(d * (n + k)), d = longest sbd, k = 256; Space O(n + k).
void radixSortBySbd(Record* a, int n) {
    if (n < 2) return;
    std::vector<int> order = identityOrder(n), tmp(n);
    passesBySbd(a, order, tmp);
    applyOrder(a, n, order);
}

// Time O(2 * (n + k)) = O(n), Space O(n + k).
void radixSortByTotalScoreDesc(Record* a, int n) {
    if (n < 2) return;
    std::vector<int> order = identityOrder(n), tmp(n);
    passesByTotalScoreDesc(a, order, tmp);
    applyOrder(a, n, order);
}

// Time O((L + 2) * (n + k)), L = longest sbd, k = 256; Space O(n + k).
void radixSort(Record* a, int n) {
    if (n < 2) return;
    std::vector<int> order = identityOrder(n), tmp(n);
    passesBySbd(a, order, tmp);              // least important key first ...
    passesByTotalScoreDesc(a, order, tmp);   // ... most important key last
    applyOrder(a, n, order);
}

// Time O((L + 3) * (n + k)), L = longest sbd, k = 256; Space O(n + k).
// Same idea as radixSort, on the positions of the eligible candidates only: sort by sbd first
// (the least important key), then by one number that holds BOTH admission score and Toan.
std::vector<int> radixRankByBlock(const std::vector<Record>& records, const Block& block) {
    std::vector<int> order = filterByBlock(records, block);    // only those who have a score for the block
    const std::size_t n = order.size();
    if (n < 2) return order;

    std::vector<int> tmp(n);
    passesBySbd(records.data(), order, tmp);

    // key = (4000 - score) * 1002 + (1000 - toan): a SMALL key means a better candidate.
    // toan is -1 (NO_SCORE) .. 1000, so (1000 - toan) is 0 .. 1001 and never reaches the next score.
    // The largest key is about 4.01 million < 256 * 256 * 256, so 3 passes (d = 3) are enough.
    std::vector<std::uint32_t> key(records.size(), 0);
    for (std::size_t j = 0; j < n; ++j) {
        const Record& r = records[order[j]];
        int score = admissionScore(r, block);
        if (score > MAX_ADMISSION_SCORE) score = MAX_ADMISSION_SCORE;   // only for data that broke 0..10
        int toan = r.score[TOAN];
        if (toan > MAX_SCORE) toan = MAX_SCORE;
        key[order[j]] = static_cast<std::uint32_t>((MAX_ADMISSION_SCORE - score) * (MAX_SCORE + 2) +
                                                   (MAX_SCORE - toan));
    }
    std::vector<unsigned char> digit(n);
    for (int shift = 0; shift <= 16; shift += 8) {              // low byte first
        for (std::size_t j = 0; j < n; ++j)
            digit[j] = static_cast<unsigned char>((key[order[j]] >> shift) & 0xFF);
        if (countingPass(order, tmp, digit)) order.swap(tmp);
    }
    return order;
}