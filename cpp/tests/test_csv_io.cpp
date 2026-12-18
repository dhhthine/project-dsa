// test_csv_io.cpp - automated tests for record.h / csv_io.h (no external framework).
// Build + run: see README section 11 (CMake target test_csv_io) or
//   g++ -std=c++17 -O2 -Wall -Iinclude tests/test_csv_io.cpp src/csv_io.cpp -o test_csv_io

#include <cstdio>
#include <fstream>
#include <string>

#include "csv_io.h"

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

static const char* TMP = "test_tmp_csv_io.csv";  // relative path, removed after each test

static void writeRaw(const std::string& content) {
    std::ofstream out(TMP, std::ios::binary);
    out << content;
}

static const std::string HDR = std::string(CSV_HEADER) + "\n";

// ---- parseHundredths / formatHundredths ----

static void test_parse_numbers() {
    int v = -7;
    CHECK(parseHundredths("8.25", v) && v == 825);
    CHECK(parseHundredths("7", v) && v == 700);
    CHECK(parseHundredths("9.2", v) && v == 920);
    CHECK(parseHundredths("0", v) && v == 0);          // 0 points is a real score
    CHECK(parseHundredths("10", v) && v == 1000);
    CHECK(parseHundredths(" 0.05 ", v) && v == 5);     // spaces around are ignored
}

static void test_parse_rejects_bad_numbers() {
    int v = 0;
    CHECK(!parseHundredths("", v));
    CHECK(!parseHundredths("abc", v));
    CHECK(!parseHundredths("-1", v));
    CHECK(!parseHundredths("8.255", v));   // more than 2 decimals
    CHECK(!parseHundredths("8.", v));
    CHECK(!parseHundredths(".", v));
    CHECK(!parseHundredths("1.2.3", v));
    CHECK(!parseHundredths("8,25", v));
    CHECK(!parseHundredths("99999999999999999999", v));  // no overflow, just rejected
}

static void test_format_numbers() {
    CHECK(formatHundredths(825) == "8.25");
    CHECK(formatHundredths(700) == "7.0");
    CHECK(formatHundredths(920) == "9.2");
    CHECK(formatHundredths(1000) == "10.0");
    CHECK(formatHundredths(5) == "0.05");
    CHECK(formatHundredths(0) == "0.0");
    CHECK(formatHundredths(NO_SCORE) == "");
}

// ---- parseRecordLine ----

static void test_parse_sample_row() {
    // Row copied from README section 5.
    Record r;
    std::string err;
    CHECK(parseRecordLine("01000001,Nguyen Van A,01,8.25,7.0,9.2,7.5,8.0,,,,,0.25", r, err));
    CHECK(r.sbd == "01000001");                        // leading zeros kept
    CHECK(r.name == "Nguyen Van A");
    CHECK(r.province == "01");
    CHECK(r.score[TOAN] == 825 && r.score[VAN] == 700 && r.score[NGOAI_NGU] == 920);
    CHECK(r.score[LY] == 750 && r.score[HOA] == 800);
    CHECK(r.priority_pts == 25);
}

static void test_empty_score_is_not_zero() {
    Record r;
    std::string err;
    CHECK(parseRecordLine("1,A,01,8.0,0,,,,,,,,", r, err));
    CHECK(r.hasScore(TOAN));
    CHECK(r.hasScore(VAN) && r.score[VAN] == 0);       // explicit 0 stays 0
    CHECK(!r.hasScore(NGOAI_NGU) && r.score[NGOAI_NGU] == NO_SCORE);
    CHECK(!r.hasScore(GDCD));
    CHECK(r.priority_pts == 0);                        // empty priority -> 0
}

static void test_wrong_field_count() {
    Record r;
    std::string err;
    CHECK(!parseRecordLine("1,A,01,8.0", r, err));
    CHECK(!err.empty());
    CHECK(!parseRecordLine("1,A,01,8.0,7.0,,,,,,,,0.25,extra", r, err));
}

static void test_bad_values_in_row() {
    Record r;
    std::string err;
    CHECK(!parseRecordLine("1,A,01,abc,,,,,,,,,", r, err));          // not a number
    CHECK(!parseRecordLine("1,A,01,10.5,,,,,,,,,", r, err));         // above 10
    CHECK(!parseRecordLine("1,A,01,-3,,,,,,,,,", r, err));           // negative
    CHECK(!parseRecordLine("1,A,01,8.0,,,,,,,,,xyz", r, err));       // bad priority
    CHECK(!parseRecordLine(",A,01,8.0,,,,,,,,,", r, err));           // empty sbd
}

// ---- readCSV ----

static void test_read_skips_bad_lines() {
    writeRaw(HDR +
             "1,A,01,8.0,,,,,,,,,\n"
             "this is garbage\n"
             "2,B,01,7.5,,,,,,,,,0.25\n"
             "3,C,01,xx,,,,,,,,,\n");
    ReadResult res = readCSV(TMP);
    CHECK(res.ok);
    CHECK(res.records.size() == 2);
    CHECK(res.dataLines == 4 && res.badLines == 2);
    CHECK(res.errors.size() == 2 && res.errors[0].line == 3 && res.errors[1].line == 5);
    CHECK(res.records[1].sbd == "2");
    std::remove(TMP);
}

static void test_read_crlf_blank_lines_and_bom() {
    writeRaw(std::string("\xEF\xBB\xBF") + CSV_HEADER + "\r\n" +
             "1,A,01,8.0,,,,,,,,,\r\n" +
             "\r\n" +
             "2,B,01,9.0,,,,,,,,,\r\n" +
             "\r\n");
    ReadResult res = readCSV(TMP);
    CHECK(res.ok);
    CHECK(res.records.size() == 2 && res.badLines == 0);
    CHECK(res.records[0].score[TOAN] == 800);
    std::remove(TMP);
}

static void test_read_header_only_and_empty_file() {
    writeRaw(HDR);
    ReadResult a = readCSV(TMP);
    CHECK(a.ok && a.records.empty() && a.dataLines == 0);

    writeRaw("");
    ReadResult b = readCSV(TMP);
    CHECK(!b.ok && !b.fatal.empty());
    std::remove(TMP);
}

static void test_read_missing_file_and_wrong_header() {
    ReadResult a = readCSV("this_file_does_not_exist.csv");
    CHECK(!a.ok && !a.fatal.empty());

    writeRaw("id,name,score\n1,A,5\n");
    ReadResult b = readCSV(TMP);
    CHECK(!b.ok);
    std::remove(TMP);
}

// ---- writeCSV ----

static void test_write_read_round_trip() {
    std::vector<Record> in;
    Record a;
    a.sbd = "01000001"; a.name = "Nguyen Van A"; a.province = "01";
    a.score[TOAN] = 825; a.score[VAN] = 700; a.score[NGOAI_NGU] = 920; a.priority_pts = 25;
    Record b;
    b.sbd = "79000002"; b.name = "Tran Thi B"; b.province = "79";
    b.score[TOAN] = 0; b.score[SU] = 1000;             // 0 and 10.0 are both legal
    in.push_back(a);
    in.push_back(b);

    std::string err;
    CHECK(writeCSV(TMP, in, &err));
    ReadResult res = readCSV(TMP);
    CHECK(res.ok && res.badLines == 0 && res.records.size() == 2);
    for (std::size_t i = 0; i < in.size() && i < res.records.size(); ++i) {
        CHECK(res.records[i].sbd == in[i].sbd);
        CHECK(res.records[i].name == in[i].name);
        CHECK(res.records[i].province == in[i].province);
        CHECK(res.records[i].priority_pts == in[i].priority_pts);
        for (int s = 0; s < NUM_SUBJECTS; ++s) CHECK(res.records[i].score[s] == in[i].score[s]);
    }
    std::remove(TMP);
}

static void test_write_matches_readme_sample() {
    // The README example row must be reproduced character by character.
    Record r;
    std::string err;
    const std::string row = "01000001,Nguyen Van A,01,8.25,7.0,9.2,7.5,8.0,,,,,0.25";
    CHECK(parseRecordLine(row, r, err));
    std::vector<Record> v(1, r);
    CHECK(writeCSV(TMP, v, &err));
    std::ifstream in(TMP, std::ios::binary);
    std::string header, line;
    std::getline(in, header);
    std::getline(in, line);
    CHECK(header == CSV_HEADER);
    CHECK(line == row);
    in.close();
    std::remove(TMP);
}

static void test_write_rejects_comma_in_name() {
    Record r;
    r.sbd = "1"; r.name = "Nguyen, Van A"; r.province = "01";
    std::vector<Record> v(1, r);
    std::string err;
    CHECK(!writeCSV(TMP, v, &err));
    CHECK(!err.empty());
    std::remove(TMP);
}

static void test_write_empty_list() {
    std::vector<Record> none;
    std::string err;
    CHECK(writeCSV(TMP, none, &err));
    ReadResult res = readCSV(TMP);
    CHECK(res.ok && res.records.empty());
    std::remove(TMP);
}

int main() {
    struct T { const char* name; void (*fn)(); };
    const T tests[] = {
        {"parse numbers", test_parse_numbers},
        {"parse rejects bad numbers", test_parse_rejects_bad_numbers},
        {"format numbers", test_format_numbers},
        {"parse README sample row", test_parse_sample_row},
        {"empty score is not zero", test_empty_score_is_not_zero},
        {"wrong field count", test_wrong_field_count},
        {"bad values in row", test_bad_values_in_row},
        {"read skips bad lines", test_read_skips_bad_lines},
        {"read CRLF, blank lines, BOM", test_read_crlf_blank_lines_and_bom},
        {"read header-only / empty file", test_read_header_only_and_empty_file},
        {"read missing file / wrong header", test_read_missing_file_and_wrong_header},
        {"write-read round trip", test_write_read_round_trip},
        {"write reproduces README sample", test_write_matches_readme_sample},
        {"write rejects comma in name", test_write_rejects_comma_in_name},
        {"write empty list", test_write_empty_list},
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