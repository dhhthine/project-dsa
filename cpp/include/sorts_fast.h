#pragma once

#include "record.h"
#include "counters.h"
#include "order.h"

void mergeSort(Record* a, int n, Counters& c,
               const Block* block = nullptr);