#include "Scheduler.h"

#include "MinHeap.h"
#include "CircularQueue.h"
#include <iostream>

// Fills order[] with the indices 0..n-1 sorted by arrival time, then PID.
// Uses insertion sort, which is stable and fast enough for MAX_PROCESSES.
static void sortByArrival(const Process procs[], int n, int order[]) {
    for (int i = 0; i < n; i++) order[i] = i;
    for (int i = 1; i < n; i++) {
        int current = order[i];
        int j = i - 1;
        while (j >= 0) {
            const Process& a = procs[order[j]];
            const Process& b = procs[current];
            bool aAfterB = a.arrivalTime > b.arrivalTime ||
                           (a.arrivalTime == b.arrivalTime && a.pid > b.pid);
            if (!aAfterB) break;
            order[j + 1] = order[j];
            j--;
        }
        order[j + 1] = current;
    }
}

// Adds a block to the Gantt chart, joining it to the previous block if the same
// process (or idle time) continues without a break.
static void addSlice(GanttSlice gantt[], int& count, int pid, int start, int end) {
    if (start == end) return;
    if (count > 0 && gantt[count - 1].pid == pid && gantt[count - 1].end == start) {
        gantt[count - 1].end = end;
        return;
    }
    gantt[count].pid = pid;
    gantt[count].start = start;
    gantt[count].end = end;
    count++;
}

static void resetAll(Process procs[], int n) {
    for (int i = 0; i < n; i++) procs[i].reset();
}

int runFCFS(Process procs[], int n, GanttSlice gantt[]) {
    resetAll(procs, n);
    int order[MAX_PROCESSES];
    sortByArrival(procs, n, order);

    int count = 0;
    int time = 0;
    for (int i = 0; i < n; i++) {
        Process& p = procs[order[i]];
        if (time < p.arrivalTime) {
            addSlice(gantt, count, -1, time, p.arrivalTime);
            time = p.arrivalTime;
        }
        p.startTime = time;
        time += p.burstTime;
        p.remainingTime = 0;
        p.completionTime = time;
        addSlice(gantt, count, p.pid, p.startTime, time);
    }
    return count;
}

int runSJF(Process procs[], int n, GanttSlice gantt[]) {
    resetAll(procs, n);
    int order[MAX_PROCESSES];
    sortByArrival(procs, n, order);

    MinHeap ready(procs, BY_BURST);
    int count = 0;
    int time = 0;
    int next = 0;      // next process in order[] that has not arrived yet
    int finished = 0;

    while (finished < n) {
        while (next < n && procs[order[next]].arrivalTime <= time) {
            ready.push(order[next]);
            next++;
        }
        if (ready.isEmpty()) {
            int arrival = procs[order[next]].arrivalTime;
            addSlice(gantt, count, -1, time, arrival);
            time = arrival;
            continue;
        }

        Process& p = procs[ready.pop()];
        p.startTime = time;
        time += p.burstTime;
        p.remainingTime = 0;
        p.completionTime = time;
        addSlice(gantt, count, p.pid, p.startTime, time);
        finished++;
    }
    return count;
}

int runSRTF(Process procs[], int n, GanttSlice gantt[]) {
    resetAll(procs, n);
    int order[MAX_PROCESSES];
    sortByArrival(procs, n, order);

    MinHeap ready(procs, BY_REMAINING);
    int count = 0;
    int time = 0;
    int next = 0;
    int finished = 0;

    while (finished < n) {
        while (next < n && procs[order[next]].arrivalTime <= time) {
            ready.push(order[next]);
            next++;
        }
        if (ready.isEmpty()) {
            int arrival = procs[order[next]].arrivalTime;
            addSlice(gantt, count, -1, time, arrival);
            time = arrival;
            continue;
        }

        // A switch can only happen when a new process arrives, so run the shortest
        // process until it finishes or the next arrival, whichever comes first.
        int index = ready.pop();
        Process& p = procs[index];
        if (!p.hasStarted()) p.startTime = time;

        int runUntil = time + p.remainingTime;
        if (next < n && procs[order[next]].arrivalTime < runUntil) {
            runUntil = procs[order[next]].arrivalTime;
        }
        p.remainingTime -= runUntil - time;
        addSlice(gantt, count, p.pid, time, runUntil);
        time = runUntil;

        if (p.isFinished()) {
            p.completionTime = time;
            finished++;
        } else {
            // Back into the heap; on a tie it still wins because it arrived earlier.
            ready.push(index);
        }
    }
    return count;
}

int runRR(Process procs[], int n, int quantum, GanttSlice gantt[]) {
    if (quantum < 1) {
        std::cout << "Round Robin: the time quantum must be 1 or more\n";
        return -1;
    }
    int worstSlices = n; // idle gaps, at most one per process
    for (int i = 0; i < n; i++) worstSlices += (procs[i].burstTime + quantum - 1) / quantum;
    if (worstSlices > MAX_GANTT_SLICES) {
        std::cout << "Round Robin: quantum " << quantum << " could need " << worstSlices << " slices, the limit is " << MAX_GANTT_SLICES << "\n";
        return -1;
    }
    resetAll(procs, n);
    int order[MAX_PROCESSES];
    sortByArrival(procs, n, order);

    CircularQueue<int> ready; // holds indices into procs[], like MinHeap
    int count = 0;
    int time = 0;
    int next = 0;
    int finished = 0;

    while (finished < n) {
        while (next < n && procs[order[next]].arrivalTime <= time) {
            ready.enque(order[next]);
            next++;
        }
        if (ready.isEmpty()) {
            int arrival = procs[order[next]].arrivalTime;
            addSlice(gantt, count, -1, time, arrival);
            time = arrival;
            continue;
        }

        int index;
        ready.dequeue(index);
        Process& p = procs[index];
        if (!p.hasStarted()) p.startTime = time;
        int run = p.remainingTime < quantum ? p.remainingTime : quantum;
        p.remainingTime -= run;
        addSlice(gantt, count, p.pid, time, time + run);
        time += run;

        // Arrivals up to the end of the slice join before the preempted process.
        while (next < n && procs[order[next]].arrivalTime <= time) {
            ready.enque(order[next]);
            next++;
        }
        if (p.isFinished()) {
            p.completionTime = time;
            finished++;
        } else {
            ready.enque(index);
        }
    }
    return count;
}

// Shared by both Priority modes: always runs the best process in the heap. A preemptive run
// stops at the next arrival so a better process can take over; otherwise it runs to the end.
static int runByHeap(Process procs[], int n, GanttSlice gantt[], HeapKey key, bool preemptive) {
    resetAll(procs, n);
    int order[MAX_PROCESSES];
    sortByArrival(procs, n, order);

    MinHeap ready(procs, key);
    int count = 0;
    int time = 0;
    int next = 0;
    int finished = 0;

    while (finished < n) {
        while (next < n && procs[order[next]].arrivalTime <= time) {
            ready.push(order[next]);
            next++;
        }
        if (ready.isEmpty()) {
            int arrival = procs[order[next]].arrivalTime;
            addSlice(gantt, count, -1, time, arrival);
            time = arrival;
            continue;
        }

        int index = ready.pop();
        Process& p = procs[index];
        if (!p.hasStarted()) p.startTime = time;
        int runUntil = time + p.remainingTime;
        if (preemptive && next < n && procs[order[next]].arrivalTime < runUntil) {
            runUntil = procs[order[next]].arrivalTime;
        }
        p.remainingTime -= runUntil - time;
        addSlice(gantt, count, p.pid, time, runUntil);
        time = runUntil;

        if (p.isFinished()) {
            p.completionTime = time;
            finished++;
        } else {
            ready.push(index); // on an equal priority it still wins, it arrived earlier
        }
    }
    return count;
}

int runPriority(Process procs[], int n, GanttSlice gantt[]) {
    return runByHeap(procs, n, gantt, BY_PRIORITY, false);
}

int runPriorityPreemptive(Process procs[], int n, GanttSlice gantt[]) {
    return runByHeap(procs, n, gantt, BY_PRIORITY, true);
}
