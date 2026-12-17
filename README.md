# cpu-process-scheduler

A CPU process scheduling simulator written in C++ for CS-222 Data Structures & Algorithms.

## Build

```
g++ -std=c++17 -Wall -o scheduler main.cpp Menu.cpp Parser.cpp Scheduler.cpp MinHeap.cpp Metrics.cpp Gantt.cpp Compare.cpp Export.cpp
```

## Run

Pass a workload file:

```
./scheduler samples/basic.txt
```

A menu then lets you run FCFS, SJF, SRTF, Round Robin (it asks for the time quantum) or Priority (non-preemptive and preemptive; a lower number is a higher priority) on the workload, compare all of them, show the loaded processes or load another file. Each run prints the timeline, a Gantt chart and the metrics.

Each run is also saved to `runs/last-run.json`, and the next run replaces it.
To see it as a Gantt chart, open `web/index.html` in a browser, click Choose file and pick `runs/last-run.json`.

For a menu in the browser that runs the scheduler for you, build it, run `python web/server.py` and open http://localhost:8000/.
The workloads and algorithms that menu offers come from `web/menu.json`, which lists each algorithm by its console menu number.

### Comparison mode

Choose "Compare all algorithms" to run every algorithm in the menu on the loaded workload. It asks once for the Round Robin time quantum, runs each algorithm on its own copy of the processes, and prints one row per algorithm with the average waiting, turnaround (TAT) and response time, CPU utilization and throughput. It then ranks the algorithms by average waiting time (ties go to the lower average response time) and names the best one. On `samples/basic.txt` with a quantum of 2:

```
Algorithm                    Avg wait   Avg TAT  Avg resp   CPU util  Throughput
FCFS                             8.75     15.25      8.75    100.00%        0.15
SJF (non-preemptive)             7.75     14.25      7.75    100.00%        0.15
SRTF (preemptive SJF)            6.50     13.00      4.25    100.00%        0.15
Round Robin (q=2)               12.75     19.25      2.00    100.00%        0.15
Priority (non-preemptive)        7.75     14.25      7.75    100.00%        0.15
Priority (preemptive)            6.50     13.00      4.25    100.00%        0.15

Ranking by average waiting time (ties: lower average response)
1. SRTF (preemptive SJF)  (waiting 6.50, response 4.25)
1. Priority (preemptive)  (waiting 6.50, response 4.25)
3. SJF (non-preemptive)  (waiting 7.75, response 7.75)
3. Priority (non-preemptive)  (waiting 7.75, response 7.75)
5. FCFS  (waiting 8.75, response 8.75)
6. Round Robin (q=2)  (waiting 12.75, response 2.00)

Best: a tie between SRTF (preemptive SJF) and Priority (preemptive), each with an average waiting time of 6.50
```

A new algorithm joins the comparison once it has a line in the `ALGORITHMS` table in `Menu.cpp`.

A workload file has one process per line: `pid arrival burst priority`, separated by spaces or commas, so CSV files work too. PIDs must be 0 or more. An optional header line and blank lines are skipped. See `samples/` for examples.

## Tests

```
g++ -std=c++17 -o testqueue TestQueue.cpp && ./testqueue
g++ -std=c++17 -o testmetrics TestMetrics.cpp Metrics.cpp && ./testmetrics
g++ -std=c++17 -o testrr TestRR.cpp Scheduler.cpp MinHeap.cpp Metrics.cpp && ./testrr
g++ -std=c++17 -o testscheduler TestScheduler.cpp Scheduler.cpp MinHeap.cpp Parser.cpp && ./testscheduler
g++ -std=c++17 -o testpriority TestPriority.cpp Scheduler.cpp MinHeap.cpp Metrics.cpp && ./testpriority
g++ -std=c++17 -o testcompare TestCompare.cpp Compare.cpp Scheduler.cpp MinHeap.cpp Metrics.cpp && ./testcompare
g++ -std=c++17 -o testoutput TestOutput.cpp Gantt.cpp && ./testoutput
```