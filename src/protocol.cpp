#include "protocol.h"
#include <algorithm>
#include <iostream>

ByzantineProtocol::ByzantineProtocol(int numGenerals, int numTraitors)
    : numGenerals(numGenerals), numTraitors(numTraitors) {
    for (int i = 0; i < numGenerals; ++i) {
        commands[i] = std::vector<std::string>();
        votes[i] = "";
    }
}

void ByzantineProtocol::broadcastMessage(std::vector<std::shared_ptr<General>>& generals,
                                        int senderId, std::string command) {
    for (auto& general : generals) {
        if (general->getId() != senderId) {
            Message msg;
            msg.senderId = senderId;
            msg.command = command;
            msg.round = 0;
            msg.path.push_back(senderId);
            general->sendMessage(msg);
        }
    }
}

void ByzantineProtocol::oralMessageRound(std::vector<std::shared_ptr<General>>& generals,
                                        int round, int senderId, std::vector<int> path) {
    if (path.size() > (size_t)numTraitors) {
        return;
    }
    
    for (auto& general : generals) {
        if (general->getId() == senderId) continue;
        
        bool alreadyInPath = std::find(path.begin(), path.end(), general->getId()) != path.end();
        if (alreadyInPath) continue;
        
        Message msg;
        msg.senderId = senderId;
        msg.round = round;
        msg.path = path;
        msg.path.push_back(general->getId());
        msg.command = "ATTACK";
        
        general->sendMessage(msg);
    }
}

void ByzantineProtocol::executeOralMessagesAlgorithm(std::vector<std::shared_ptr<General>>& generals) {
    std::string commanderCommand = "ATTACK";
    
    for (auto& general : generals) {
        if (general->getId() != 0) {
            Message msg;
            msg.senderId = 0;
            msg.round = 0;
            msg.command = commanderCommand;
            msg.path.push_back(0);
            general->sendMessage(msg);
        }
        commands[general->getId()].push_back(commanderCommand);
    }
    
    for (int round = 1; round <= numTraitors; ++round) {
        for (int senderId = 1; senderId < numGenerals; ++senderId) {
            std::vector<int> path;
            path.push_back(0);
            path.push_back(senderId);
            oralMessageRound(generals, round, senderId, path);
        }
    }
}

void ByzantineProtocol::executeLCAlgorithm(std::vector<std::shared_ptr<General>>& generals) {
    int requiredAgreement = numGenerals - numTraitors;
    
    for (auto& general : generals) {
        std::vector<std::string> localCommands = general->getReceivedMessages().size() > 0 ? 
                                                  std::vector<std::string>(1, "ATTACK") : 
                                                  std::vector<std::string>(1, "RETREAT");
        
        int attackVotes = 0;
        for (const auto& cmd : localCommands) {
            if (cmd == "ATTACK") attackVotes++;
        }
        
        if (attackVotes >= requiredAgreement) {
            votes[general->getId()] = "ATTACK";
        } else {
            votes[general->getId()] = "RETREAT";
        }
    }
}

std::vector<std::string> ByzantineProtocol::getCommands(int generalId) const {
    auto it = commands.find(generalId);
    if (it != commands.end()) {
        return it->second;
    }
    return std::vector<std::string>();
}

std::string ByzantineProtocol::getMajorityVote(int generalId) const {
    auto it = votes.find(generalId);
    if (it != votes.end()) {
        return it->second;
    }
    return "UNKNOWN";
}

bool ByzantineProtocol::isConsensusReached() const {
    if (votes.empty()) return false;
    
    std::string firstVote = votes.begin()->second;
    for (const auto& pair : votes) {
        if (pair.second != firstVote) {
            return false;
        }
    }
    return true;
}
