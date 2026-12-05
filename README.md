# cpu-process-scheduler

A CPU process scheduling simulator written in C++ for CS-222 Data Structures & Algorithms.

## Build

```
g++ -std=c++17 -Wall -o scheduler main.cpp Parser.cpp Scheduler.cpp MinHeap.cpp Metrics.cpp
```

## Run

Load a workload from a file:

```
./scheduler samples/basic.txt
```

Or run it with no file and type the processes in when asked:

```
./scheduler
```

A workload file has one process per line: `pid arrival burst priority`. An optional header line and blank lines are skipped. See `samples/` for examples.

## Tests

```
g++ -std=c++17 -o testqueue TestQueue.cpp && ./testqueue
g++ -std=c++17 -o testmetrics TestMetrics.cpp Metrics.cpp && ./testmetrics
```
