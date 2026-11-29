#pragma once

#include "Parser.h"
#include "Process.h"

// One block of the Gantt chart: process pid ran from start to end.
// pid is -1 when the CPU was idle.
struct GanttSlice {
    int pid;
    int start;
    int end;
};

// Enough room for every process plus an idle gap before each, plus preemptions.
const int MAX_GANTT_SLICES = 4 * MAX_PROCESSES;

// Each scheduler resets the processes, runs them, and fills in startTime and
// completionTime for every process. The processes keep their order in procs[].
// The timeline is written to gantt[] and the number of slices is returned.

// First Come First Serve: runs processes in order of arrival (ties: lower PID first).
int runFCFS(Process procs[], int n, GanttSlice gantt[]);

// Shortest Job First (non-preemptive): when the CPU is free, runs the arrived
// process with the shortest burst time to completion.
int runSJF(Process procs[], int n, GanttSlice gantt[]);

// Shortest Remaining Time First (preemptive SJF): always runs the arrived process
// with the least time left, switching when a shorter one arrives.
int runSRTF(Process procs[], int n, GanttSlice gantt[]);
