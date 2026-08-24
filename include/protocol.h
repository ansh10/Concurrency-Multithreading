#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <vector>
#include <map>
#include <memory>
#include "general.h"

class ByzantineProtocol {
public:
    ByzantineProtocol(int numGenerals, int numTraitors);
    
    void executeOralMessagesAlgorithm(std::vector<std::shared_ptr<General>>& generals);
    void executeLCAlgorithm(std::vector<std::shared_ptr<General>>& generals);
    
    std::vector<std::string> getCommands(int generalId) const;
    std::string getMajorityVote(int generalId) const;
    bool isConsensusReached() const;
    
private:
    int numGenerals;
    int numTraitors;
    std::map<int, std::vector<std::string>> commands;
    std::map<int, std::string> votes;
    
    void oralMessageRound(std::vector<std::shared_ptr<General>>& generals, 
                         int round, int senderId, std::vector<int> path);
    void broadcastMessage(std::vector<std::shared_ptr<General>>& generals,
                         int senderId, std::string command);
};

#endif
