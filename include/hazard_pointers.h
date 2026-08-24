#ifndef HAZARD_POINTERS_H
#define HAZARD_POINTERS_H

#include <atomic>
#include <vector>
#include <thread>
#include <mutex>
#include <set>

template <typename T>
class HazardPointers {
private:
    static constexpr int K = 2;
    
    struct HazardRecord {
        std::atomic<T*> hazard[K];
        std::atomic<bool> active;
        int threadId;
        
        HazardRecord() : active(false), threadId(0) {
            for (int i = 0; i < K; ++i) {
                hazard[i].store(nullptr, std::memory_order_relaxed);
            }
        }
    };
    
    std::vector<HazardRecord> hazardRecords;
    std::atomic<int> recordCount;
    std::set<T*> retiredSet;
    std::mutex retiredMutex;
    
public:
    HazardPointers(int maxThreads = 16) : hazardRecords(maxThreads), recordCount(0) {}
    
    HazardRecord* acquireRecord(int threadId) {
        for (size_t i = 0; i < hazardRecords.size(); ++i) {
            bool expected = false;
            if (hazardRecords[i].active.compare_exchange_strong(
                expected, true, std::memory_order_acquire)) {
                hazardRecords[i].threadId = threadId;
                return &hazardRecords[i];
            }
        }
        return nullptr;
    }
    
    void releaseRecord(HazardRecord* record) {
        for (int i = 0; i < K; ++i) {
            record->hazard[i].store(nullptr, std::memory_order_relaxed);
        }
        record->active.store(false, std::memory_order_release);
    }
    
    void markHazard(HazardRecord* record, int slot, T* ptr) {
        record->hazard[slot].store(ptr, std::memory_order_release);
    }
    
    void retire(T* ptr) {
        std::lock_guard<std::mutex> lock(retiredMutex);
        retiredSet.insert(ptr);
        
        if (retiredSet.size() >= 2 * hazardRecords.size()) {
            scan();
        }
    }
    
    std::vector<T*> collectHazards() {
        std::vector<T*> hazards;
        for (auto& record : hazardRecords) {
            if (record.active.load(std::memory_order_acquire)) {
                for (int i = 0; i < K; ++i) {
                    T* h = record.hazard[i].load(std::memory_order_acquire);
                    if (h) hazards.push_back(h);
                }
            }
        }
        return hazards;
    }
    
    void scan() {
        std::vector<T*> hazards = collectHazards();
        std::set<T*> hazardSet(hazards.begin(), hazards.end());
        
        std::vector<T*> toDelete;
        for (T* retired : retiredSet) {
            if (hazardSet.find(retired) == hazardSet.end()) {
                toDelete.push_back(retired);
            }
        }
        
        for (T* ptr : toDelete) {
            delete ptr;
            retiredSet.erase(ptr);
        }
    }
    
    void forceDelete() {
        std::lock_guard<std::mutex> lock(retiredMutex);
        for (T* ptr : retiredSet) {
            delete ptr;
        }
        retiredSet.clear();
    }
};

#endif
