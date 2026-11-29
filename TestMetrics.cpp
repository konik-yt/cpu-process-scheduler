#include <iostream>
#include "Metrics.h"
using namespace std;
int main(){
    Process procs[3]={Process(1,0,5,2),Process(2,1,3,1),Process(3,2,1,3)};
    Metrics mt;
    cout<<"FCFS (expect waiting 0 4 6, avg 3.33)\n";
    TimeSlice fcfs[3]={TimeSlice(1,0,5),TimeSlice(2,5,8),TimeSlice(3,8,9)};
    if(calculateMetrics(procs,3,fcfs,3,mt)){
        printMetrics(mt);
    }
    cout<<"\nRound Robin q=2 (expect waiting 4 4 2, response 0 1 2)\n";
    TimeSlice rr[6]={TimeSlice(1,0,2),TimeSlice(2,2,4),TimeSlice(3,4,5),TimeSlice(1,5,7),TimeSlice(2,7,8),TimeSlice(1,8,9)};
    if(calculateMetrics(procs,3,rr,6,mt)){
        printMetrics(mt);
    }
    cout<<"\nIdle gap (expect utilization 57.14%, throughput 0.29)\n";
    Process gap[2]={Process(1,0,2,1),Process(2,5,2,1)};
    TimeSlice gs[2]={TimeSlice(1,0,2),TimeSlice(2,5,7)};
    if(calculateMetrics(gap,2,gs,2,mt)){
        printMetrics(mt);
    }
    cout<<"\nBad timeline (expect an error message)\n";
    TimeSlice bad[2]={TimeSlice(1,0,5),TimeSlice(2,5,8)};
    cout<<calculateMetrics(procs,3,bad,2,mt)<<"\n";
    return 0;
}
