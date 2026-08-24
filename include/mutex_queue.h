#ifndef MUTEX_QUEUE_H
#define MUTEX_QUEUE_H

#include <mutex>
#include <condition_variable>
#include <queue>

template <typename T>
class MutexQueue {
private:
    std::queue<T> data;
    mutable std::mutex mtx;
    std::condition_variable cond;
    
public:
    void enqueue(const T& value) {
        std::lock_guard<std::mutex> lock(mtx);
        data.push(value);
        cond.notify_one();
    }
    
    bool dequeue(T& result) {
        std::lock_guard<std::mutex> lock(mtx);
        if (data.empty()) {
            return false;
        }
        result = data.front();
        data.pop();
        return true;
    }
    
    bool dequeue() {
        T dummy;
        return dequeue(dummy);
    }
    
    bool isEmpty() const {
        std::lock_guard<std::mutex> lock(mtx);
        return data.empty();
    }
    
    size_t size() const {
        std::lock_guard<std::mutex> lock(mtx);
        return data.size();
    }
};

#endif
