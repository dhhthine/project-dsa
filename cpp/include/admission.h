// admission.h - admission queries: subject blocks (to hop), admission score, cut-off.
// Truy van xet tuyen: to hop mon, diem xet tuyen, diem chuan.
//
// ADMISSION SCORE = the 3 subjects of the block + priority points (all in hundredths of a point).
// A candidate who did NOT take one of the 3 subjects has no score for that block: NO_SCORE.
// (This is exactly why an empty cell is not the same thing as 0 points.)
//
// This is a FUNCTION of (record, block), not a field of Record: one candidate has a different
// score for every block, and Record is shared by the whole team.
#pragma once

#include <string>
#include <vector>

#include "record.h"

// Highest possible admission score: 3 subjects + priority points, each at most MAX_SCORE.
constexpr int MAX_ADMISSION_SCORE = 4 * MAX_SCORE;

struct Block {
    const char* name;      // "A00", "D01", ...
    int subject[3];        // indexes into Record::score (TOAN, LY, HOA ...)
};

int blockCount();                          // how many blocks are known
const Block* blockTable();                 // first block of the table
// Look a block up by name, ignoring upper/lower case ("a00" works). nullptr when unknown.
const Block* findBlock(const std::string& name);

// true when the candidate took all 3 subjects of the block (a score of 0 still counts as taken).
bool hasBlock(const Record& r, const Block& block);

// 3 subjects + priority points, in hundredths. NO_SCORE when a subject is missing.
// Phu (multi-key sort): use this as the first key, "highest first". NO_SCORE (-1) is lower than
// every real score, so candidates without the block naturally go to the end.
int admissionScore(const Record& r, const Block& block);

// Indexes (into records) of the candidates who can apply to the block, in the original order.
std::vector<int> filterByBlock(const std::vector<Record>& records, const Block& block);

struct CutoffResult {
    bool valid = false;        // false when quota < 1 or nobody is eligible: then nothing below is meaningful
    int quota = 0;
    int eligible = 0;          // candidates who took all 3 subjects of the block
    int cutoff = NO_SCORE;     // the cut-off score, in hundredths
    int admitted = 0;          // eligible candidates with score >= cutoff
    bool quotaFilled = false;  // false when there are fewer eligible candidates than the quota
};

// Cut-off score for a quota.  TIE RULE: everybody whose score EQUALS the cut-off is admitted,
// so admitted can be larger than quota. If quota > eligible, everybody eligible is admitted,
// cutoff = the lowest score and quotaFilled = false.
CutoffResult findCutoff(const std::vector<Record>& records, const Block& block, int quota);