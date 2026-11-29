#include "Metrics.h"
#include <iostream>
#include <iomanip>
using namespace std;
bool calculateMetrics(const Process procs[], int n, const GanttSlice slices[], int m, Metrics& out){
    if(n <= 0 || n > MAX_PROCESSES || m <= 0){
        cout<<"Metrics: no processes or empty timeline\n";
        return false;
    }
    int busy = 0;
    int lastEnd = 0;
    int firstArrival = procs[0].arrivalTime;
    double sumW = 0, sumT = 0, sumR = 0;
    for(int i=0;i<m;i++){
        if(slices[i].end <= slices[i].start){
            cout<<"Metrics: slice "<<i<<" is empty or backwards\n";
            return false;
        }
        if(slices[i].pid == -1){ // idle time is not busy time
            continue;
        }
        busy += slices[i].end - slices[i].start;
        if(slices[i].end > lastEnd){
            lastEnd = slices[i].end;
        }
    }
    for(int i=0;i<n;i++){
        const Process& p = procs[i];
        int first = -1, last = -1, ran = 0;
        for(int j=0;j<m;j++){
            if(slices[j].pid != p.pid){
                continue;
            }
            if(first == -1 || slices[j].start < first){
                first = slices[j].start;
            }
            if(slices[j].end > last){
                last = slices[j].end;
            }
            ran += slices[j].end - slices[j].start;
        }
        if(first == -1){
            cout<<"Metrics: P"<<p.pid<<" never ran\n";
            return false;
        }
        if(ran != p.burstTime){
            cout<<"Metrics: P"<<p.pid<<" ran "<<ran<<" but needs "<<p.burstTime<<"\n";
            return false;
        }
        if(first < p.arrivalTime){
            cout<<"Metrics: P"<<p.pid<<" started before it arrived\n";
            return false;
        }
        out.per[i].pid = p.pid;
        out.per[i].completion = last;
        out.per[i].turnaround = last - p.arrivalTime;
        out.per[i].waiting = out.per[i].turnaround - p.burstTime;
        out.per[i].response = first - p.arrivalTime;
        sumW += out.per[i].waiting;
        sumT += out.per[i].turnaround;
        sumR += out.per[i].response;
        if(p.arrivalTime < firstArrival){
            firstArrival = p.arrivalTime;
        }
    }
    int total = lastEnd - firstArrival; // time from first arrival to last finish
    out.count = n;
    out.avgWaiting = sumW / n;
    out.avgTurnaround = sumT / n;
    out.avgResponse = sumR / n;
    out.cpuUtilization = 100.0 * busy / total;
    out.throughput = (double)n / total;
    return true;
}
void printMetrics(const Metrics& mt){
    cout<<"PID  Completion  Turnaround  Waiting  Response\n";
    for(int i=0;i<mt.count;i++){
        cout<<setw(3)<<mt.per[i].pid<<setw(12)<<mt.per[i].completion<<setw(12)<<mt.per[i].turnaround<<setw(9)<<mt.per[i].waiting<<setw(10)<<mt.per[i].response<<"\n";
    }
    cout<<fixed<<setprecision(2);
    cout<<"Avg waiting:    "<<mt.avgWaiting<<"\n";
    cout<<"Avg turnaround: "<<mt.avgTurnaround<<"\n";
    cout<<"Avg response:   "<<mt.avgResponse<<"\n";
    cout<<"CPU utilization: "<<mt.cpuUtilization<<"%\n";
    cout<<"Throughput:      "<<mt.throughput<<"\n";
}
