# Algorithms: FCFS, SJF and SRTF

This section covers the three scheduling algorithms built on sorting and a min-heap: First Come First Serve (FCFS), Shortest Job First (SJF) and Shortest Remaining Time First (SRTF). It explains the data structures they use, how each algorithm works in our code, their time complexity, and how we tested them.

The code is in `Scheduler.cpp`, `MinHeap.h` / `MinHeap.cpp` and `TestScheduler.cpp`.

## 1. What every scheduler does

All three schedulers have the same signature:

```cpp
int runFCFS(Process procs[], int n, GanttSlice gantt[]);
int runSJF (Process procs[], int n, GanttSlice gantt[]);
int runSRTF(Process procs[], int n, GanttSlice gantt[]);
```

Each one:

1. Calls `reset()` on every process, so the same array can be run through several algorithms in a row. Comparison mode does not rely on this: it gives each algorithm its own copy of the processes, so the loaded workload never changes.
2. Simulates the CPU from time 0 until every process has finished.
3. Fills in `startTime` and `completionTime` for each process. The processes stay in their original order in `procs[]`.
4. Writes the timeline to `gantt[]` as a list of `GanttSlice {pid, start, end}` blocks, using `pid = -1` for idle time, and returns how many slices there are.

The metrics module then works out turnaround, waiting and response times from these results.

**Rule for ties.** When two processes are equal on the main key (arrival time for FCFS, burst or remaining time for SJF and SRTF), the one that arrived first goes first, and if they also arrived together, the lower PID goes first. The same rule is used everywhere, so every run gives one fixed answer that we can check in tests.

**Merging slices.** A helper, `addSlice`, joins a new block to the previous one when the same process (or idle time) continues without a break. This keeps the Gantt chart short: if SRTF lets a process keep running after a new arrival, the chart shows one block instead of two.

## 2. Data structures

### 2.1 Sorting by arrival time

Every algorithm first needs the processes in order of arrival. `sortByArrival` does not move the processes themselves. It fills an array `order[]` with the indices `0..n-1` and sorts the indices by arrival time, then PID.

We used **insertion sort** because:

- it is **stable**, so the tie rule is easy to keep;
- the number of processes is at most `MAX_PROCESSES` (100), so its O(n²) worst case is fast enough;
- workload files are usually already written in arrival order, and on sorted input insertion sort takes only O(n).

### 2.2 Min-heap (priority queue)

SJF and SRTF need to find the shortest waiting process again and again. Searching the whole ready list each time would take O(n) per choice. A **binary min-heap** brings this down to O(log n).

Our `MinHeap` class:

- **Stores indices, not copies.** It holds indices into the `procs[]` array. A scheduler can then update a process (for example its remaining time) directly, and the heap always sees the current values.
- **Is an array.** It is a complete binary tree kept in `int data[MAX_PROCESSES]`. For the node at position `i`, the parent is at `(i - 1) / 2` and the children are at `2i + 1` and `2i + 2`. The smallest element is always at `data[0]`.
- **Has two orderings.** `BY_BURST` (used by SJF) compares burst time, and `BY_REMAINING` (used by SRTF) compares remaining time. Both then use the tie rule from section 1.

| Operation | How it works | Time |
|---|---|---|
| `push(index)` | Put the new index at the end, then **sift up**: swap it with its parent while it is smaller. | O(log n) |
| `pop()` | Take `data[0]`, move the last element to the root, then **sift down**: swap it with its smaller child while that child is smaller. | O(log n) |
| `top()` | Read `data[0]` without removing it. | O(1) |
| `isEmpty()`, `getSize()` | Read the stored size. | O(1) |

Each process is in the heap at most once at any time, so the heap never needs more than `MAX_PROCESSES` slots.

## 3. First Come First Serve (FCFS)

**Idea.** Processes run in the order they arrive. Each one runs to completion without being interrupted.

**How our code does it.**

1. Sort the indices by arrival time (section 2.1).
2. Go through them in order, keeping a clock `time`, which starts at 0.
3. If the next process hasn't arrived yet (`time < arrivalTime`), add an idle slice and move the clock forward to its arrival.
4. Set `startTime = time`, add the burst time to the clock, and set `completionTime` to the new clock value.

**Complexity.** The sort takes O(n²) in the worst case and the single pass takes O(n). No heap is needed.

**Strengths and weaknesses.** FCFS is simple and fair in the sense that every process eventually runs, so none starves. However, short jobs that arrive behind a long one have to wait for it. This is called the **convoy effect**, and it makes the average waiting time high, as the example in section 6 shows.

## 4. Shortest Job First (SJF, non-preemptive)

**Idea.** Whenever the CPU becomes free, run the process that has already arrived and has the shortest burst time. Once a process starts, it runs to completion.

**How our code does it.**

1. Sort the indices by arrival time, and create a heap ordered `BY_BURST`.
2. Repeat until all processes have finished:
   - push every process that has arrived by the current time onto the heap;
   - if the heap is empty, the CPU is idle: add an idle slice up to the next arrival and move the clock there;
   - otherwise, pop the process with the shortest burst and run it to completion.

A process that arrives while another one is running is only pushed onto the heap after the running process finishes. That is exactly what makes SJF non-preemptive.

**Complexity.** Each process is pushed once and popped once, so the heap work is O(n log n), and the sort takes O(n²) in the worst case.

**Strengths and weaknesses.** Among non-preemptive algorithms, SJF gives the lowest average waiting time when every process arrives at the same time. It has two drawbacks. First, a real operating system doesn't know burst times in advance and would have to estimate them. Second, a long job can **starve** if shorter jobs keep arriving.

## 5. Shortest Remaining Time First (SRTF, preemptive SJF)

**Idea.** The CPU always runs the arrived process with the least time left. If a new process arrives that needs less time than what the running process still has left, the running process is preempted and goes back to waiting.

**How our code does it.** Stepping the clock one unit at a time would work, but it is slow when burst times are large. We use an observation instead: **the shortest process can only change when a new process arrives**, because remaining times only go down while a process runs. So each step of the loop is:

1. Push every process that has arrived by the current time onto a heap ordered `BY_REMAINING`.
2. If the heap is empty, add an idle slice and move the clock to the next arrival.
3. Otherwise, pop the process with the least remaining time. If it has never run before, set its `startTime`.
4. Run it until it **finishes** or until the **next arrival**, whichever comes first, and subtract that amount from its remaining time.
5. If it has finished, set `completionTime`. If not, push it back onto the heap.

The process is taken out of the heap while it runs, so changing its remaining time never breaks the heap order. When it goes back in, the heap compares it with the new arrival. If the new arrival is shorter, it runs next, which is a preemption. If the two are equal, the process that was already running wins, because it arrived earlier. This means an arrival that only ties with the running process does not cause a needless switch.

**Complexity.** Each pass of the loop ends at a completion (n of them), at an arrival (at most n), or after an idle gap (at most n). So the loop runs O(n) times, and each pass does O(log n) heap work, giving O(n log n) in total, plus the O(n²) worst case for the sort.

**Strengths and weaknesses.** SRTF gives the lowest average waiting time of the three, and short jobs get a fast response. Like SJF, it needs to know burst times in advance and can starve long jobs. In a real system, every preemption would also cost a context switch, which our simulation does not count.

## 6. Worked example

This is the workload in `samples/basic.txt`:

| PID | Arrival | Burst |
|---|---|---|
| 1 | 0 | 8 |
| 2 | 1 | 4 |
| 3 | 2 | 9 |
| 4 | 3 | 5 |

These are the timelines our program printed:

| Algorithm | Gantt chart |
|---|---|
| FCFS | `[P1 0-8] [P2 8-12] [P3 12-21] [P4 21-26]` |
| SJF | `[P1 0-8] [P2 8-12] [P4 12-17] [P3 17-26]` |
| SRTF | `[P1 0-1] [P2 1-5] [P4 5-10] [P1 10-17] [P3 17-26]` |

And these are the average times:

| Algorithm | Avg waiting | Avg turnaround | Avg response |
|---|---|---|---|
| FCFS | 8.75 | 15.25 | 8.75 |
| SJF | 7.75 | 14.25 | 7.75 |
| SRTF | **6.50** | **13.00** | **4.25** |

**What the numbers show:**

- **FCFS** runs P3 (burst 9) before P4 (burst 5) only because P3 arrived first. As a result, P4 waits 18 units. This is the convoy effect.
- **SJF** has to start P1 at time 0, since nothing else has arrived yet. After that it picks P2 (4), then P4 (5), then P3 (9). Moving P4 ahead of P3 lowers the average waiting time by one unit.
- **SRTF** preempts P1 at time 1, when P2 arrives needing 4 units while P1 still has 7 left. This gives P2 and P4 almost no waiting time. P1's waiting time goes up from 0 to 9, but the average still drops to 6.50, and the average response time drops to 4.25.

All three algorithms finish at time 26 with 100% CPU use, because the CPU is never idle in this workload. The algorithms only change the order in which the processes run.

## 7. Edge cases and testing

`TestScheduler.cpp` contains 29 tests. Each one compares the full Gantt chart and every process's start and completion time against values we worked out by hand, then prints PASS or FAIL.

| Edge case | What we expect | Tested for |
|---|---|---|
| Same arrival time | Ties go to the lower PID; FCFS ignores burst length | FCFS, SJF, SRTF |
| Idle CPU gaps | An idle slice before the first arrival and between jobs | FCFS, SJF, SRTF |
| Arrival exactly when a process finishes | The new process is considered immediately, with no idle slice | FCFS, SJF, SRTF |
| Input not in arrival order | Same result as sorted input | FCFS, SJF |
| Shorter job arrives mid-run | SJF keeps running the current job; SRTF preempts | SJF, SRTF |
| Chain of preemptions | Each shorter arrival takes over, and the preempted job resumes in the right order | SRTF |
| Tie with the running process | No preemption | SRTF |
| Longer job arrives mid-run | The running job continues as one unbroken slice | SRTF |
| Single process | One slice, with an idle slice before it if it arrives late | FCFS, SJF, SRTF |
| Running twice on the same array | Same result, because `reset()` works | FCFS, SJF, SRTF |

The heap is also tested on its own: pop order, the tie rule, the `BY_REMAINING` ordering, and a mix of pushes and pops.

To check that the tests can actually fail, we deliberately ran them against the wrong algorithm. Running the SJF tests against FCFS made 5 of them fail, and running the SRTF tests against SJF made every preemption test fail.

## 8. Summary

| | FCFS | SJF | SRTF |
|---|---|---|---|
| Preemptive | No | No | Yes |
| Chooses by | Arrival time | Shortest burst | Shortest remaining time |
| Data structure | Sorted index array | Sorted array + min-heap | Sorted array + min-heap |
| Time (n processes) | O(n²) sort + O(n) | O(n²) sort + O(n log n) | O(n²) sort + O(n log n) |
| Can starve a process | No | Yes | Yes |
| Avg waiting on `basic.txt` | 8.75 | 7.75 | 6.50 |
