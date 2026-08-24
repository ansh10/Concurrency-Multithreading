#ifndef ATOMIC_OPS_H
#define ATOMIC_OPS_H

#include <atomic>
#include <cstdint>

template <typename T>
struct TaggedPointer {
    uintptr_t ptr : 48;
    uintptr_t tag : 16;
    TaggedPointer() : ptr(0), tag(0) {}
    TaggedPointer(T* p, uint16_t t = 0) { ptr = reinterpret_cast<uintptr_t>(p); tag = t; }
    T* getPtr() const { return reinterpret_cast<T*>(ptr); }
    uint16_t getTag() const { return tag; }
    void set(T* p, uint16_t t) { ptr = reinterpret_cast<uintptr_t>(p); tag = t; }
    bool operator==(const TaggedPointer& other) const { return ptr == other.ptr && tag == other.tag; }
    bool operator!=(const TaggedPointer& other) const { return !(*this == other); }
};

template <typename T>
class AtomicPointer {
    std::atomic<uint64_t> value;
public:
    AtomicPointer() : value(0) {}
    explicit AtomicPointer(T* p) { value.store(*reinterpret_cast<uint64_t*>(&p)); }
    bool compareAndSwap(TaggedPointer<T>& expected, TaggedPointer<T> newVal) {
        uint64_t exp = *reinterpret_cast<uint64_t*>(&expected);
        uint64_t newValue = *reinterpret_cast<uint64_t*>(&newVal);
        return value.compare_exchange_strong(exp, newValue, std::memory_order_release, std::memory_order_acquire);
    }
    TaggedPointer<T> load() const { uint64_t val = value.load(std::memory_order_acquire); return *reinterpret_cast<TaggedPointer<T>*>(&val); }
    void store(TaggedPointer<T> val) { uint64_t v = *reinterpret_cast<uint64_t*>(&val); value.store(v, std::memory_order_release); }
};

#endif
