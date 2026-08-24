#include <iostream>
#include "simulator.h"

int main() {
    int numGenerals = 7;
    int numTraitors = 2;
    
    Simulator sim(numGenerals, numTraitors);
    sim.run();
    
    return 0;
}
