// registry.h - the "menu" of algorithms the command line can run.
// Thuc don cac thuat toan ma dong lenh co the chay.
//
// To add your algorithm (B / C): see the table in src/registry.cpp - one line per algorithm.
#pragma once

#include <string>

#include "record.h"

// A sorting algorithm: sorts a[0..n-1] IN PLACE so that isSortedByBefore(a, n) is true.
// TODO (when B pushes counters.h): add a third parameter  Counters& c.
using SortFunc = void (*)(Record* a, int n);

struct AlgoEntry {
    const char* name;         // what the user types after --algo
    SortFunc fn;
    const char* owner;        // A, B or C
    const char* description;
};

const AlgoEntry* algoTable();   // first entry of the menu
int algoCount();                // how many entries

// Look an algorithm up by name; nullptr when the name is not on the menu.
const AlgoEntry* findAlgo(const std::string& name);