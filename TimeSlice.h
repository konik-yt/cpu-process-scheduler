#pragma once
const int MAX_SLICES = 1000;
struct TimeSlice{
    int pid;
    int start;
    int end;
    TimeSlice(){
        pid = 0;
        start = 0;
        end = 0;
    }
    TimeSlice(int p, int s, int e){
        pid = p;
        start = s;
        end = e;
    }
};
