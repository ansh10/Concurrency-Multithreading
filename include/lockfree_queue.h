#ifndef LOCKFREE_QUEUE_H
#define LOCKFREE_QUEUE_H

#include <atomic>
#include <memory>
#include <thread>
#include "atomic_ops.h"

template <typename T>
class LockFreeQueue {
private:
    struct Node {
        T value;
        std::atomic<Node*> next;
        
        Node() : next(nullptr) {}
        explicit Node(const T& val) : value(val), next(nullptr) {}
    };
    
    std::atomic<Node*> head;
    std::atomic<Node*> tail;
    static constexpr int MAX_RETRIES = 1000;
    
public:
    LockFreeQueue() {
        Node* s = new Node();
        head.store(s, std::memory_order_relaxed);
        tail.store(s, std::memory_order_relaxed);
    }
    ~LockFreeQueue() { while (dequeue()) {} delete head.load(std::memory_order_relaxed); }
    
    void enqueue(const T& value) {
        Node* newNode = new Node(value);
        int retries = 0;
        while (retries < MAX_RETRIES) {
            Node* last = tail.load(std::memory_order_acquire);
            Node* next = last->next.load(std::memory_order_acquire);
            if (last == tail.load(std::memory_order_acquire)) {
                if (!next) {
                    Node* expected = nullptr;
                    if (last->next.compare_exchange_strong(expected, newNode, std::memory_order_release, std::memory_order_acquire)) {
                        tail.compare_exchange_strong(last, newNode, std::memory_order_release, std::memory_order_acquire);
                        return;
                    }
                } else {
                    tail.compare_exchange_strong(last, next, std::memory_order_release, std::memory_order_acquire);
                }
            }
            if (++retries % 100 == 0) std::this_thread::yield();
        }
        delete newNode;
    }
    
    bool dequeue(T& result) {
        int retries = 0;
        while (retries < MAX_RETRIES) {
            Node* first = head.load(std::memory_order_acquire);
            Node* last = tail.load(std::memory_order_acquire);
            Node* next = first->next.load(std::memory_order_acquire);
            if (first == head.load(std::memory_order_acquire)) {
                if (first == last) {
                    if (!next) return false;
                    tail.compare_exchange_strong(last, next, std::memory_order_release, std::memory_order_acquire);
                } else if (next) {
                    result = next->value;
                    if (head.compare_exchange_strong(first, next, std::memory_order_release, std::memory_order_acquire)) {
                        delete first; return true;
                    }
                }
            }
            if (++retries % 100 == 0) std::this_thread::yield();
        }
        return false;
    }
    
    bool dequeue() {
        T dummy;
        return dequeue(dummy);
    }
    
    bool isEmpty() const {
        Node* first = head.load(std::memory_order_acquire);
        Node* next = first->next.load(std::memory_order_acquire);
        return next == nullptr;
    }
};

#endif
