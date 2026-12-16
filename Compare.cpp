#include "Compare.h"
#include <iomanip>
using namespace std;
static const double EPSILON = 1e-9;
// Returns -1 if a is better than b, 1 if worse, 0 if they tie on all three averages.
static int compareRows(const Metrics& a, const Metrics& b) {
    double da = a.avgWaiting - b.avgWaiting;
    if (da < -EPSILON) return -1;
    if (da > EPSILON) return 1;
    double dt = a.avgTurnaround - b.avgTurnaround;
    if (dt < -EPSILON) return -1;
    if (dt > EPSILON) return 1;
    double dr = a.avgResponse - b.avgResponse;
    if (dr < -EPSILON) return -1;
    if (dr > EPSILON) return 1;
    return 0;
}
void rankComparison(const ComparisonRow rows[], int count, int order[]) {
    for (int i = 0; i < count; i++) order[i] = i;
    for (int i = 1; i < count; i++) {
        int current = order[i];
        int j = i - 1;
        // Strictly better moves up, so equal rows keep their original order.
        while (j >= 0 && compareRows(rows[current].metrics, rows[order[j]].metrics) < 0) {
            order[j + 1] = order[j];
            j--;
        }
        order[j + 1] = current;
    }
}
void printComparison(const ComparisonRow rows[], int count, ostream& out) {
    int order[MAX_COMPARE_ROWS];
    rankComparison(rows, count, order);
    out << "Rank  " << left << setw(26) << "Algorithm" << right << setw(10) << "Avg wait" << setw(16) << "Avg turnaround"
        << setw(14) << "Avg response" << setw(10) << "CPU util" << setw(12) << "Throughput" << "\n";
    out << fixed << setprecision(2);
    for (int i = 0; i < count; i++) {
        const ComparisonRow& row = rows[order[i]];
        out << setw(4) << (i + 1) << "  " << left << setw(26) << row.name << right << setw(10) << row.metrics.avgWaiting
            << setw(16) << row.metrics.avgTurnaround << setw(14) << row.metrics.avgResponse
            << setw(9) << row.metrics.cpuUtilization << "%" << setw(12) << row.metrics.throughput << "\n";
    }
    out << "Ranked by average waiting time (ties: turnaround, then response).\n";
}
