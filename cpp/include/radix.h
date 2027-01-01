// radix.h - LSD radix sort (least significant digit first) for Record. Owner: A.
// Radix sort theo tung chu so, tu chu so cuoi den chu so dau.
//
// WHAT d AND k MEAN (used in every complexity comment of this module):
//   k = how many different values ONE "digit" can take. We use a digit = 1 byte, so k = 256.
//   d = how many digits (passes) the key has.
//         sbd key  : d = length of the longest sbd (8 for a real sbd), one pass per character.
//         score key: d = 2, because a total score is at most 9 * 1000 = 9000 < 65536 = 256 * 256.
//   One pass is a stable counting sort: O(n + k). All passes together: O(d * (n + k)).
//   Here d and k are small constants, so the sort is O(n): no comparison between two records is made.
//
// All three sorts are STABLE: records with equal keys keep their original relative order.
// That stability is exactly what makes a multi-pass radix sort correct.
#pragma once

#include <vector>

#include "admission.h"
#include "record.h" 

// Sort a[0..n-1] by sbd, ascending, like std::string comparison ("1" < "10" < "2").
// Time O(d * (n + k)) with d = longest sbd, k = 256; Space O(n + k).
void radixSortBySbd(Record* a, int n);

// Sort a[0..n-1] by total score (totalScore() from order.h), highest first. Stable.
// Time O(d * (n + k)) with d = 2, k = 256, i.e. O(n); Space O(n + k).
void radixSortByTotalScoreDesc(Record* a, int n);

// The project order (order.h, before()): total score DOWN, then sbd UP. Use this one in the registry.
// How: sort by sbd first (the least important key), then by score; stability keeps the sbd order
// among candidates with the same score.
// Time O((L + 2) * (n + k)) with L = longest sbd; Space O(n + k).
void radixSort(Record* a, int n);

// RANKING for one subject block (admission queries). Returns the positions (indexes into `records`)
// of the candidates who took all 3 subjects, best first: admission score DOWN, then Toan DOWN,
// then sbd UP (the same order as beforeAdmission() in order.h). records itself is not changed.
// The candidate at result[0] has rank 1, result[1] rank 2, and so on.
// Time O((L + 3) * (n + k)) with L = longest sbd, k = 256; Space O(n + k).
std::vector<int> radixRankByBlock(const std::vector<Record>& records, const Block& block);