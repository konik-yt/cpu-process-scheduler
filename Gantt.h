#pragma once
#include <iostream>
#include "GanttSlice.h"
// Draws the timeline as a chart. Long timelines wrap onto several rows. For example:
// | P1 | idle | P2 |
// 0    3      6    8
void printGanttChart(const GanttSlice gantt[], int count, std::ostream& out = std::cout);
