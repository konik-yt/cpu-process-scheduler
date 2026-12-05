#pragma once

#include <string>

#include "Process.h"

const int MAX_PROCESSES = 100;

// Loads processes from a text file into out[]. Each line holds four numbers
// separated by spaces: pid arrival burst priority
// Returns the number of processes loaded, or -1 if the file has a problem.
int loadProcessesFromFile(const std::string& path, Process out[], int maxCount);

// Reads processes typed at the console into out[]. Asks how many there are,
// then reads one "pid arrival burst priority" line per process. A bad line is
// asked for again. Returns the number of processes read, or -1 if input ends early.
int readProcessesFromConsole(Process out[], int maxCount);
