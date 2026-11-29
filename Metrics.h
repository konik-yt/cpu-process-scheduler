#pragma once
#include "Process.h"
#include "Parser.h"
#include "GanttSlice.h"
struct ProcessMetrics{
    int pid;
    int completion;
    int turnaround;
    int waiting;
    int response;
};
struct Metrics{
    ProcessMetrics per[MAX_PROCESSES];
    int count;
    double avgWaiting;
    double avgTurnaround;
    double avgResponse;
    double cpuUtilization;
    double throughput;
};
// Fills out from procs[0..n-1] and the timeline slices[0..m-1].
// Returns false (and prints why) if the timeline does not match the processes.
bool calculateMetrics(const Process procs[], int n, const GanttSlice slices[], int m, Metrics& out);
void printMetrics(const Metrics& mt);
