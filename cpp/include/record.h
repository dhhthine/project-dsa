// record.h - one candidate of the national exam (one CSV row).
// Format spec: docs/DATA_FORMAT.md   |   Dinh dang: docs/DATA_FORMAT.md
//
// DESIGN DECISION / QUYET DINH THIET KE
//   All scores are stored as INTEGERS IN HUNDREDTHS of a point: 8.25 -> 825, 7.0 -> 700.
//   (Diem luu duoi dang so nguyen theo phan tram diem: 8.25 -> 825.)
//   Why: scores move in 0.25 steps, so integers are exact (no 0.1 + 0.2 float problems),
//   ties compare exactly, and Radix sort can use the value directly (README: "scale x100").
//   A subject the candidate did not take is NO_SCORE (-1), which is NOT the same as 0 points.
#pragma once

#include <string>

constexpr int NO_SCORE = -1;          // empty CSV cell = candidate did not take this subject
constexpr int MAX_SCORE = 1000;       // 10.00 points, upper bound used for validation

// Column order of the 9 subject scores in the CSV (and index into Record::score).
enum Subject {
    TOAN = 0, VAN, NGOAI_NGU, LY, HOA, SINH, SU, DIA, GDCD,
    NUM_SUBJECTS
};

inline constexpr const char* const SUBJECT_NAMES[NUM_SUBJECTS] = {
    "toan", "van", "ngoai_ngu", "ly", "hoa", "sinh", "su", "dia", "gdcd"
};

struct Record {
    std::string sbd;        // candidate ID, kept as TEXT so leading zeros survive ("01000001")
    std::string name;
    std::string province;   // province code as text ("01")
    int score[NUM_SUBJECTS];// hundredths of a point, or NO_SCORE
    int priority_pts;       // priority points in hundredths (empty cell -> 0)

    Record() : priority_pts(0) {
        for (int i = 0; i < NUM_SUBJECTS; ++i) score[i] = NO_SCORE;
    }

    bool hasScore(int subject) const { return score[subject] != NO_SCORE; }
};