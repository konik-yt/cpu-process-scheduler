#pragma once
#include <iostream>
#include <string>
#include "Metrics.h"
const int MAX_COMPARE_ROWS = 16; // most algorithms one comparison can hold
// The metrics of one algorithm run on the workload.
struct ComparisonRow {
    std::string name;
    Metrics metrics;
};
// count must be at most MAX_COMPARE_ROWS. Fills order[0..count-1] with row indices from best to worst, using insertion sort.
// Lower average waiting time wins. Ties: lower turnaround, then lower response, then the earlier row.
void rankComparison(const ComparisonRow rows[], int count, int order[]);
// Prints one table row per algorithm, best first.
void printComparison(const ComparisonRow rows[], int count, std::ostream& out = std::cout);
