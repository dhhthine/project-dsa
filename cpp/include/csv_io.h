// csv_io.h - read / write the exam CSV (spec: docs/DATA_FORMAT.md).
// Doc / ghi file CSV diem thi (dac ta: docs/DATA_FORMAT.md).
#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "record.h"

// Exact header line every file must start with.
extern const char* const CSV_HEADER;

// How many malformed-line messages readCSV keeps (the count is always exact).
constexpr std::size_t MAX_ERRORS_KEPT = 100;

struct LineError {
    std::size_t line;       // 1-based line number in the file (header = line 1)
    std::string reason;
};

struct ReadResult {
    bool ok = false;                 // false = file unusable (cannot open / empty / wrong header)
    std::string fatal;               // reason when ok == false
    std::vector<Record> records;     // only the valid rows
    std::size_t dataLines = 0;       // non-blank lines after the header
    std::size_t badLines = 0;        // how many of them were rejected
    std::vector<LineError> errors;   // first MAX_ERRORS_KEPT rejected lines
};

// "8.25" -> 825, "7" -> 700, "9.2" -> 920. Returns false for anything that is not a
// non-negative decimal with at most 2 fractional digits. Does not check the 0..10 range.
bool parseHundredths(const std::string& text, int& out);

// 825 -> "8.25", 700 -> "7.0", 920 -> "9.2", NO_SCORE -> "" (empty cell).
std::string formatHundredths(int hundredths);

// Parse ONE data line into rec. On failure returns false and fills err (rec is unspecified).
bool parseRecordLine(const std::string& line, Record& rec, std::string& err);

// Read a whole file. Malformed rows are skipped and reported, never fatal.
ReadResult readCSV(const std::string& path);

// Write header + all records. Returns false (and fills *error if given) when a text field
// contains ',' or a line break (this simple format has no quoting) or the file cannot be written.
bool writeCSV(const std::string& path, const std::vector<Record>& records,
              std::string* error = nullptr);