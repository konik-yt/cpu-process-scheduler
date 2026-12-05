#include <iostream>

#include "Menu.h"

using namespace std;

// Usage: scheduler <workload file>
int main(int argc, char* argv[]) {
    if (argc != 2) {
        cout << "Usage: " << argv[0] << " <workload file>\n";
        return 1;
    }
    return runMenu(argv[1]);
}
