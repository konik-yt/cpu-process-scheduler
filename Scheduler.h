#pragma once

#include "GanttSlice.h"
#include "Parser.h"
#include "Process.h"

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

// Round Robin (preemptive): each process runs for at most quantum units, then goes to the
// back of a circular queue. Processes that arrive during a slice queue before the preempted one.
// Returns the number of slices, or -1 if quantum < 1 or the timeline cannot fit in gantt[].
int runRR(Process procs[], int n, int quantum, GanttSlice gantt[]);