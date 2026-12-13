#include <iostream>

#include "MinHeap.h"
#include "Scheduler.h"

using namespace std;

int passed = 0;
int failed = 0;

typedef int (*Scheduler)(Process procs[], int n, GanttSlice gantt[]);

void report(const char* name, bool ok) {
    cout << (ok ? "PASS  " : "FAIL  ") << name << "\n";
    if (ok) passed++;
    else failed++;
}

void printGantt(const GanttSlice g[], int count) {
    for (int i = 0; i < count; i++) {
        if (g[i].pid == -1) cout << "[idle " << g[i].start << "-" << g[i].end << "] ";
        else cout << "[P" << g[i].pid << " " << g[i].start << "-" << g[i].end << "] ";
    }
    cout << "\n";
}

// Runs a scheduler on procs and checks the Gantt chart against the expected one.
// Also checks every process finished, started at its first slice and completed at its last.
void check(const char* name, Scheduler run, Process procs[], int n, const GanttSlice expected[],
           int expectedCount) {
    GanttSlice gantt[MAX_GANTT_SLICES];
    int count = run(procs, n, gantt);

    bool ok = (count == expectedCount);
    for (int i = 0; ok && i < count; i++) {
        if (gantt[i].pid != expected[i].pid || gantt[i].start != expected[i].start ||
            gantt[i].end != expected[i].end) {
            ok = false;
        }
    }

    for (int i = 0; ok && i < n; i++) {
        int first = -1, last = -1;
        for (int j = 0; j < expectedCount; j++) {
            if (expected[j].pid != procs[i].pid) continue;
            if (first == -1) first = j;
            last = j;
        }
        if (first == -1 || procs[i].startTime != expected[first].start ||
            procs[i].completionTime != expected[last].end || !procs[i].isFinished()) {
            ok = false;
        }
    }

    report(name, ok);
    if (!ok) {
        cout << "  expected: ";
        printGantt(expected, expectedCount);
        cout << "  got:      ";
        printGantt(gantt, count);
    }
}

// Runs the scheduler once, then checks a second run on the same array gives the same result.
void checkRepeat(const char* name, Scheduler run, Process procs[], int n, const GanttSlice expected[],
                 int expectedCount) {
    GanttSlice first[MAX_GANTT_SLICES];
    run(procs, n, first);
    check(name, run, procs, n, expected, expectedCount);
}

void testHeap() {
    cout << "Min-heap\n";

    // Pops come out shortest burst first, whatever order they went in.
    {
        Process p[6] = {Process(1, 0, 7, 0), Process(2, 0, 3, 0), Process(3, 0, 9, 0),
                        Process(4, 0, 1, 0), Process(5, 0, 5, 0), Process(6, 0, 2, 0)};
        MinHeap heap(p, BY_BURST);
        int pushOrder[6] = {2, 0, 5, 3, 1, 4};
        for (int i = 0; i < 6; i++) heap.push(pushOrder[i]);
        int expected[6] = {4, 6, 2, 5, 1, 3};  // PIDs with bursts 1, 2, 3, 5, 7, 9
        bool ok = heap.getSize() == 6;
        for (int i = 0; ok && i < 6; i++) {
            int smallest = heap.top();
            int popped = heap.pop();
            if (smallest != popped || p[popped].pid != expected[i]) ok = false;
        }
        report("pops in order of burst time", ok && heap.isEmpty());
    }

    // Equal keys: earlier arrival first, then lower PID.
    {
        Process p[4] = {Process(4, 2, 5, 0), Process(3, 1, 5, 0), Process(2, 1, 5, 0), Process(1, 3, 5, 0)};
        MinHeap heap(p, BY_BURST);
        for (int i = 0; i < 4; i++) heap.push(i);
        int expected[4] = {2, 3, 4, 1};
        bool ok = true;
        for (int i = 0; i < 4; i++) {
            if (p[heap.pop()].pid != expected[i]) ok = false;
        }
        report("ties broken by arrival, then PID", ok);
    }

    // BY_REMAINING orders by time left, not by the original burst.
    {
        Process p[3] = {Process(1, 0, 10, 0), Process(2, 0, 4, 0), Process(3, 0, 6, 0)};
        p[0].remainingTime = 1;
        MinHeap heap(p, BY_REMAINING);
        for (int i = 0; i < 3; i++) heap.push(i);
        bool ok = p[heap.pop()].pid == 1 && p[heap.pop()].pid == 2 && p[heap.pop()].pid == 3;
        report("BY_REMAINING uses remaining time", ok);
    }

    // Mixed pushes and pops keep the heap correct.
    {
        Process p[5] = {Process(1, 0, 5, 0), Process(2, 0, 2, 0), Process(3, 0, 8, 0), Process(4, 0, 1, 0),
                        Process(5, 0, 3, 0)};
        MinHeap heap(p, BY_BURST);
        heap.push(0);
        heap.push(1);
        heap.push(2);
        bool ok = p[heap.pop()].pid == 2;  // burst 2
        heap.push(3);
        heap.push(4);
        ok = ok && p[heap.pop()].pid == 4;  // burst 1
        ok = ok && p[heap.pop()].pid == 5;  // burst 3
        ok = ok && p[heap.pop()].pid == 1;  // burst 5
        ok = ok && p[heap.pop()].pid == 3;  // burst 8
        report("mixed push and pop", ok && heap.isEmpty());
    }
}

void testFCFS() {
    cout << "\nFCFS\n";

    {
        Process p[4] = {Process(1, 0, 8, 0), Process(2, 1, 4, 0), Process(3, 2, 9, 0), Process(4, 3, 5, 0)};
        GanttSlice e[4] = {{1, 0, 8}, {2, 8, 12}, {3, 12, 21}, {4, 21, 26}};
        check("textbook example", runFCFS, p, 4, e, 4);
    }

    // Same arrival time: lower PID first, and burst length is ignored.
    {
        Process p[3] = {Process(3, 0, 1, 0), Process(1, 0, 6, 0), Process(2, 0, 3, 0)};
        GanttSlice e[3] = {{1, 0, 6}, {2, 6, 9}, {3, 9, 10}};
        check("same arrival time, ties by PID", runFCFS, p, 3, e, 3);
    }

    // Input listed out of arrival order.
    {
        Process p[3] = {Process(1, 5, 2, 0), Process(2, 0, 3, 0), Process(3, 1, 1, 0)};
        GanttSlice e[4] = {{2, 0, 3}, {3, 3, 4}, {-1, 4, 5}, {1, 5, 7}};
        check("input not sorted by arrival", runFCFS, p, 3, e, 4);
    }

    {
        Process p[2] = {Process(1, 2, 3, 0), Process(2, 8, 2, 0)};
        GanttSlice e[4] = {{-1, 0, 2}, {1, 2, 5}, {-1, 5, 8}, {2, 8, 10}};
        check("idle CPU gaps", runFCFS, p, 2, e, 4);
    }

    {
        Process p[2] = {Process(1, 0, 3, 0), Process(2, 3, 2, 0)};
        GanttSlice e[2] = {{1, 0, 3}, {2, 3, 5}};
        check("arrival exactly when the CPU frees up (no idle)", runFCFS, p, 2, e, 2);
    }

    {
        Process p[1] = {Process(9, 0, 4, 0)};
        GanttSlice e[1] = {{9, 0, 4}};
        check("single process", runFCFS, p, 1, e, 1);
    }

    {
        Process p[4] = {Process(1, 0, 8, 0), Process(2, 1, 4, 0), Process(3, 2, 9, 0), Process(4, 3, 5, 0)};
        GanttSlice e[4] = {{1, 0, 8}, {2, 8, 12}, {3, 12, 21}, {4, 21, 26}};
        checkRepeat("second run on the same processes", runFCFS, p, 4, e, 4);
    }
}

void testSJF() {
    cout << "\nSJF (non-preemptive)\n";

    // P1 runs first since it is alone at time 0, then the shortest waiting job.
    {
        Process p[4] = {Process(1, 0, 8, 0), Process(2, 1, 4, 0), Process(3, 2, 9, 0), Process(4, 3, 5, 0)};
        GanttSlice e[4] = {{1, 0, 8}, {2, 8, 12}, {4, 12, 17}, {3, 17, 26}};
        check("textbook example", runSJF, p, 4, e, 4);
    }

    // Several jobs wait while P1 runs; the shortest (P3) goes next, then a tie
    // on burst 4 between P2 and P4 goes to P2 because it arrived earlier.
    {
        Process p[4] = {Process(1, 0, 7, 0), Process(2, 2, 4, 0), Process(3, 4, 1, 0), Process(4, 5, 4, 0)};
        GanttSlice e[4] = {{1, 0, 7}, {3, 7, 8}, {2, 8, 12}, {4, 12, 16}};
        check("shortest waiting job goes next", runSJF, p, 4, e, 4);
    }

    // Everyone arrives at 0. Equal bursts are broken by lower PID.
    {
        Process p[4] = {Process(3, 0, 2, 0), Process(1, 0, 2, 0), Process(4, 0, 1, 0), Process(2, 0, 2, 0)};
        GanttSlice e[4] = {{4, 0, 1}, {1, 1, 3}, {2, 3, 5}, {3, 5, 7}};
        check("same arrival time, ties by PID", runSJF, p, 4, e, 4);
    }

    // A short job arriving mid-run must NOT interrupt the running job.
    {
        Process p[2] = {Process(1, 0, 10, 0), Process(2, 1, 1, 0)};
        GanttSlice e[2] = {{1, 0, 10}, {2, 10, 11}};
        check("no preemption by a shorter arrival", runSJF, p, 2, e, 2);
    }

    {
        Process p[3] = {Process(1, 3, 2, 0), Process(2, 10, 1, 0), Process(3, 11, 2, 0)};
        GanttSlice e[5] = {{-1, 0, 3}, {1, 3, 5}, {-1, 5, 10}, {2, 10, 11}, {3, 11, 13}};
        check("idle CPU gaps", runSJF, p, 3, e, 5);
    }

    {
        Process p[3] = {Process(1, 0, 6, 0), Process(2, 6, 3, 0), Process(3, 6, 2, 0)};
        GanttSlice e[3] = {{1, 0, 6}, {3, 6, 8}, {2, 8, 11}};
        check("arrival exactly when the CPU frees up", runSJF, p, 3, e, 3);
    }

    {
        Process p[1] = {Process(7, 2, 5, 0)};
        GanttSlice e[2] = {{-1, 0, 2}, {7, 2, 7}};
        check("single process", runSJF, p, 1, e, 2);
    }

    {
        Process p[4] = {Process(1, 0, 8, 0), Process(2, 1, 4, 0), Process(3, 2, 9, 0), Process(4, 3, 5, 0)};
        GanttSlice e[4] = {{1, 0, 8}, {2, 8, 12}, {4, 12, 17}, {3, 17, 26}};
        checkRepeat("second run on the same processes", runSJF, p, 4, e, 4);
    }
}

void testSRTF() {
    cout << "\nSRTF (preemptive)\n";

    // P2 arrives with 4 < P1's 7 left and takes over; P1 resumes after P4.
    {
        Process p[4] = {Process(1, 0, 8, 0), Process(2, 1, 4, 0), Process(3, 2, 9, 0), Process(4, 3, 5, 0)};
        GanttSlice e[5] = {{1, 0, 1}, {2, 1, 5}, {4, 5, 10}, {1, 10, 17}, {3, 17, 26}};
        check("textbook example", runSRTF, p, 4, e, 5);
    }

    {
        Process p[2] = {Process(1, 0, 10, 0), Process(2, 1, 1, 0)};
        GanttSlice e[3] = {{1, 0, 1}, {2, 1, 2}, {1, 2, 11}};
        check("shorter arrival preempts", runSRTF, p, 2, e, 3);
    }

    // P2 preempts P1, then P3 preempts P2; P2 then resumes before P1.
    {
        Process p[3] = {Process(1, 0, 8, 0), Process(2, 1, 5, 0), Process(3, 2, 2, 0)};
        GanttSlice e[5] = {{1, 0, 1}, {2, 1, 2}, {3, 2, 4}, {2, 4, 8}, {1, 8, 15}};
        check("chain of preemptions", runSRTF, p, 3, e, 5);
    }

    // At time 2, P1 has 2 left and P2 needs 2: a tie, so P1 keeps the CPU.
    {
        Process p[2] = {Process(1, 0, 4, 0), Process(2, 2, 2, 0)};
        GanttSlice e[2] = {{1, 0, 4}, {2, 4, 6}};
        check("tie with the running process does not preempt", runSRTF, p, 2, e, 2);
    }

    // A longer arrival does not interrupt, and P1 stays as one unbroken slice.
    {
        Process p[2] = {Process(1, 0, 6, 0), Process(2, 2, 9, 0)};
        GanttSlice e[2] = {{1, 0, 6}, {2, 6, 15}};
        check("longer arrival does not split the running slice", runSRTF, p, 2, e, 2);
    }

    // Everyone arrives at 0, so it behaves like SJF; ties by PID.
    {
        Process p[3] = {Process(3, 0, 3, 0), Process(1, 0, 5, 0), Process(2, 0, 3, 0)};
        GanttSlice e[3] = {{2, 0, 3}, {3, 3, 6}, {1, 6, 11}};
        check("same arrival time, ties by PID", runSRTF, p, 3, e, 3);
    }

    // Idle before the first arrival, a preemption, then idle again.
    {
        Process p[3] = {Process(1, 3, 4, 0), Process(2, 4, 1, 0), Process(3, 12, 2, 0)};
        GanttSlice e[6] = {{-1, 0, 3}, {1, 3, 4}, {2, 4, 5}, {1, 5, 8}, {-1, 8, 12}, {3, 12, 14}};
        check("idle CPU gaps with a preemption", runSRTF, p, 3, e, 6);
    }

    {
        Process p[3] = {Process(1, 0, 3, 0), Process(2, 3, 5, 0), Process(3, 3, 2, 0)};
        GanttSlice e[3] = {{1, 0, 3}, {3, 3, 5}, {2, 5, 10}};
        check("arrivals exactly when a process finishes", runSRTF, p, 3, e, 3);
    }

    {
        Process p[1] = {Process(5, 4, 3, 0)};
        GanttSlice e[2] = {{-1, 0, 4}, {5, 4, 7}};
        check("single process", runSRTF, p, 1, e, 2);
    }

    {
        Process p[4] = {Process(1, 0, 8, 0), Process(2, 1, 4, 0), Process(3, 2, 9, 0), Process(4, 3, 5, 0)};
        GanttSlice e[5] = {{1, 0, 1}, {2, 1, 5}, {4, 5, 10}, {1, 10, 17}, {3, 17, 26}};
        checkRepeat("second run on the same processes", runSRTF, p, 4, e, 5);
    }
}

int main() {
    testHeap();
    testFCFS();
    testSJF();
    testSRTF();

    cout << "\n" << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
