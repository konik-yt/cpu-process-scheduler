#include <iostream>
#include "Compare.h"
#include "Scheduler.h"
using namespace std;
int failures = 0;
void report(const char* name, bool ok){
    cout<<name<<": "<<(ok ? "PASS" : "FAIL")<<"\n";
    if(!ok){
        failures++;
    }
}
ComparisonResult made(const char* name, bool ok, double waiting, double turnaround){
    ComparisonResult r;
    r.name = name;
    r.ok = ok;
    r.metrics.count = 0;
    r.metrics.avgWaiting = waiting;
    r.metrics.avgTurnaround = turnaround;
    r.metrics.avgResponse = 0;
    r.metrics.cpuUtilization = 0;
    r.metrics.throughput = 0;
    return r;
}
bool sameOrder(const int got[], int gotCount, const int want[], int wantCount){
    if(gotCount != wantCount){
        return false;
    }
    for(int i=0;i<gotCount;i++){
        if(got[i] != want[i]){
            return false;
        }
    }
    return true;
}
static int timeQuantum = 2;
int runRoundRobin(Process procs[], int n, GanttSlice gantt[]){
    return runRR(procs, n, timeQuantum, gantt);
}
int main(){
    int order[MAX_COMPARED];

    ComparisonResult a[4]={made("A",true,8.75,15.25),made("B",true,7.75,14.25),made("C",true,6.5,13),made("D",true,12.75,19.25)};
    int w1[4]={2,1,0,3};
    report("ranks by average waiting", sameOrder(order, rankByWaiting(a,4,order), w1, 4));

    ComparisonResult b[3]={made("A",true,5,12),made("B",true,5,10),made("C",true,5,12)};
    int w2[3]={1,0,2};
    report("equal waiting: lower turnaround first, then table order", sameOrder(order, rankByWaiting(b,3,order), w2, 3));

    ComparisonResult c[3]={made("A",true,4,9),made("B",false,0,0),made("C",true,3,9)};
    int w3[2]={2,0};
    report("failed runs are left out", sameOrder(order, rankByWaiting(c,3,order), w3, 2));

    ComparisonResult d[1]={made("A",false,0,0)};
    report("nothing ranked when every run failed", rankByWaiting(d,1,order) == 0);

    // The same workload as samples/basic.txt.
    Process procs[4]={Process(1,0,8,3),Process(2,1,4,1),Process(3,2,9,4),Process(4,3,5,2)};
    procs[0].remainingTime = 0;
    procs[0].startTime = 99;
    SchedulerFunction runs[4]={runFCFS,runSJF,runSRTF,runRoundRobin};
    double wantWaiting[4]={8.75,7.75,6.5,12.75};
    ComparisonResult real[4];
    bool allOk = true;
    for(int i=0;i<4;i++){
        real[i].name = "run";
        real[i].ok = runOnCopy(runs[i], procs, 4, real[i].metrics);
        allOk = allOk && real[i].ok && real[i].metrics.avgWaiting == wantWaiting[i];
    }
    report("FCFS, SJF, SRTF, RR q=2 averages on basic.txt", allOk);
    report("caller's processes are not changed", procs[0].remainingTime == 0 && procs[0].startTime == 99 && procs[1].startTime == -1);
    int w4[4]={2,1,0,3};
    report("SRTF is best on basic.txt", sameOrder(order, rankByWaiting(real,4,order), w4, 4));

    timeQuantum = 0;
    Metrics unused;
    report("a failed scheduler is reported", !runOnCopy(runRoundRobin, procs, 4, unused));

    cout<<(failures == 0 ? "ALL PASSED" : "SOME FAILED")<<"\n";
    return failures;
}
