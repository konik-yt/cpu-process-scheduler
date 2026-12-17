#include <iostream>
#include "Scheduler.h"
#include "Metrics.h"
using namespace std;
int failures = 0;
void check(const char* name, int (*run)(Process[], int, GanttSlice[]), Process procs[], int n, const GanttSlice want[], int wantCount, double wantAvgWait){
    GanttSlice got[MAX_GANTT_SLICES];
    int m = run(procs, n, got);
    bool ok = (m == wantCount);
    for(int i=0;ok && i<m;i++){
        ok = got[i].pid == want[i].pid && got[i].start == want[i].start && got[i].end == want[i].end;
    }
    Metrics mt;
    if(ok){
        ok = calculateMetrics(procs, n, got, m, mt) && mt.avgWaiting > wantAvgWait - 0.001 && mt.avgWaiting < wantAvgWait + 0.001;
    }
    cout<<name<<": "<<(ok ? "PASS" : "FAIL")<<"  ";
    for(int i=0;i<m;i++){
        cout<<"P"<<got[i].pid<<" "<<got[i].start<<"-"<<got[i].end<<" | ";
    }
    cout<<"\n";
    if(!ok){
        failures++;
    }
}
int main(){
    Process a[4]={Process(1,0,8,3),Process(2,1,4,1),Process(3,2,9,4),Process(4,3,5,2)}; // samples/basic.txt
    GanttSlice np[4]={{1,0,8},{2,8,12},{4,12,17},{3,17,26}};
    check("non-preemptive basic (avg wait 7.75)", runPriority, a, 4, np, 4, 7.75);
    GanttSlice pre[5]={{1,0,1},{2,1,5},{4,5,10},{1,10,17},{3,17,26}};
    check("preemptive basic (avg wait 6.5)", runPriorityPreemptive, a, 4, pre, 5, 6.5);
    Process t[2]={Process(1,0,4,1),Process(2,1,2,1)};
    GanttSlice tie[2]={{1,0,4},{2,4,6}};
    check("equal priority does not preempt", runPriorityPreemptive, t, 2, tie, 2, 1.5);
    check("equal priority non-preemptive", runPriority, t, 2, tie, 2, 1.5);
    Process g[3]={Process(1,2,3,1),Process(2,4,2,2),Process(3,10,4,1)}; // samples/idle-gaps.txt
    GanttSlice gap[5]={{-1,0,2},{1,2,5},{2,5,7},{-1,7,10},{3,10,14}};
    check("idle gaps preemptive", runPriorityPreemptive, g, 3, gap, 5, 0.333);
    check("idle gaps non-preemptive", runPriority, g, 3, gap, 5, 0.333);
    Process s[1]={Process(7,3,4,2)};
    GanttSlice one[2]={{-1,0,3},{7,3,7}};
    check("single late process", runPriorityPreemptive, s, 1, one, 2, 0);
    Process u[3]={Process(1,0,3,5),Process(2,0,3,5),Process(3,0,3,1)}; // same arrival, same priority
    GanttSlice same[3]={{3,0,3},{1,3,6},{2,6,9}};
    check("same arrival: best priority, then lower PID", runPriority, u, 3, same, 3, 3.0);
    cout<<(failures == 0 ? "ALL PASSED" : "SOME FAILED")<<"\n";
    return failures;
}
