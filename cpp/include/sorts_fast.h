#pragma once

#include "record.h"
#include "counters.h"

bool ranksBefore(const Record& a, const Record& b);

void mergeSort(Record* a, int n, Counters& c);