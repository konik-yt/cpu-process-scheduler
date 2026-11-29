#include "Scheduler.h"

#include "MinHeap.h"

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
