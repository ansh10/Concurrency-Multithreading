#include "general.h"

General::General(int id, int totalGenerals, int maxTraitors)
    : id(id), totalGenerals(totalGenerals), maxTraitors(maxTraitors) {}

void General::sendMessage(Message msg) {
    std::lock_guard<std::mutex> lock(queueMutex);
    messageQueue.push(msg);
    allReceivedMessages.push_back(msg);
}

Message General::receiveMessage() {
    std::lock_guard<std::mutex> lock(queueMutex);
    Message msg = messageQueue.front();
    messageQueue.pop();
    return msg;
}

bool General::hasMessage() {
    std::lock_guard<std::mutex> lock(queueMutex);
    return !messageQueue.empty();
}

int General::getId() const {
    return id;
}

std::vector<Message> General::getReceivedMessages() const {
    return allReceivedMessages;
}

void General::clearMessages() {
    std::lock_guard<std::mutex> lock(queueMutex);
    while (!messageQueue.empty()) {
        messageQueue.pop();
    }
}
