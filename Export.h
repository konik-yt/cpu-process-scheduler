#pragma once

#include <string>

#include "GanttSlice.h"
#include "Metrics.h"

// Writes one run to a JSON file that web/index.html can show:
// the algorithm name, every Gantt slice, the per-process metrics and the averages.
// Creates the file's folder if it does not exist and replaces an older file.
// Returns false (and prints why) if the file could not be written.
bool exportRun(const std::string& algorithmName, const GanttSlice gantt[], int count, const Metrics& metrics,
               const std::string& path = "runs/last-run.json");
