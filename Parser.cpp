#include "Parser.h"

#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>

using namespace std;

// Reads one "pid arrival burst priority" line into p.
// Returns false and sets error to the reason if the line is not valid.
static bool parseProcessLine(const string& line, Process& p, string& error) {
    istringstream in(line);
    int pid, arrival, burst, priority;
    string extra;
    if (!(in >> pid >> arrival >> burst >> priority) || (in >> extra)) {
        error = "expected 4 whole numbers: pid arrival burst priority";
        return false;
    }
    // PID -1 marks idle time in the Gantt chart, so PIDs must be 0 or more.
    if (pid < 0 || arrival < 0 || burst < 1 || priority < 0) {
        error = "pid, arrival and priority must be 0 or more, burst must be 1 or more";
        return false;
    }
    p = Process(pid, arrival, burst, priority);
    return true;
}

static bool pidTaken(const Process procs[], int count, int pid) {
    for (int i = 0; i < count; i++) {
        if (procs[i].pid == pid) return true;
    }
    return false;
}

int loadProcessesFromFile(const string& path, Process out[], int maxCount) {
    ifstream file(path);
    if (!file) {
        cout << "Could not open " << path << "\n";
        return -1;
    }

    int count = 0;
    int lineNumber = 0;
    bool seenText = false;
    string line;

    while (getline(file, line)) {
        lineNumber++;

        // Skip blank lines.
        size_t firstChar = line.find_first_not_of(" \t\r");
        if (firstChar == string::npos) continue;

        // Skip a header line such as "pid arrival burst priority" if it is the first line with text.
        bool isFirstTextLine = !seenText;
        seenText = true;
        if (isFirstTextLine && isalpha(static_cast<unsigned char>(line[firstChar]))) continue;

        Process p;
        string error;
        if (!parseProcessLine(line, p, error)) {
            cout << "Line " << lineNumber << ": " << error << "\n";
            return -1;
        }
        if (pidTaken(out, count, p.pid)) {
            cout << "Line " << lineNumber << ": PID " << p.pid << " appears twice\n";
            return -1;
        }
        if (count == maxCount) {
            cout << "Line " << lineNumber << ": too many processes, the limit is " << maxCount << "\n";
            return -1;
        }

        out[count] = p;
        count++;
    }

    if (count == 0) {
        cout << path << " has no processes\n";
        return -1;
    }
    return count;
}

int readProcessesFromConsole(Process out[], int maxCount) {
    string line;

    int n = 0;
    while (true) {
        cout << "How many processes (1-" << maxCount << ")? ";
        if (!getline(cin, line)) {
            cout << "\nInput ended early\n";
            return -1;
        }
        istringstream in(line);
        string extra;
        if ((in >> n) && !(in >> extra) && n >= 1 && n <= maxCount) break;
        cout << "Enter a whole number from 1 to " << maxCount << "\n";
    }

    cout << "Enter each process as: pid arrival burst priority\n";
    int count = 0;
    while (count < n) {
        cout << "Process " << (count + 1) << ": ";
        if (!getline(cin, line)) {
            cout << "\nInput ended early\n";
            return -1;
        }

        Process p;
        string error;
        if (!parseProcessLine(line, p, error)) {
            cout << error << ", try again\n";
            continue;
        }
        if (pidTaken(out, count, p.pid)) {
            cout << "PID " << p.pid << " is already used, try again\n";
            continue;
        }

        out[count] = p;
        count++;
    }
    return count;
}
