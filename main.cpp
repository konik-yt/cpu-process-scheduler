#include <iostream>

#include "GanttSlice.h"
#include "Metrics.h"
#include "Parser.h"
#include "Scheduler.h"

using namespace std;

// Prints the timeline one slice at a time, for example: [P1 0-8] [idle 8-10]
static void printTimeline(const GanttSlice gantt[], int count) {
    for (int i = 0; i < count; i++) {
        if (gantt[i].pid == -1) cout << "[idle ";
        else cout << "[P" << gantt[i].pid << " ";
        cout << gantt[i].start << "-" << gantt[i].end << "] ";
    }
    cout << "\n";
}

// Usage: scheduler [workload file]
// With a file, loads the processes from it. Without one, asks for them at the console.
int main(int argc, char* argv[]) {
    if (argc > 2) {
        cout << "Usage: " << argv[0] << " [workload file]\n";
        return 1;
    }

    Process procs[MAX_PROCESSES];
    int n;
    if (argc == 2) n = loadProcessesFromFile(argv[1], procs, MAX_PROCESSES);
    else n = readProcessesFromConsole(procs, MAX_PROCESSES);
    if (n == -1) return 1;

    GanttSlice gantt[MAX_GANTT_SLICES];
    int count = runFCFS(procs, n, gantt);

    cout << "\nFCFS timeline\n";
    printTimeline(gantt, count);

    Metrics metrics;
    if (!calculateMetrics(procs, n, gantt, count, metrics)) return 1;
    cout << "\n";
    printMetrics(metrics);
    return 0;
}
