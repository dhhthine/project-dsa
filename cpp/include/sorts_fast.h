#pragma once

#include "record.h"
#include "counters.h"
#include "order.h"

void mergeSort(Record* a, int n, Counters& c,
               const Block* block = nullptr);

// Quick Sort pivot strategies
enum class PivotStrategy {
    First,
    Median3,
    Random
};

void quickSort(Record* a, int n, Counters& c,
               PivotStrategy strategy,
               const Block* block = nullptr);

// Adapters for the two-argument SortFunc in registry.h.
void quickSortFirst(Record* a, int n);
void quickSortMedian3(Record* a, int n);
void quickSortRandom(Record* a, int n);
// Introsort
void introSort(Record* a, int n, Counters& c,
               const Block* block = nullptr);

void introSortCli(Record* a, int n);