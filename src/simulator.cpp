#include "simulator.h"
#include <iostream>
#include <iomanip>

Simulator::Simulator(int numGenerals, int numTraitors)
    : numGenerals(numGenerals), numTraitors(numTraitors),
      protocol(std::make_unique<ByzantineProtocol>(numGenerals, numTraitors)) {
    initializeGenerals();
}

void Simulator::initializeGenerals() {
    for (int i = 0; i < numGenerals; ++i) {
        generals.push_back(std::make_shared<General>(i, numGenerals, numTraitors));
    }
}

void Simulator::simulateOralMessages() {
    protocol->executeOralMessagesAlgorithm(generals);
}

void Simulator::simulateLCAlgorithm() {
    protocol->executeLCAlgorithm(generals);
}

void Simulator::printState(const std::string& phase) {
    std::cout << "\n=== " << phase << " ===" << std::endl;
    std::cout << "Generals: " << numGenerals << ", Traitors: " << numTraitors << std::endl;
}

void Simulator::run() {
    std::cout << "Starting Byzantine Generals Simulation" << std::endl;
    std::cout << "Total Generals: " << numGenerals << std::endl;
    std::cout << "Byzantine Traitors: " << numTraitors << std::endl;
    
    printState("Phase 1: Oral Messages Algorithm");
    simulateOralMessages();
    
    printState("Phase 2: Loyalty-Check Algorithm");
    simulateLCAlgorithm();
    
    printResults();
}

void Simulator::printResults() {
    std::cout << "\n=== RESULTS ===" << std::endl;
    
    for (int i = 0; i < numGenerals; ++i) {
        std::cout << "General " << i << ":" << std::endl;
        std::cout << "  Messages received: " << generals[i]->getReceivedMessages().size() << std::endl;
        std::cout << "  Final decision: " << protocol->getMajorityVote(i) << std::endl;
    }
    
    std::cout << "\nConsensus Reached: " << (protocol->isConsensusReached() ? "YES" : "NO") << std::endl;
}
