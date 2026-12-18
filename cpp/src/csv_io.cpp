// csv_io.cpp - hand-written CSV reader/writer for the exam data.
// STL is used only for string / vector / file streams (allowed by the assignment).

#include "csv_io.h"

#include <fstream>
#include <utility>

const char* const CSV_HEADER =
    "sbd,name,province,toan,van,ngoai_ngu,ly,hoa,sinh,su,dia,gdcd,priority_pts";

namespace {

constexpr int NUM_FIELDS = 3 + NUM_SUBJECTS + 1;  // sbd,name,province + 9 scores + priority = 13

bool isBlank(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }

// Time O(L), Space O(L) - copy of the text without leading/trailing blanks.
std::string trim(const std::string& s) {
    std::size_t b = 0, e = s.size();
    while (b < e && isBlank(s[b])) ++b;
    while (e > b && isBlank(s[e - 1])) --e;
    return s.substr(b, e - b);
}

// Time O(L), Space O(L) - split on ',' (L = line length). "a,,b" -> {"a","","b"}.
// A line with k commas always gives exactly k+1 fields, so empty cells are kept.
std::vector<std::string> splitComma(const std::string& line) {
    std::vector<std::string> fields;
    std::string cur;
    for (char c : line) {
        if (c == ',') {
            fields.push_back(cur);
            cur.clear();
        } else {
            cur += c;
        }
    }
    fields.push_back(cur);
    return fields;
}

// Time O(1), Space O(1) - true if the text has a character that would break the CSV layout.
bool hasForbiddenChar(const std::string& s) {
    for (char c : s)
        if (c == ',' || c == '\n' || c == '\r') return true;
    return false;
}

}  // namespace

// Time O(L) (one pass over the text), Space O(L).
// Hand-written on purpose: std::stod would give 9.2 as a binary fraction; here 9.2 is exactly 920.
bool parseHundredths(const std::string& text, int& out) {
    const std::string s = trim(text);
    if (s.empty()) return false;

    long long intPart = 0, frac = 0;
    int fracDigits = 0;
    bool seenDot = false, seenDigit = false;

    for (char c : s) {
        if (c >= '0' && c <= '9') {
            seenDigit = true;
            if (!seenDot) {
                intPart = intPart * 10 + (c - '0');
                if (intPart > MAX_SCORE) return false;     // stops overflow on absurd input
            } else {
                if (fracDigits == 2) return false;         // 3rd decimal digit: not allowed
                frac = frac * 10 + (c - '0');
                ++fracDigits;
            }
        } else if (c == '.' && !seenDot) {
            seenDot = true;
        } else {
            return false;                                  // letters, '-', second '.', spaces inside...
        }
    }
    if (!seenDigit) return false;                          // just "." 
    if (seenDot && fracDigits == 0) return false;          // "8." is rejected
    if (fracDigits == 1) frac *= 10;                       // "9.2" -> 20 hundredths

    out = static_cast<int>(intPart * 100 + frac);
    return true;
}

// Time O(1), Space O(1) (output has at most ~7 characters).
std::string formatHundredths(int hundredths) {
    if (hundredths == NO_SCORE) return "";
    std::string s = std::to_string(hundredths / 100) + ".";
    const int f = hundredths % 100;
    if (f == 0) {
        s += '0';                                          // 7.00 -> "7.0"
    } else if (f % 10 == 0) {
        s += static_cast<char>('0' + f / 10);              // 9.20 -> "9.2"
    } else {
        s += static_cast<char>('0' + f / 10);              // 8.25 -> "8.25", 0.05 -> "0.05"
        s += static_cast<char>('0' + f % 10);
    }
    return s;
}

// Time O(L) (split + 10 small parses), Space O(L).
bool parseRecordLine(const std::string& line, Record& rec, std::string& err) {
    const std::vector<std::string> f = splitComma(line);
    if (static_cast<int>(f.size()) != NUM_FIELDS) {
        err = "expected " + std::to_string(NUM_FIELDS) + " fields, got " + std::to_string(f.size());
        return false;
    }

    Record r;                                              // all scores start as NO_SCORE
    r.sbd = trim(f[0]);
    r.name = trim(f[1]);
    r.province = trim(f[2]);
    if (r.sbd.empty()) {
        err = "empty sbd";
        return false;
    }

    for (int i = 0; i < NUM_SUBJECTS; ++i) {
        const std::string cell = trim(f[3 + i]);
        if (cell.empty()) continue;                        // not taken -> stays NO_SCORE
        int v = 0;
        if (!parseHundredths(cell, v)) {
            err = std::string("invalid number in column ") + SUBJECT_NAMES[i] + ": '" + cell + "'";
            return false;
        }
        if (v > MAX_SCORE) {
            err = std::string("score out of range 0..10 in column ") + SUBJECT_NAMES[i] + ": '" + cell + "'";
            return false;
        }
        r.score[i] = v;
    }

    const std::string pri = trim(f[3 + NUM_SUBJECTS]);
    if (!pri.empty()) {
        int v = 0;
        if (!parseHundredths(pri, v)) {
            err = "invalid number in column priority_pts: '" + pri + "'";
            return false;
        }
        if (v > MAX_SCORE) {
            err = "priority_pts out of range 0..10: '" + pri + "'";
            return false;
        }
        r.priority_pts = v;
    }

    rec = std::move(r);
    return true;
}

// Time O(n * L) for n lines of length L (each line is read once), Space O(n) for the records.
ReadResult readCSV(const std::string& path) {
    ReadResult res;
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        res.fatal = "cannot open file: " + path;
        return res;
    }

    std::string line;
    if (!std::getline(in, line)) {
        res.fatal = "file is empty (missing header)";
        return res;
    }
    // Excel sometimes saves a UTF-8 BOM (EF BB BF) in front of the header: drop it.
    if (line.size() >= 3 && static_cast<unsigned char>(line[0]) == 0xEF &&
        static_cast<unsigned char>(line[1]) == 0xBB && static_cast<unsigned char>(line[2]) == 0xBF)
        line.erase(0, 3);
    if (trim(line) != CSV_HEADER) {
        res.fatal = "unexpected header, expected: " + std::string(CSV_HEADER);
        return res;
    }
    res.ok = true;

    std::size_t lineNo = 1;
    while (std::getline(in, line)) {
        ++lineNo;
        if (trim(line).empty()) continue;                  // blank line (e.g. at the end): ignore
        ++res.dataLines;

        Record rec;
        std::string err;
        if (parseRecordLine(line, rec, err)) {
            res.records.push_back(std::move(rec));
        } else {
            ++res.badLines;
            if (res.errors.size() < MAX_ERRORS_KEPT) res.errors.push_back({lineNo, err});
        }
    }
    return res;
}

// Time O(n * L), Space O(L) extra (streams the output; only one line is built at a time).
bool writeCSV(const std::string& path, const std::vector<Record>& records, std::string* error) {
    // Pass 1: refuse to write a file that could not be read back correctly.
    for (std::size_t i = 0; i < records.size(); ++i) {
        const Record& r = records[i];
        if (hasForbiddenChar(r.sbd) || hasForbiddenChar(r.name) || hasForbiddenChar(r.province)) {
            if (error)
                *error = "record #" + std::to_string(i) + " has a comma or line break in a text field";
            return false;
        }
    }

    std::ofstream out(path, std::ios::binary);
    if (!out) {
        if (error) *error = "cannot open file for writing: " + path;
        return false;
    }

    out << CSV_HEADER << '\n';
    std::string line;
    for (const Record& r : records) {
        line.clear();
        line += r.sbd;
        line += ',';
        line += r.name;
        line += ',';
        line += r.province;
        for (int i = 0; i < NUM_SUBJECTS; ++i) {
            line += ',';
            line += formatHundredths(r.score[i]);
        }
        line += ',';
        line += formatHundredths(r.priority_pts);
        line += '\n';
        out << line;
    }
    out.flush();
    if (!out) {
        if (error) *error = "write failed: " + path;
        return false;
    }
    return true;
}