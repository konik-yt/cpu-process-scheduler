#pragma once

#include <string>

#include "GanttSlice.h"
#include "Metrics.h"
#include "Parser.h"
#include "Process.h"

// Most algorithms comparison mode can hold at once.
const int MAX_COMPARED = 16;

// The result of one algorithm in comparison mode.
struct ComparisonResult {
    std::string name;  // shown in the table, e.g. "Round Robin (q=2)"
    bool ok;           // false if the algorithm or the metrics rejected the run
    Metrics metrics;   // only valid when ok is true
};

// Every scheduler has this shape: it fills gantt[] and returns the slice count, or -1.
typedef int (*SchedulerFunction)(Process procs[], int n, GanttSlice gantt[]);

// Runs one scheduler on a fresh copy of procs[0..n-1], so the caller's processes keep
// their fields, and computes the metrics from the timeline it returns.
// Returns false if n is not 1..MAX_PROCESSES or the run failed (the scheduler or
// calculateMetrics prints why).
bool runOnCopy(SchedulerFunction run, const Process procs[], int n, Metrics& out);

// Fills order[] with the indices of the successful results, best first: lowest average
// waiting time, then lowest average response time, then the order of results[].
// Uses insertion sort. order[] needs room for count indices. Returns how many were written.
int rankByWaiting(const ComparisonResult results[], int count, int order[]);

// Prints the side-by-side table (count is at most MAX_COMPARED), the ranking and the best algorithm.
void printComparison(const ComparisonResult results[], int count);
