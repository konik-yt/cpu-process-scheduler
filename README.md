# cpu-process-scheduler

A CPU process scheduling simulator written in C++ for CS-222 Data Structures & Algorithms.

## Build

```
g++ -std=c++17 -Wall -o scheduler main.cpp Menu.cpp Parser.cpp Scheduler.cpp MinHeap.cpp Metrics.cpp
```

## Run

Pass a workload file:

```
./scheduler samples/basic.txt
```

A menu then lets you run FCFS, SJF, SRTF or Round Robin (it asks for the time quantum) on the workload, show the loaded processes or load another file. Each run prints the timeline and the metrics.

A workload file has one process per line: `pid arrival burst priority`, separated by spaces or commas, so CSV files work too. PIDs must be 0 or more. An optional header line and blank lines are skipped. See `samples/` for examples.

## Tests

```
g++ -std=c++17 -o testqueue TestQueue.cpp && ./testqueue
g++ -std=c++17 -o testmetrics TestMetrics.cpp Metrics.cpp && ./testmetrics
g++ -std=c++17 -o testrr TestRR.cpp Scheduler.cpp MinHeap.cpp Metrics.cpp && ./testrr
g++ -std=c++17 -o testscheduler TestScheduler.cpp Scheduler.cpp MinHeap.cpp Parser.cpp && ./testscheduler
```