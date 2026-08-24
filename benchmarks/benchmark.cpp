#include <iostream>
#include <thread>
#include <vector>
#include <chrono>
#include <atomic>
#include <iomanip>
#include <numeric>
#include "../include/lockfree_queue.h"
#include "../include/mutex_queue.h"

template <typename QueueType>
struct BenchmarkResult {
    double opsPerSecond;
    double avgLatencyMicros;
    std::vector<double> latencies;
    std::string name;
};

template <typename QueueType>
BenchmarkResult<QueueType> benchmarkQueue(const std::string& name,
                                          int numProducers,
                                          int numConsumers,
                                          int opsPerThread) {
    QueueType q;
    BenchmarkResult<QueueType> result;
    result.name = name;
    result.latencies.reserve(opsPerThread * (numProducers + numConsumers));
    
    std::atomic<bool> startSignal(false);
    
    auto start = std::chrono::high_resolution_clock::now();
    
    std::vector<std::thread> threads;

    const int totalOps = opsPerThread * numProducers;
    std::atomic<int> consumedCount{0};

    std::vector<int> producedPerThread(numProducers, 0);
    for (int p = 0; p < numProducers; ++p) {
        threads.emplace_back([&q, &producedPerThread, p, &startSignal, opsPerThread]() {
            while (!startSignal.load(std::memory_order_acquire)) {}
            int localCount = 0;
            for (int i = 0; i < opsPerThread; ++i) {
                q.enqueue(i);
                localCount++;
            }
            producedPerThread[p] = localCount;
        });
    }
    
    std::vector<int> consumedPerThread(numConsumers, 0);
    for (int c = 0; c < numConsumers; ++c) {
        threads.emplace_back([&q,
                              &consumedPerThread,
                              c,
                              &startSignal,
                              totalOps,
                              &consumedCount]() {
            while (!startSignal.load(std::memory_order_acquire)) {}
            int localCount = 0;
            int value;
            while (true) {
                if (consumedCount.load(std::memory_order_acquire) >= totalOps) {
                    break;
                }
                if (q.dequeue(value)) {
                    const int prev = consumedCount.fetch_add(1, std::memory_order_acq_rel);
                    if (prev < totalOps) {
                        localCount++;
                    } else {
                        consumedCount.fetch_sub(1, std::memory_order_acq_rel);
                        break;
                    }
                } else {
                    std::this_thread::yield();
                }
            }
            consumedPerThread[c] = localCount;
        });
    }
    
    startSignal.store(true);
    
    for (auto& thread : threads) thread.join();
    
    auto end = std::chrono::high_resolution_clock::now();
    
    double elapsedSeconds = std::chrono::duration<double>(end - start).count();
    int totalProduced = 0, totalConsumed = 0;
    for (int v : producedPerThread) totalProduced += v;
    for (int v : consumedPerThread) totalConsumed += v;
    int totalOperations = totalProduced + totalConsumed;

    result.opsPerSecond = totalOperations / elapsedSeconds;
    result.avgLatencyMicros = (elapsedSeconds * 1e6) / totalOperations;
    
    return result;
}

int main() {
    std::cout << "Lock-Free Queue vs Mutex Queue Benchmark\n" << std::endl;
    std::cout << std::string(80, '=') << std::endl;
    
    struct BenchmarkConfig {
        int producers;
        int consumers;
        int opsPerThread;
        std::string label;
    };
    
    std::vector<BenchmarkConfig> configs = {
        {1, 1, 2000, "Low Contention (1P/1C)"},
        {2, 2, 2000, "Medium Contention (2P/2C)"},
        {4, 4, 1000, "High Contention (4P/4C)"},
        {8, 8, 500, "Very High Contention (8P/8C)"},
    };
    
    for (const auto& config : configs) {
        std::cout << "\n" << config.label << std::endl;
        std::cout << std::string(80, '-') << std::endl;
        
        auto lockFreeResult = benchmarkQueue<LockFreeQueue<int>>(
            "LockFree", config.producers, config.consumers, config.opsPerThread);
        
        auto mutexResult = benchmarkQueue<MutexQueue<int>>(
            "Mutex", config.producers, config.consumers, config.opsPerThread);
        
        std::cout << std::left << std::setw(15) << "Implementation"
                  << std::setw(20) << "Ops/Second"
                  << std::setw(20) << "Avg Latency (µs)" << std::endl;
        std::cout << std::string(55, '-') << std::endl;
        
        std::cout << std::setw(15) << "Lock-Free"
                  << std::setw(20) << std::fixed << std::setprecision(0) 
                  << lockFreeResult.opsPerSecond
                  << std::setw(20) << std::setprecision(3)
                  << lockFreeResult.avgLatencyMicros << std::endl;
        
        std::cout << std::setw(15) << "Mutex"
                  << std::setw(20) << std::fixed << std::setprecision(0)
                  << mutexResult.opsPerSecond
                  << std::setw(20) << std::setprecision(3)
                  << mutexResult.avgLatencyMicros << std::endl;
        
        double speedup = lockFreeResult.opsPerSecond / mutexResult.opsPerSecond;
        std::cout << std::string(55, '-') << std::endl;
        std::cout << "Speedup: " << std::fixed << std::setprecision(2) 
                  << speedup << "x" << std::endl;
    }
    
    std::cout << "\n" << std::string(80, '=') << std::endl;
    std::cout << "Benchmark complete!" << std::endl;
    
    return 0;
}
