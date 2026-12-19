// admission.cpp - blocks, admission score and cut-off score. Owner: A.

#include "admission.h"

namespace {

// The blocks the system knows. To add one, add ONE line (3 subjects from the Subject enum).
const Block BLOCKS[] = {
    {"A00", {TOAN, LY, HOA}},
    {"A01", {TOAN, LY, NGOAI_NGU}},
    {"B00", {TOAN, HOA, SINH}},
    {"C00", {VAN, SU, DIA}},
    {"D01", {TOAN, VAN, NGOAI_NGU}},
};

// Time O(1), Space O(1).
char toUpper(char c) { return (c >= 'a' && c <= 'z') ? static_cast<char>(c - 'a' + 'A') : c; }

// Time O(len), Space O(1). `upper` must already be written in capitals.
bool equalsIgnoreCase(const std::string& text, const char* upper) {
    std::size_t i = 0;
    for (; i < text.size(); ++i) {
        if (upper[i] == '\0' || toUpper(text[i]) != upper[i]) return false;
    }
    return upper[i] == '\0';
}

}  // namespace

// Time O(1), Space O(1).
int blockCount() { return static_cast<int>(sizeof(BLOCKS) / sizeof(BLOCKS[0])); }

// Time O(1), Space O(1).
const Block* blockTable() { return BLOCKS; }

// Time O(b * len) for b blocks (b is tiny), Space O(1).
const Block* findBlock(const std::string& name) {
    for (int i = 0; i < blockCount(); ++i)
        if (equalsIgnoreCase(name, BLOCKS[i].name)) return &BLOCKS[i];
    return nullptr;
}

// Time O(1), Space O(1).
bool hasBlock(const Record& r, const Block& block) {
    for (int i = 0; i < 3; ++i)
        if (r.score[block.subject[i]] == NO_SCORE) return false;
    return true;
}

// Time O(1), Space O(1).
int admissionScore(const Record& r, const Block& block) {
    int sum = r.priority_pts;
    for (int i = 0; i < 3; ++i) {
        const int s = r.score[block.subject[i]];
        if (s == NO_SCORE) return NO_SCORE;     // one subject missing: no score for this block
        sum += s;
    }
    return sum;
}

// Time O(n), Space O(k) for k eligible candidates.
std::vector<int> filterByBlock(const std::vector<Record>& records, const Block& block) {
    std::vector<int> indexes;
    for (std::size_t i = 0; i < records.size(); ++i)
        if (hasBlock(records[i], block)) indexes.push_back(static_cast<int>(i));
    return indexes;
}

// Time O(n + K) with K = MAX_ADMISSION_SCORE + 1 = 4001 (a constant), so O(n). Space O(K) = O(1).
// IDEA: scores are integers 0..4000, so instead of sorting n candidates we COUNT how many
// candidates have each score (a counting array), then walk from the highest score downwards
// adding the counts until we have reached the quota. The score where we stop is the cut-off.
CutoffResult findCutoff(const std::vector<Record>& records, const Block& block, int quota) {
    CutoffResult res;
    res.quota = quota;
    if (quota < 1) return res;

    std::vector<int> count(MAX_ADMISSION_SCORE + 1, 0);   // count[s] = how many candidates have score s
    for (const Record& r : records) {
        const int s = admissionScore(r, block);
        if (s < 0 || s > MAX_ADMISSION_SCORE) continue;   // not eligible (NO_SCORE) or out of range
        ++count[s];
        ++res.eligible;
    }
    if (res.eligible == 0) return res;

    int cumulative = 0;          // how many eligible candidates have score >= s
    int lowest = NO_SCORE;       // the lowest score that anybody has seen so far
    for (int s = MAX_ADMISSION_SCORE; s >= 0; --s) {
        if (count[s] == 0) continue;
        cumulative += count[s];
        lowest = s;
        if (cumulative >= quota) break;                   // quota reached (the whole tie at s is included)
    }
    res.valid = true;
    res.cutoff = lowest;
    res.admitted = cumulative;
    res.quotaFilled = (cumulative >= quota);
    return res;
}