#include <iostream>
#include "Scheduler.h"
#include "Metrics.h"
using namespace std;
int failures = 0;
void check(const char* name, Process procs[], int n, int q, const GanttSlice want[], int wantCount){
    GanttSlice got[MAX_GANTT_SLICES];
    int m = runRR(procs, n, q, got);
    bool ok = (m == wantCount);
    for(int i=0;ok && i<m;i++){
        ok = got[i].pid == want[i].pid && got[i].start == want[i].start && got[i].end == want[i].end;
    }
    cout<<name<<": "<<(ok ? "PASS" : "FAIL")<<"  ";
    for(int i=0;i<m;i++){
        cout<<"P"<<got[i].pid<<" "<<got[i].start<<"-"<<got[i].end<<" | ";
    }
    cout<<"\n";
    if(!ok){
        failures++;
        return;
    }
    Metrics mt;
    if(m > 0 && !calculateMetrics(procs, n, got, m, mt)){
        cout<<"  metrics rejected this timeline\n";
        failures++;
    }
}
int main(){
    Process a[3]={Process(1,0,5,2),Process(2,1,3,1),Process(3,2,1,3)};
    GanttSlice w1[6]={{1,0,2},{2,2,4},{3,4,5},{1,5,7},{2,7,8},{1,8,9}};
    check("q=2 example", a, 3, 2, w1, 6);
    GanttSlice w2[3]={{1,0,5},{2,5,8},{3,8,9}};
    check("q=100 acts like FCFS", a, 3, 100, w2, 3);
    GanttSlice w3[8]={{1,0,1},{2,1,2},{1,2,3},{3,3,4},{2,4,5},{1,5,6},{2,6,7},{1,7,9}};
    check("q=1", a, 3, 1, w3, 8);
    Process g[2]={Process(1,0,2,1),Process(2,5,2,1)};
    GanttSlice w4[3]={{1,0,2},{-1,2,5},{2,5,7}};
    check("idle gap", g, 2, 2, w4, 3);
    Process s[2]={Process(1,0,4,1),Process(2,2,2,1)};
    GanttSlice w5[3]={{1,0,2},{2,2,4},{1,4,6}};
    check("arrival at quantum end goes first", s, 2, 2, w5, 3);
    check("quantum 0 rejected", a, 3, 0, NULL, -1);
    Process big[MAX_PROCESSES];
    for(int i=0;i<MAX_PROCESSES;i++){
        big[i] = Process(i+1,0,100,1);
    }
    check("too many slices rejected", big, MAX_PROCESSES, 1, NULL, -1);
    cout<<(failures == 0 ? "ALL PASSED" : "SOME FAILED")<<"\n";
    return failures;
}