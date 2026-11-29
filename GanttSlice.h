#pragma once

#include "Parser.h"

// One block of the Gantt chart: process pid ran from start to end.
// pid is -1 when the CPU was idle.
struct GanttSlice {
    int pid;
    int start;
    int end;
};

// Enough room for every process plus an idle gap before each, plus preemptions.
const int MAX_GANTT_SLICES = 4 * MAX_PROCESSES;
