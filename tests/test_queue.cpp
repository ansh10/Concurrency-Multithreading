#include <iostream>
#include <thread>
#include <vector>
#include <cassert>
#include <chrono>
#include "../include/lockfree_queue.h"
#include "../include/mutex_queue.h"
#include "../include/hazard_pointers.h"

void testBasicEnqueueDequeue() {
    LockFreeQueue<int> q;
    
    q.enqueue(10);
    q.enqueue(20);
    q.enqueue(30);
    
    int result;
    assert(q.dequeue(result) && result == 10);
    assert(q.dequeue(result) && result == 20);
    assert(q.dequeue(result) && result == 30);
    assert(!q.dequeue(result));
    
    std::cout << "✓ Test 1 Passed: Basic enqueue/dequeue" << std::endl;
}

void testEmptyQueue() {
    LockFreeQueue<int> q;
    assert(q.isEmpty());
    
    int result;
    assert(!q.dequeue(result));
    
    q.enqueue(42);
    assert(!q.isEmpty());
    
    assert(q.dequeue(result) && result == 42);
    assert(q.isEmpty());
    
    std::cout << "✓ Test 2 Passed: Empty queue handling" << std::endl;
}

void testConcurrentEnqueue() {
    LockFreeQueue<int> q;
    const int numThreads = 4;
    const int opsPerThread = 100;
    
    std::vector<std::thread> threads;
    
    for (int t = 0; t < numThreads; ++t) {
        threads.emplace_back([&q, t, opsPerThread]() {
            for (int i = 0; i < opsPerThread; ++i) {
                q.enqueue(t * 1000 + i);
            }
        });
    }
    
    for (auto& thread : threads) {
        thread.join();
    }
    
    int count = 0;
    int result;
    while (q.dequeue(result)) {
        count++;
    }
    
    assert(count == numThreads * opsPerThread);
    std::cout << "✓ Test 3 Passed: Concurrent enqueue (" << count << " items)" << std::endl;
}

void testConcurrentEnqueueDequeue() {
    LockFreeQueue<int> q;
    const int numProducers = 2;
    const int numConsumers = 2;
    const int itemsPerProducer = 50;
    
    std::vector<std::thread> threads;
    std::atomic<int> dequeuedCount(0);
    
    for (int p = 0; p < numProducers; ++p) {
        threads.emplace_back([&q, p, itemsPerProducer]() {
            for (int i = 0; i < itemsPerProducer; ++i) {
                q.enqueue(p * 1000 + i);
            }
        });
    }
    
    for (int c = 0; c < numConsumers; ++c) {
        threads.emplace_back([&q, &dequeuedCount]() {
            int result;
            while (dequeuedCount.load() < numProducers * itemsPerProducer) {
                if (q.dequeue(result)) {
                    dequeuedCount++;
                }
            }
        });
    }
    
    for (auto& thread : threads) {
        thread.join();
    }
    
    assert(q.isEmpty());
    std::cout << "✓ Test 4 Passed: Concurrent producer-consumer" << std::endl;
}

void testHazardPointers() {
    struct Node {
        int value;
        Node* next;
        Node(int v) : value(v), next(nullptr) {}
    };
    
    HazardPointers<Node> hp(4);
    auto record = hp.acquireRecord(0);
    
    Node* n1 = new Node(1);
    Node* n2 = new Node(2);
    
    hp.markHazard(record, 0, n1);
    hp.markHazard(record, 1, n2);
    
    hp.retire(n1);
    hp.retire(n2);
    
    hp.scan();
    
    hp.releaseRecord(record);
    hp.forceDelete();
    
    std::cout << "✓ Test 5 Passed: Hazard pointers memory management" << std::endl;
}

void testMutexQueueBasic() {
    MutexQueue<int> q;
    
    q.enqueue(5);
    q.enqueue(10);
    q.enqueue(15);
    
    int result;
    assert(q.dequeue(result) && result == 5);
    assert(q.dequeue(result) && result == 10);
    assert(q.dequeue(result) && result == 15);
    assert(!q.dequeue(result));
    
    std::cout << "✓ Test 6 Passed: Mutex queue basic operations" << std::endl;
}

void testLargeScale() {
    LockFreeQueue<int> q;
    const int numItems = 10000;
    
    for (int i = 0; i < numItems; ++i) {
        q.enqueue(i);
    }
    
    int result;
    int count = 0;
    while (q.dequeue(result)) {
        count++;
    }
    
    assert(count == numItems);
    std::cout << "✓ Test 7 Passed: Large scale operations (" << numItems << " items)" << std::endl;
}

int main() {
    try {
        testBasicEnqueueDequeue();
        testEmptyQueue();
        testConcurrentEnqueue();
        testConcurrentEnqueueDequeue();
        testHazardPointers();
        testMutexQueueBasic();
        testLargeScale();
        
        std::cout << "\n✅ All tests passed!" << std::endl;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "❌ Test failed: " << e.what() << std::endl;
        return 1;
    }
}
