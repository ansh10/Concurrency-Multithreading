#ifndef SIMULATOR_H
#define SIMULATOR_H

#include <vector>
#include <memory>
#include <chrono>
#include "general.h"
#include "protocol.h"

class Simulator {
public:
    Simulator(int numGenerals, int numTraitors);
    
    void run();
    void printResults();
    
private:
    int numGenerals;
    int numTraitors;
    std::vector<std::shared_ptr<General>> generals;
    std::unique_ptr<ByzantineProtocol> protocol;
    
    void initializeGenerals();
    void simulateOralMessages();
    void simulateLCAlgorithm();
    void printState(const std::string& phase);
};

#endif
