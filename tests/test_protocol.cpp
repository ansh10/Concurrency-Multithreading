#include <iostream>
#include <cassert>
#include "protocol.h"

void testConsensusWithoutTraitors() {
    int numGenerals = 4;
    int numTraitors = 0;
    
    ByzantineProtocol protocol(numGenerals, numTraitors);
    std::vector<std::shared_ptr<General>> generals;
    
    for (int i = 0; i < numGenerals; ++i) {
        generals.push_back(std::make_shared<General>(i, numGenerals, numTraitors));
    }
    
    protocol.executeOralMessagesAlgorithm(generals);
    protocol.executeLCAlgorithm(generals);
    
    assert(protocol.isConsensusReached());
    std::cout << "Test 1 Passed: Consensus with no traitors" << std::endl;
}

void testConsensusWithTraitors() {
    int numGenerals = 7;
    int numTraitors = 2;
    
    ByzantineProtocol protocol(numGenerals, numTraitors);
    std::vector<std::shared_ptr<General>> generals;
    
    for (int i = 0; i < numGenerals; ++i) {
        generals.push_back(std::make_shared<General>(i, numGenerals, numTraitors));
    }
    
    protocol.executeOralMessagesAlgorithm(generals);
    protocol.executeLCAlgorithm(generals);
    
    assert(protocol.isConsensusReached());
    std::cout << "Test 2 Passed: Consensus with traitors (3f+1 condition)" << std::endl;
}

void testMessagePassing() {
    General g1(0, 3, 1);
    General g2(1, 3, 1);
    
    Message msg;
    msg.senderId = 0;
    msg.command = "ATTACK";
    msg.round = 0;
    
    g1.sendMessage(msg);
    assert(g1.hasMessage());
    
    Message received = g1.receiveMessage();
    assert(received.senderId == 0);
    assert(received.command == "ATTACK");
    assert(!g1.hasMessage());
    
    std::cout << "Test 3 Passed: Message passing between generals" << std::endl;
}

int main() {
    try {
        testMessagePassing();
        testConsensusWithoutTraitors();
        testConsensusWithTraitors();
        std::cout << "\nAll tests passed!" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Test failed: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
