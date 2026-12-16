#include "Compare.h"

#include <iomanip>
#include <iostream>

using namespace std;

// Averages closer than this count as equal, so rounding does not decide a tie.
static const double TIE_EPSILON = 1e-9;

bool runOnCopy(SchedulerFunction run, const Process procs[], int n, Metrics& out) {
    // Schedulers change remainingTime, startTime and completionTime, so each one
    // gets its own copy and every algorithm starts from the same workload.
    if (n <= 0 || n > MAX_PROCESSES) return false;
    Process copy[MAX_PROCESSES];
    for (int i = 0; i < n; i++) {
        copy[i] = procs[i];
        copy[i].reset();
    }

    GanttSlice gantt[MAX_GANTT_SLICES];
    int count = run(copy, n, gantt);
    if (count < 0) return false;
    return calculateMetrics(copy, n, gantt, count, out);
}

// True if result a should rank before result b.
static bool ranksBefore(const ComparisonResult& a, const ComparisonResult& b) {
    double waitDiff = a.metrics.avgWaiting - b.metrics.avgWaiting;
    if (waitDiff < -TIE_EPSILON) return true;
    if (waitDiff > TIE_EPSILON) return false;
    // Equal waiting means equal turnaround too (turnaround is waiting plus the same
    // bursts), so response time is the tie-breaker that can tell algorithms apart.
    return a.metrics.avgResponse < b.metrics.avgResponse - TIE_EPSILON;
}

static bool sameRank(const ComparisonResult& a, const ComparisonResult& b) {
    return !ranksBefore(a, b) && !ranksBefore(b, a);
}

int rankByWaiting(const ComparisonResult results[], int count, int order[]) {
    int ranked = 0;
    for (int i = 0; i < count; i++) {
        if (!results[i].ok) continue;
        // Insertion sort: shift worse results right until the new one fits.
        // A strict "ranks before" keeps equal results in their original order.
        int j = ranked - 1;
        while (j >= 0 && ranksBefore(results[i], results[order[j]])) {
            order[j + 1] = order[j];
            j--;
        }
        order[j + 1] = i;
        ranked++;
    }
    return ranked;
}

void printComparison(const ComparisonResult results[], int count) {
    if (count > MAX_COMPARED) {
        cout << "Comparison: " << count << " algorithms, the limit is " << MAX_COMPARED << "\n";
        return;
    }
    int nameWidth = 9; // length of "Algorithm"
    for (int i = 0; i < count; i++) {
        if ((int)results[i].name.size() > nameWidth) nameWidth = results[i].name.size();
    }
    nameWidth += 2;
    ios::fmtflags oldFlags = cout.flags();
    streamsize oldPrecision = cout.precision();

    cout << "\n" << left << setw(nameWidth) << "Algorithm" << right << setw(10) << "Avg wait" << setw(10)
         << "Avg TAT" << setw(10) << "Avg resp" << setw(11) << "CPU util" << setw(12) << "Throughput"
         << "\n";
    cout << fixed << setprecision(2);
    for (int i = 0; i < count; i++) {
        cout << left << setw(nameWidth) << results[i].name << right;
        if (!results[i].ok) {
            cout << setw(10) << "failed" << "\n";
            continue;
        }
        const Metrics& m = results[i].metrics;
        cout << setw(10) << m.avgWaiting << setw(10) << m.avgTurnaround << setw(10) << m.avgResponse
             << setw(10) << m.cpuUtilization << "%" << setw(12) << m.throughput << "\n";
    }

    int order[MAX_COMPARED];
    int ranked = rankByWaiting(results, count, order);
    if (ranked == 0) {
        cout << "\nNo algorithm finished, so there is no ranking\n";
        cout.flags(oldFlags);
        cout.precision(oldPrecision);
        return;
    }

    cout << "\nRanking by average waiting time (ties: lower average response)\n";
    int place = 1;
    for (int r = 0; r < ranked; r++) {
        // Equal results share a place, like 1, 2, 2, 4.
        if (r > 0 && !sameRank(results[order[r]], results[order[r - 1]])) place = r + 1;
        const ComparisonResult& result = results[order[r]];
        cout << place << ". " << result.name << "  (waiting " << result.metrics.avgWaiting << ", response "
             << result.metrics.avgResponse << ")\n";
    }

    const ComparisonResult& best = results[order[0]];
    int tied = 1;
    while (tied < ranked && sameRank(results[order[tied]], best)) tied++;
    if (tied == 1) {
        cout << "\nBest: " << best.name << ", with the lowest average waiting time of "
             << best.metrics.avgWaiting << "\n";
    } else {
        cout << "\nBest: a tie between ";
        for (int r = 0; r < tied; r++) {
            if (r > 0) cout << (r == tied - 1 ? " and " : ", ");
            cout << results[order[r]].name;
        }
        cout << ", each with an average waiting time of " << best.metrics.avgWaiting << "\n";
    }
    cout.flags(oldFlags);
    cout.precision(oldPrecision);
}
