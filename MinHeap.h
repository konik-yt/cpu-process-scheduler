#pragma once

#include "Process.h"
#include "Parser.h"

// What the heap orders processes by. Ties are broken by earlier arrival, then lower PID.
enum HeapKey {
    BY_BURST,      // shortest burst time first (SJF)
    BY_REMAINING,  // shortest remaining time first (SRTF)
    BY_PRIORITY    // lowest priority number first (Priority scheduling)
};

// A binary min-heap of process indices, used as the ready queue.
// It stores indices into a Process array, not copies, so the schedulers
// can update the processes directly.
class MinHeap {
public:
    MinHeap(const Process procs[], HeapKey key);

    void push(int index);
    int pop();          // removes and returns the index with the smallest key
    int top() const;    // returns the smallest index without removing it
    bool isEmpty() const { return size == 0; }
    int getSize() const { return size; }

private:
    const Process* procs;
    HeapKey key;
    int data[MAX_PROCESSES];
    int size;

    bool less(int a, int b) const;  // true if process a should run before process b
    void siftUp(int pos);
    void siftDown(int pos);
};
