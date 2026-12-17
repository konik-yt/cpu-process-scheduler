#include "Gantt.h"
#include <string>
using namespace std;
static const int MAX_ROW_WIDTH = 78;
static string labelOf(const GanttSlice& s) {
    if (s.pid == -1) return "idle";
    return "P" + to_string(s.pid);
}
// Width of one block including its left bar. Longer slices get wider, up to a limit.
static int cellWidth(const GanttSlice& s) {
    int width = (int)labelOf(s).size() + 3; // bar, a space each side
    int duration = s.end - s.start;
    int scaled = (duration > 8 ? 8 : duration) + 1;
    int timeDigits = (int)to_string(s.start).size() + 1;
    if (scaled > width) width = scaled;
    if (timeDigits > width) width = timeDigits;
    return width;
}
static string center(const string& text, int width) {
    int spare = width - (int)text.size();
    int left = spare / 2;
    return string(left, ' ') + text + string(spare - left, ' ');
}
// Prints slices first..last-1 as one row: the bars, then the time under each bar.
static void printRow(const GanttSlice gantt[], int first, int last, ostream& out) {
    string bars;
    string times;
    for (int i = first; i < last; i++) {
        int width = cellWidth(gantt[i]);
        bars += "|" + center(labelOf(gantt[i]), width - 1);
        string t = to_string(gantt[i].start);
        times += t + string(width - t.size(), ' ');
    }
    bars += "|";
    times += to_string(gantt[last - 1].end);
    out << bars << "\n" << times << "\n";
}
void printGanttChart(const GanttSlice gantt[], int count, ostream& out) {
    int first = 0;
    while (first < count) {
        int last = first;
        int used = 0;
        while (last < count) {
            int width = cellWidth(gantt[last]);
            int endDigits = (int)to_string(gantt[last].end).size();
            if (last > first && used + width + 1 + endDigits > MAX_ROW_WIDTH) break;
            used += width;
            last++;
        }
        printRow(gantt, first, last, out);
        first = last;
        if (first < count) out << "\n";
    }
}
