#include <iostream>
#include <sstream>
#include "Gantt.h"
#include "Compare.h"
using namespace std;
int failures = 0;
void expect(const char* name, bool ok){
    cout<<name<<": "<<(ok ? "PASS" : "FAIL")<<"\n";
    if(!ok){
        failures++;
    }
}
string chart(const GanttSlice g[], int n){
    ostringstream out;
    printGanttChart(g, n, out);
    return out.str();
}
ComparisonRow makeRow(const char* name, double wait, double turnaround, double response){
    ComparisonRow row;
    row.name = name;
    row.metrics.avgWaiting = wait;
    row.metrics.avgTurnaround = turnaround;
    row.metrics.avgResponse = response;
    return row;
}
int main(){
    GanttSlice two[2]={{1,0,3},{2,3,6}};
    expect("gantt: two slices", chart(two, 2) == "| P1 | P2 |\n0    3    6\n");
    GanttSlice idle[3]={{1,0,2},{-1,2,5},{2,5,7}};
    expect("gantt: idle block", chart(idle, 3) == "| P1 | idle | P2 |\n0    2      5    7\n");
    GanttSlice longOne[1]={{1,0,100}};
    expect("gantt: long slice is capped", chart(longOne, 1) == "|   P1   |\n0        100\n");
    GanttSlice many[30];
    for(int i=0;i<30;i++){
        many[i].pid = i % 2 + 1;
        many[i].start = i;
        many[i].end = i + 1;
    }
    string wrapped = chart(many, 30);
    istringstream lines(wrapped);
    string line;
    int rows = 0;
    bool fits = true;
    while(getline(lines, line)){
        if(line.size() > 78){
            fits = false;
        }
        if(!line.empty() && line[0] == '|'){
            rows++;
        }
    }
    expect("gantt: long timeline wraps to 78 columns", fits && rows == 2);
    expect("gantt: empty timeline prints nothing", chart(many, 0) == "");
    ComparisonRow rows4[4]={makeRow("A",5,9,2),makeRow("B",3,8,1),makeRow("C",3,7,4),makeRow("D",3,7,4)};
    int order[4];
    rankComparison(rows4, 4, order);
    expect("rank: waiting, then turnaround, then row order", order[0] == 2 && order[1] == 3 && order[2] == 1 && order[3] == 0);
    ostringstream table;
    printComparison(rows4, 4, table);
    string text = table.str();
    expect("table: best row listed first", text.find("C ") < text.find("B ") && text.find("B ") < text.find("A "));
    cout<<text;
    cout<<(failures == 0 ? "ALL PASSED" : "SOME FAILED")<<"\n";
    return failures;
}
