// cli.cpp - command line of the topic10 program.
//
// Where output goes:  stdout = machine-readable results (benchmark CSV lines, --list),
//                     stderr = messages for a human (progress, warnings, errors).
// So Python can read stdout without being confused by the messages.

#include "cli.h"

#include <chrono>
#include <climits>
#include <cmath>
#include <cstdio>
#include <vector>

#include "csv_io.h"
#include "order.h"
#include "registry.h"

namespace {

// Time O(len), Space O(1). "12" -> 12. Accepts only digits, value in 1..maxValue.
bool parsePositiveInt(const char* s, int maxValue, int& out) {
    if (s == nullptr || *s == '\0') return false;
    long long v = 0;
    for (const char* p = s; *p != '\0'; ++p) {
        if (*p < '0' || *p > '9') return false;
        v = v * 10 + (*p - '0');
        if (v > maxValue) return false;
    }
    if (v < 1) return false;
    out = static_cast<int>(v);
    return true;
}

// Time = the time of the algorithm itself (the clock only wraps the call), Space O(1).
double sortAndTimeMs(const AlgoEntry& algo, std::vector<Record>& data) {
    const auto t0 = std::chrono::steady_clock::now();
    algo.fn(data.data(), static_cast<int>(data.size()));
    const auto t1 = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(t1 - t0).count();
}

void printAlgoList(FILE* out) {
    for (int i = 0; i < algoCount(); ++i) {
        const AlgoEntry& e = algoTable()[i];
        std::fprintf(out, "  %-16s [%s] %s\n", e.name, e.owner, e.description);
    }
}

}  // namespace

std::string usageText() {
    return
        "Usage:\n"
        "  topic10 --algo NAME --input FILE.csv --output FILE.csv\n"
        "  topic10 --algo NAME --input FILE.csv --benchmark [--runs N] [--output FILE.csv]\n"
        "  topic10 --list\n"
        "  topic10 --help\n"
        "\n"
        "Options:\n"
        "  --algo NAME     algorithm to run (see --list)\n"
        "  --input FILE    input CSV (format: docs/DATA_FORMAT.md)\n"
        "  --output FILE   write the sorted records to this CSV\n"
        "  --benchmark     time the algorithm and print CSV lines: algo,n,run,time_ms\n"
        "  --runs N        number of timed runs in benchmark mode (default 5, max 1000)\n"
        "  --list          show the available algorithms\n"
        "  --help          show this text\n";
}

// Time O(argc), Space O(1).
bool parseArgs(int argc, const char* const* argv, CliOptions& opt, std::string& err) {
    opt = CliOptions();
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--help") {
            opt.help = true;
        } else if (a == "--list") {
            opt.list = true;
        } else if (a == "--benchmark") {
            opt.benchmark = true;
        } else if (a == "--algo" || a == "--input" || a == "--output" || a == "--runs") {
            if (i + 1 >= argc) {
                err = "missing value after " + a;
                return false;
            }
            const char* value = argv[++i];
            if (a == "--algo") {
                opt.algo = value;
            } else if (a == "--input") {
                opt.input = value;
            } else if (a == "--output") {
                opt.output = value;
            } else if (!parsePositiveInt(value, 1000, opt.runs)) {
                err = "--runs needs a whole number from 1 to 1000, got '" + std::string(value) + "'";
                return false;
            }
        } else if (a.size() >= 2 && a[0] == '-' && a[1] == '-') {
            err = "unknown option " + a;
            return false;
        } else {
            err = "unexpected argument '" + a + "'";
            return false;
        }
    }

    if (opt.help || opt.list) return true;   // these two need nothing else
    if (opt.algo.empty()) {
        err = "missing --algo";
        return false;
    }
    if (opt.input.empty()) {
        err = "missing --input";
        return false;
    }
    if (opt.output.empty() && !opt.benchmark) {
        err = "give --output FILE (to save the result) or --benchmark (to time it)";
        return false;
    }
    return true;
}

// Time O(n * L) to read + (runs * sort time) + O(n * L) to write.
// Space O(n) in normal mode (sorted in place); O(n) extra for the scratch copy in benchmark mode.
int runCli(int argc, char** argv) {
    CliOptions opt;
    std::string err;
    if (!parseArgs(argc, argv, opt, err)) {
        std::fprintf(stderr, "error: %s\n\n%s", err.c_str(), usageText().c_str());
        return 2;
    }
    if (opt.help) {
        std::printf("%s", usageText().c_str());
        return 0;
    }
    if (opt.list) {
        std::printf("Available algorithms:\n");
        printAlgoList(stdout);
        return 0;
    }

    const AlgoEntry* algo = findAlgo(opt.algo);
    if (algo == nullptr) {
        std::fprintf(stderr, "error: unknown algorithm '%s'. Available:\n", opt.algo.c_str());
        printAlgoList(stderr);
        return 2;
    }

    ReadResult res = readCSV(opt.input);
    if (!res.ok) {
        std::fprintf(stderr, "error: %s\n", res.fatal.c_str());
        return 1;
    }
    if (res.records.size() > static_cast<std::size_t>(INT_MAX)) {
        std::fprintf(stderr, "error: too many records (%zu)\n", res.records.size());
        return 1;
    }
    const int n = static_cast<int>(res.records.size());
    std::fprintf(stderr, "read %d records from %s (%zu bad lines skipped)\n", n, opt.input.c_str(),
                 res.badLines);
    for (std::size_t i = 0; i < res.errors.size() && i < 5; ++i)
        std::fprintf(stderr, "  line %zu: %s\n", res.errors[i].line, res.errors[i].reason.c_str());

    // OPTIMISATION: normal mode sorts the records we just read IN PLACE (no extra copy of n records).
    // Benchmark mode must start every run from the same unsorted data, so it sorts a scratch copy.
    std::vector<Record> scratch;
    std::vector<Record>* result = &res.records;   // what --output will write

    if (!opt.benchmark) {
        const double ms = sortAndTimeMs(*algo, res.records);
        if (!isSortedByBefore(res.records.data(), n)) {
            std::fprintf(stderr, "error: algorithm '%s' returned data that is NOT sorted\n", algo->name);
            return 1;
        }
        std::fprintf(stderr, "%s sorted %d records in %.3f ms\n", algo->name, n, ms);
    } else {
        std::printf("algo,n,run,time_ms\n");
        std::vector<double> times;
        times.reserve(opt.runs);
        for (int run = 1; run <= opt.runs; ++run) {
            scratch = res.records;                         // fresh unsorted copy; NOT timed
            const double ms = sortAndTimeMs(*algo, scratch);
            if (!isSortedByBefore(scratch.data(), n)) {    // checked outside the timing
                std::fprintf(stderr, "error: algorithm '%s' returned data that is NOT sorted (run %d)\n",
                             algo->name, run);
                return 1;
            }
            std::printf("%s,%d,%d,%.3f\n", algo->name, n, run, ms);
            times.push_back(ms);
        }
        double sum = 0;
        for (double t : times) sum += t;
        const double mean = sum / times.size();
        double var = 0;
        for (double t : times) var += (t - mean) * (t - mean);
        var = times.size() > 1 ? var / (times.size() - 1) : 0.0;   // sample variance
        std::fprintf(stderr, "%s n=%d: mean %.3f ms, std dev %.3f ms over %d runs\n", algo->name, n, mean,
                     std::sqrt(var), opt.runs);
        result = &scratch;                                 // the data sorted by the last run
    }

    if (!opt.output.empty()) {
        std::string werr;
        if (!writeCSV(opt.output, *result, &werr)) {
            std::fprintf(stderr, "error: %s\n", werr.c_str());
            return 1;
        }
        std::fprintf(stderr, "wrote %d records to %s\n", n, opt.output.c_str());
    }
    return 0;
}