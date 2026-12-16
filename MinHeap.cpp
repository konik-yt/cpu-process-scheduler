#include "MinHeap.h"

MinHeap::MinHeap(const Process procs[], HeapKey key) : procs(procs), key(key), size(0) {}

static int keyOf(const Process& p, HeapKey key) {
    if (key == BY_BURST) return p.burstTime;
    if (key == BY_REMAINING) return p.remainingTime;
    return p.priority;
}

bool MinHeap::less(int a, int b) const {
    const Process& p = procs[a];
    const Process& q = procs[b];
    int pKey = keyOf(p, key);
    int qKey = keyOf(q, key);
    if (pKey != qKey) return pKey < qKey;
    if (p.arrivalTime != q.arrivalTime) return p.arrivalTime < q.arrivalTime;
    return p.pid < q.pid;
}

void MinHeap::siftUp(int pos) {
    while (pos > 0) {
        int parent = (pos - 1) / 2;
        if (!less(data[pos], data[parent])) break;
        int temp = data[pos];
        data[pos] = data[parent];
        data[parent] = temp;
        pos = parent;
    }
}

void MinHeap::siftDown(int pos) {
    while (true) {
        int left = 2 * pos + 1;
        int right = left + 1;
        int smallest = pos;
        if (left < size && less(data[left], data[smallest])) smallest = left;
        if (right < size && less(data[right], data[smallest])) smallest = right;
        if (smallest == pos) break;
        int temp = data[pos];
        data[pos] = data[smallest];
        data[smallest] = temp;
        pos = smallest;
    }
}

void MinHeap::push(int index) {
    // Each process is in the heap at most once, so size never passes MAX_PROCESSES.
    data[size] = index;
    size++;
    siftUp(size - 1);
}

int MinHeap::pop() {
    int result = data[0];
    size--;
    if (size > 0) {
        data[0] = data[size];
        siftDown(0);
    }
    return result;
}

int MinHeap::top() const {
    return data[0];
}
