#include "Export.h"

#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>

using namespace std;

// Puts text in double quotes for JSON. A quote or backslash inside it gets a backslash first.
static string jsonString(const string& text) {
    string quoted = "\"";
    for (char c : text) {
        if (c == '"' || c == '\\') quoted += '\\';
        quoted += c;
    }
    return quoted + "\"";
}

bool exportRun(const string& algorithmName, const GanttSlice gantt[], int count, const Metrics& metrics,
               const string& path) {
    // ofstream cannot create folders, so make runs/ first if it is missing.
    filesystem::path folder = filesystem::path(path).parent_path();
    error_code error;
    if (!folder.empty()) filesystem::create_directories(folder, error);

    ofstream out(path); // opening with ofstream empties the old file
    if (!out) {
        cout << "Export: could not write " << path << "\n";
        return false;
    }

    out << "{\n";
    out << "  \"algorithm\": " << jsonString(algorithmName) << ",\n";

    // One object per slice. pid -1 means the CPU was idle.
    out << "  \"slices\": [\n";
    for (int i = 0; i < count; i++) {
        out << "    {\"pid\": " << gantt[i].pid << ", \"start\": " << gantt[i].start << ", \"end\": " << gantt[i].end
            << "}";
        if (i < count - 1) out << ","; // JSON allows no comma after the last item
        out << "\n";
    }
    out << "  ],\n";

    out << "  \"processes\": [\n";
    for (int i = 0; i < metrics.count; i++) {
        const ProcessMetrics& p = metrics.per[i];
        out << "    {\"pid\": " << p.pid << ", \"completion\": " << p.completion << ", \"turnaround\": " << p.turnaround
            << ", \"waiting\": " << p.waiting << ", \"response\": " << p.response << "}";
        if (i < metrics.count - 1) out << ",";
        out << "\n";
    }
    out << "  ],\n";

    out << fixed << setprecision(2);
    out << "  \"averages\": {\"waiting\": " << metrics.avgWaiting << ", \"turnaround\": " << metrics.avgTurnaround
        << ", \"response\": " << metrics.avgResponse << "}\n";
    out << "}\n";

    if (!out) {
        cout << "Export: writing " << path << " failed\n";
        return false;
    }
    return true;
}
