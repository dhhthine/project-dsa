#pragma once

// Shared counters for sorting algorithms.
// Comparisons: number of record comparisons.
// Swaps: number of swaps between different positions.

struct Counters {
    long long comparisons = 0;
    long long swaps = 0;
};