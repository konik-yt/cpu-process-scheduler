#include "Menu.h"

#include <iomanip>
#include <iostream>
#include <sstream>

#include "Compare.h"
#include "Export.h"
#include "Gantt.h"
#include "GanttSlice.h"
#include "Metrics.h"
#include "Parser.h"
#include "Scheduler.h"

using namespace std;

// Every algorithm the menu can run. They all take the same arguments and return
// the number of Gantt slices, so adding one only needs a new line here. Comparison
// mode runs every line of this table, so a new algorithm is compared too.
struct Algorithm {
    const char* name;
    SchedulerFunction run;
    bool needsQuantum; // asks for a time quantum before running
};

static int timeQuantum = 2; // set by readQuantum() before Round Robin runs
static int runRoundRobin(Process procs[], int n, GanttSlice gantt[]) {
    return runRR(procs, n, timeQuantum, gantt);
}

static const Algorithm ALGORITHMS[] = {
    {"FCFS", runFCFS},
    {"SJF (non-preemptive)", runSJF},
    {"SRTF (preemptive SJF)", runSRTF},
    {"Round Robin", runRoundRobin, true},
    {"Priority (non-preemptive)", runPriority},
    {"Priority (preemptive)", runPriorityPreemptive},
};
static const int ALGORITHM_COUNT = sizeof(ALGORITHMS) / sizeof(ALGORITHMS[0]);

static_assert(ALGORITHM_COUNT <= MAX_COMPARED, "raise MAX_COMPARED in Compare.h");

// Menu numbers after the algorithms.
static const int COMPARE_ALL = ALGORITHM_COUNT + 1;
static const int SHOW_PROCESSES = ALGORITHM_COUNT + 2;
static const int LOAD_FILE = ALGORITHM_COUNT + 3;
static const int EXIT_CHOICE = 0;

// Prints the timeline one slice at a time, for example: [P1 0-8] [idle 8-10]
static void printTimeline(const GanttSlice gantt[], int count) {
    for (int i = 0; i < count; i++) {
        if (gantt[i].pid == -1) cout << "[idle ";
        else cout << "[P" << gantt[i].pid << " ";
        cout << gantt[i].start << "-" << gantt[i].end << "] ";
    }
    cout << "\n";
}

static void printProcesses(const Process procs[], int n) {
    cout << "PID  Arrival  Burst  Priority\n";
    for (int i = 0; i < n; i++) {
        cout << setw(3) << procs[i].pid << setw(9) << procs[i].arrivalTime << setw(7) << procs[i].burstTime
             << setw(10) << procs[i].priority << "\n";
    }
}

static void runAlgorithm(const Algorithm& algorithm, Process procs[], int n) {
    GanttSlice gantt[MAX_GANTT_SLICES];
    int count = algorithm.run(procs, n, gantt);
    if (count < 0) return; // the algorithm already printed why

    cout << "\n" << algorithm.name << " timeline\n";
    printTimeline(gantt, count);
    cout << "\n";
    printGanttChart(gantt, count);

    Metrics metrics;
    if (!calculateMetrics(procs, n, gantt, count, metrics)) return;
    cout << "\n";
    printMetrics(metrics);

    // Save this run for web/index.html. Each run replaces the last one.
    string name = algorithm.name;
    if (algorithm.needsQuantum) name += " (q=" + to_string(timeQuantum) + ")";
    exportRun(name, gantt, count, metrics);
}

// Reads one line and turns it into a whole number.
// Returns false if input has ended. Sets valid to false if the line is not a single number.
static bool readNumber(int& number, bool& valid) {
    string line;
    if (!getline(cin, line)) return false;
    istringstream in(line);
    string extra;
    valid = (in >> number) && !(in >> extra);
    return true;
}

// Asks for the Round Robin time quantum. Returns false if input has ended.
// Sets ok to false if the answer is not a whole number of 1 or more.
static bool readQuantum(bool& ok) {
    cout << "Time quantum: ";
    int quantum;
    bool valid;
    if (!readNumber(quantum, valid)) return false;
    ok = valid && quantum >= 1;
    if (!ok) cout << "The quantum must be a whole number of 1 or more\n";
    else timeQuantum = quantum;
    return true;
}

// Runs every algorithm in ALGORITHMS on its own copy of the processes, then prints
// the table and ranking. Asks for the time quantum once if any algorithm needs it,
// and goes back to the menu if the answer is not valid. Returns false if input has ended.
static bool compareAll(const Process procs[], int n) {
    for (int i = 0; i < ALGORITHM_COUNT; i++) {
        if (!ALGORITHMS[i].needsQuantum) continue;
        bool ok;
        if (!readQuantum(ok)) return false;
        if (!ok) return true;
        break;
    }

    ComparisonResult results[MAX_COMPARED];
    for (int i = 0; i < ALGORITHM_COUNT; i++) {
        results[i].name = ALGORITHMS[i].name;
        if (ALGORITHMS[i].needsQuantum) results[i].name += " (q=" + to_string(timeQuantum) + ")";
        results[i].ok = runOnCopy(ALGORITHMS[i].run, procs, n, results[i].metrics);
    }
    printComparison(results, ALGORITHM_COUNT);
    return true;
}

// Removes spaces around a typed path, then one pair of surrounding quotes.
// Dragging a file into the terminal or using "Copy as path" adds the quotes.
static string trimPath(const string& path) {
    size_t first = path.find_first_not_of(" \t\r");
    if (first == string::npos) return "";
    size_t last = path.find_last_not_of(" \t\r");
    string trimmed = path.substr(first, last - first + 1);

    if (trimmed.size() >= 2) {
        char open = trimmed[0];
        char close = trimmed[trimmed.size() - 1];
        if ((open == '"' || open == '\'') && close == open) {
            trimmed = trimmed.substr(1, trimmed.size() - 2);
        }
    }
    return trimmed;
}

int runMenu(const string& path) {
    Process procs[MAX_PROCESSES];
    int n = loadProcessesFromFile(path, procs, MAX_PROCESSES);
    if (n == -1) return 1;
    string loadedPath = path;

    while (true) {
        cout << "\nWorkload: " << loadedPath << " (" << n << " processes)\n";
        for (int i = 0; i < ALGORITHM_COUNT; i++) {
            cout << (i + 1) << ". " << ALGORITHMS[i].name << "\n";
        }
        cout << COMPARE_ALL << ". Compare all algorithms\n";
        cout << SHOW_PROCESSES << ". Show processes\n";
        cout << LOAD_FILE << ". Load another workload file\n";
        cout << EXIT_CHOICE << ". Exit\n";
        cout << "Choice: ";

        int choice;
        bool valid;
        if (!readNumber(choice, valid)) {
            cout << "\n";
            return 0;
        }
        if (!valid) {
            cout << "Enter one of the numbers shown\n";
            continue;
        }

        if (choice == EXIT_CHOICE) {
            return 0;
        } else if (choice >= 1 && choice <= ALGORITHM_COUNT) {
            const Algorithm& algorithm = ALGORITHMS[choice - 1];
            bool ready = true;
            if (algorithm.needsQuantum && !readQuantum(ready)) {
                cout << "\n";
                return 0;
            }
            if (ready) runAlgorithm(algorithm, procs, n);
        } else if (choice == COMPARE_ALL) {
            if (!compareAll(procs, n)) {
                cout << "\n";
                return 0;
            }
        } else if (choice == SHOW_PROCESSES) {
            printProcesses(procs, n);
        } else if (choice == LOAD_FILE) {
            cout << "File path: ";
            string newPath;
            if (!getline(cin, newPath)) {
                cout << "\n";
                return 0;
            }
            newPath = trimPath(newPath);
            // Load into a separate array so a bad file keeps the current workload.
            Process loaded[MAX_PROCESSES];
            int loadedCount = loadProcessesFromFile(newPath, loaded, MAX_PROCESSES);
            if (loadedCount == -1) {
                cout << "Keeping " << loadedPath << "\n";
                continue;
            }
            for (int i = 0; i < loadedCount; i++) procs[i] = loaded[i];
            n = loadedCount;
            loadedPath = newPath;
        } else {
            cout << "Enter one of the numbers shown\n";
        }
    }
}