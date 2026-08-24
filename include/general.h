#ifndef GENERAL_H
#define GENERAL_H

#include <vector>
#include <string>
#include <thread>
#include <mutex>
#include <queue>
#include <memory>
#include <functional>

struct Message {
    int senderId;
    int round;
    std::string command;
    std::vector<int> path;
};

class General {
public:
    General(int id, int totalGenerals, int maxTraitors);
    
    void sendMessage(Message msg);
    Message receiveMessage();
    bool hasMessage();
    
    int getId() const;
    std::vector<Message> getReceivedMessages() const;
    void clearMessages();
    
private:
    int id;
    int totalGenerals;
    int maxTraitors;
    std::queue<Message> messageQueue;
    std::mutex queueMutex;
    std::vector<Message> allReceivedMessages;
};

#endif
