#include <iostream>

#include "Scheduler.h"

using namespace std;

int passed = 0;
int failed = 0;

void printGantt(const GanttSlice g[], int count) {
    for (int i = 0; i < count; i++) {
        if (g[i].pid == -1) cout << "[idle " << g[i].start << "-" << g[i].end << "] ";
        else cout << "[P" << g[i].pid << " " << g[i].start << "-" << g[i].end << "] ";
    }
    cout << "\n";
}

// Runs SJF on procs and checks the Gantt chart against the expected one.
// Also checks that every process got the start and completion time shown in the chart.
void checkSJF(const char* name, Process procs[], int n, const GanttSlice expected[], int expectedCount) {
    GanttSlice gantt[MAX_GANTT_SLICES];
    int count = runSJF(procs, n, gantt);

    bool ok = (count == expectedCount);
    for (int i = 0; ok && i < count; i++) {
        if (gantt[i].pid != expected[i].pid || gantt[i].start != expected[i].start ||
            gantt[i].end != expected[i].end) {
            ok = false;
        }
    }

    // SJF never splits a process, so its one slice gives its start and completion time.
    for (int i = 0; ok && i < n; i++) {
        bool found = false;
        for (int j = 0; j < expectedCount; j++) {
            if (expected[j].pid == procs[i].pid) {
                found = true;
                if (procs[i].startTime != expected[j].start ||
                    procs[i].completionTime != expected[j].end || !procs[i].isFinished()) {
                    ok = false;
                }
            }
        }
        if (!found) ok = false;
    }

    cout << (ok ? "PASS  " : "FAIL  ") << name << "\n";
    if (!ok) {
        cout << "  expected: ";
        printGantt(expected, expectedCount);
        cout << "  got:      ";
        printGantt(gantt, count);
    }
    if (ok) passed++;
    else failed++;
}

int main() {
    cout << "SJF (non-preemptive) tests\n\n";

    // Textbook example: P1 runs first since it is alone at time 0, then the
    // shortest waiting job each time the CPU becomes free.
    {
        Process p[4] = {Process(1, 0, 8, 0), Process(2, 1, 4, 0), Process(3, 2, 9, 0), Process(4, 3, 5, 0)};
        GanttSlice e[4] = {{1, 0, 8}, {2, 8, 12}, {4, 12, 17}, {3, 17, 26}};
        checkSJF("textbook example", p, 4, e, 4);
    }

    // Several jobs wait while P1 runs; the shortest (P3) must go next, then a
    // tie on burst 4 between P2 and P4 goes to P2 because it arrived earlier.
    {
        Process p[4] = {Process(1, 0, 7, 0), Process(2, 2, 4, 0), Process(3, 4, 1, 0), Process(4, 5, 4, 0)};
        GanttSlice e[4] = {{1, 0, 7}, {3, 7, 8}, {2, 8, 12}, {4, 12, 16}};
        checkSJF("shortest waiting job goes next", p, 4, e, 4);
    }

    // Everyone arrives at 0. Equal bursts are broken by lower PID.
    // Processes are given out of order to check the input order does not matter.
    {
        Process p[4] = {Process(3, 0, 2, 0), Process(1, 0, 2, 0), Process(4, 0, 1, 0), Process(2, 0, 2, 0)};
        GanttSlice e[4] = {{4, 0, 1}, {1, 1, 3}, {2, 3, 5}, {3, 5, 7}};
        checkSJF("same arrival time, ties by PID", p, 4, e, 4);
    }

    // A short job arriving mid-run must NOT interrupt the running job
    // (this is the difference between SJF and SRTF).
    {
        Process p[2] = {Process(1, 0, 10, 0), Process(2, 1, 1, 0)};
        GanttSlice e[2] = {{1, 0, 10}, {2, 10, 11}};
        checkSJF("no preemption by a shorter arrival", p, 2, e, 2);
    }

    // CPU is idle before the first arrival and between jobs.
    {
        Process p[3] = {Process(1, 3, 2, 0), Process(2, 10, 1, 0), Process(3, 11, 2, 0)};
        GanttSlice e[5] = {{-1, 0, 3}, {1, 3, 5}, {-1, 5, 10}, {2, 10, 11}, {3, 11, 13}};
        checkSJF("idle CPU gaps", p, 3, e, 5);
    }

    // A longer job that arrives first still runs first if nothing else is there yet.
    {
        Process p[3] = {Process(1, 0, 6, 0), Process(2, 6, 3, 0), Process(3, 6, 2, 0)};
        GanttSlice e[3] = {{1, 0, 6}, {3, 6, 8}, {2, 8, 11}};
        checkSJF("arrival exactly when the CPU frees up", p, 3, e, 3);
    }

    // Only one process.
    {
        Process p[1] = {Process(7, 2, 5, 0)};
        GanttSlice e[2] = {{-1, 0, 2}, {7, 2, 7}};
        checkSJF("single process", p, 1, e, 2);
    }

    // Running SJF twice on the same array must give the same result,
    // since each run resets the processes first.
    {
        Process p[4] = {Process(1, 0, 8, 0), Process(2, 1, 4, 0), Process(3, 2, 9, 0), Process(4, 3, 5, 0)};
        GanttSlice e[4] = {{1, 0, 8}, {2, 8, 12}, {4, 12, 17}, {3, 17, 26}};
        GanttSlice first[MAX_GANTT_SLICES];
        runSJF(p, 4, first);
        checkSJF("second run on the same processes", p, 4, e, 4);
    }

    cout << "\n" << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
