#include <iostream>
#include "Process.h"
#include "CircularQueue.h"
using namespace std;
int main(){
    CircularQueue<int> q;
    int x;
    q.enque(1);
    q.enque(2);
    q.enque(3);
    q.display();
    cout<<"\n";
    q.rotate();
    q.display();
    cout<<"\n";
    q.dequeue(x);
    cout<<"Dequeued "<<x<<" ";
    q.display();
    cout<<"\n";
    q.dequeue(x);
    q.dequeue(x);
    cout<<"Empty: "<<q.isEmpty()<<"\n";
    cout<<"Dequeue on empty: "<<q.dequeue(x)<<"\n";
    q.enque(7);
    q.display();
    cout<<"\n";
    Process procs[3]={Process(1,0,5,2),Process(2,1,3,1),Process(3,2,1,3)};
    CircularQueue<Process*> rr;
    Process* p;
    for(int i=0;i<3;i++){
        rr.enque(&procs[i]);
    }
    rr.displayPid();
    cout<<"\n";
    int quantum = 2;
    int time = 0;
    while(!rr.isEmpty()){ // mini round robin, all arrive at 0 here
        rr.dequeue(p);
        int ran = p->remainingTime < quantum ? p->remainingTime : quantum;
        cout<<"P"<<p->pid<<" "<<time<<"-"<<time+ran<<"\n";
        time += ran;
        p->remainingTime -= ran;
        if(p->remainingTime > 0){
            rr.enque(p);
        }
    }
    return 0;
}
