// cli.h - command-line handling for the topic10 program.
// Xu ly dong lenh cua chuong trinh topic10.
#pragma once

#include <string>

struct CliOptions {
    std::string algo;        // --algo NAME
    std::string input;       // --input FILE.csv
    std::string output;      // --output FILE.csv (optional with --benchmark)
    bool benchmark = false;  // --benchmark
    int runs = 5;            // --runs N   (README: every measurement at least 5 runs)
    bool list = false;       // --list
    bool help = false;       // --help
};

// Read the arguments. Returns false and fills err when they are wrong.
// argv[0] is the program name, as usual.
bool parseArgs(int argc, const char* const* argv, CliOptions& opt, std::string& err);

// Text printed by --help and after a usage error.
std::string usageText();

// The whole program. Returns the exit code: 0 ok, 1 runtime error, 2 wrong usage.
int runCli(int argc, char** argv);