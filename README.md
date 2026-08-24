# Advanced Concurrency & Concurrent Systems in C++

A systems-programming project exploring two difficult classes of concurrency problems:

1. **Byzantine fault-tolerant consensus** — coordinating independent participants when some may behave incorrectly or adversarially.
2. **Non-blocking concurrent data structures** — coordinating threads through atomic operations rather than a global mutex.

The goal of this repository is to study **correctness, synchronization, memory ordering, contention, and progress guarantees** through concrete C++ implementations.

## What this project explores

```text
Concurrent Systems
│
├── Distributed Concurrency
│   └── Byzantine Consensus Simulation
│
└── Shared-Memory Concurrency
    ├── Mutex-Protected Queue
    ├── Michael–Scott Lock-Free Queue
    └── Hazard-Pointer Memory Reclamation
```

The implementations are intentionally small enough to reason about while still exposing real systems-level problems such as:

* race conditions
* lock contention
* atomic compare-and-swap
* acquire/release memory ordering
* non-blocking progress
* safe reclamation of concurrently accessed memory
* adversarial failures
* consensus under partial trust

---

# 1. Byzantine Consensus Simulation

The first part of the repository explores the classic **Byzantine Generals Problem** introduced by Lamport, Shostak, and Pease.

A collection of participants must agree on a common decision even when some participants may send inconsistent or adversarial messages.

Under the classic oral-message model, tolerating up to `f` Byzantine participants requires:

```text
n >= 3f + 1
```

For example:

```text
f = 1  ->  at least 4 participants
f = 2  ->  at least 7 participants
f = 3  ->  at least 10 participants
```

## Architecture

Each simulated general operates independently and communicates through a thread-safe inbox.

```text
                  Commander
                /     |     \
               /      |      \
              v       v       v
          General   General   General
             |         |         |
             +---------+---------+
                       |
                 message rounds
                       |
                       v
                 majority decision
```

The implementation is split into:

```text
General
    │
    ├── independent execution thread
    ├── thread-safe message inbox
    └── configurable loyal / Byzantine behavior

Protocol
    │
    ├── message propagation
    ├── recursive voting rounds
    └── consensus calculation

Simulator
    │
    ├── creates participants
    ├── configures failures
    └── validates agreement
```

## Concurrency model

Each general owns a message queue protected using:

```cpp
std::mutex
```

and processes messages independently.

This provides a simple model for studying the difference between:

* concurrency failures caused by synchronization bugs, and
* distributed failures caused by participants intentionally violating the protocol.

## Correctness goal

For every configuration within the supported fault threshold:

```text
all loyal participants must reach the same final decision
```

even if Byzantine participants send contradictory information.

---

# 2. Michael–Scott Lock-Free Queue

The second part of the repository explores shared-memory concurrency using a queue based on the **Michael–Scott non-blocking queue algorithm**.

Traditional queues often serialize producers and consumers behind a mutex:

```text
Producer ─┐
Producer ─┼──> [ mutex ] ──> Queue
Consumer ─┤
Consumer ─┘
```

Under increasing contention, that mutex can become a synchronization bottleneck.

A lock-free queue instead coordinates threads using atomic operations:

```text
Producer ─────┐
Producer ─────┼──> atomic CAS ──> Queue
Consumer ─────┤
Consumer ─────┘
```

## Core techniques

The implementation explores:

* `std::atomic`
* atomic pointer manipulation
* compare-and-swap (`compare_exchange`)
* sentinel nodes
* concurrent enqueue/dequeue
* acquire/release memory ordering
* retry-based synchronization
* cooperative advancement of queue pointers

The queue maintains atomic:

```cpp
head
tail
```

pointers and uses compare-and-swap operations to coordinate updates without protecting the entire structure with a global mutex.

---

# C++ Memory Ordering

The queue explicitly uses the C++ memory model rather than relying exclusively on sequentially consistent atomics.

Operations use combinations of:

```cpp
std::memory_order_relaxed
std::memory_order_acquire
std::memory_order_release
```

The purpose is to establish the necessary visibility relationships while avoiding stronger ordering than required.

Conceptually:

```text
Producer

write node contents
       |
       v
 release publication
       |
       |   synchronizes-with
       v
 acquire observation
       |
       v
Consumer sees initialized node
```

This project serves as a practical environment for reasoning about:

* atomicity
* ordering
* visibility
* happens-before relationships
* synchronization between CPU threads

---

# The Memory-Reclamation Problem

Removing a node from a lock-free data structure does **not** automatically mean it is safe to immediately free that node.

Consider:

```text
Thread A                         Thread B
--------                         --------

reads pointer P
                                 removes P
                                 frees P

resumes
dereferences P  ---> use-after-free
```

This is one of the major challenges in implementing production-quality lock-free data structures.

---

# Hazard Pointers

This repository contains an experimental **hazard-pointer reclamation utility** for studying safe memory reclamation.

A hazard pointer allows a thread to announce:

> "I may still access this object; do not reclaim it yet."

Conceptually:

```text
Thread A                   Reclaimer

publish hazard(P)
                           sees P is protected
access P
clear hazard(P)
                           P can eventually
                           be reclaimed
```

The implementation provides:

* per-thread hazard records
* multiple hazard slots per record
* atomic hazard publication
* retired-node tracking
* scanning of active hazards
* deferred reclamation

## Important implementation status

The hazard-pointer manager currently exists as an **independent experimental component**.

The current lock-free queue implementation does **not yet integrate hazard-pointer protection into its dequeue path**, so the queue should be treated as an exploration of the Michael–Scott synchronization algorithm rather than a production-safe memory-reclamation implementation.

Integrating the two components is a planned next step.

This distinction is intentional in the documentation because lock-free synchronization and safe memory reclamation are separate correctness problems.

---

# Mutex Queue Baseline

The repository also includes a conventional mutex-protected queue.

This provides a correctness and performance baseline for comparing:

```text
mutex synchronization
        vs.
atomic / non-blocking synchronization
```

An important property of concurrent performance is that lock-free does **not automatically mean faster**.

At low contention, mutex-based implementations may perform competitively because:

* uncontended locks are inexpensive
* atomic retry loops have overhead
* lock-free algorithms may perform additional synchronization work

Non-blocking structures become particularly interesting as contention and thread count increase.

---

# Testing

The project includes correctness tests for both parts of the repository.

## Byzantine consensus

Tests exercise:

* normal operation with loyal participants
* adversarial participant behavior
* message propagation
* agreement between loyal participants

## Concurrent queues

Tests exercise:

* enqueue/dequeue correctness
* empty-queue behavior
* concurrent producers and consumers
* ordering
* repeated operations
* contention scenarios

Build and run:

```bash
make all
make test
```

Run the Byzantine simulation:

```bash
make run-byzantine
```

Run queue benchmarks:

```bash
make benchmark
```

---

# Benchmarking Philosophy

Concurrent benchmarks are highly dependent on:

* CPU architecture
* core count
* scheduler behavior
* compiler
* optimization flags
* workload
* producer/consumer ratio
* queue occupancy
* memory allocation behavior

For that reason, this repository does **not** claim hardware-independent performance improvements.

Benchmark results should always be reported together with the environment in which they were measured.

A useful benchmark configuration records:

```text
CPU:
Logical / physical cores:
Operating system:
Compiler:
Compiler flags:
Queue capacity:
Producer count:
Consumer count:
Operations:
```

and measures metrics such as:

```text
throughput
operations / second
ns / operation
scaling with thread count
```

Future benchmarking work will also investigate:

```text
p50 / p95 / p99 latency
cache misses
branch misses
context switches
CPU utilization
```

using Linux performance tools such as `perf`.

---

# Repository Structure

```text
.
├── include/
│   ├── atomic_ops.h
│   ├── general.h
│   ├── hazard_pointers.h
│   ├── lockfree_queue.h
│   ├── mutex_queue.h
│   └── protocol.h
│
├── src/
│   ├── general.cpp
│   ├── protocol.cpp
│   ├── simulator.cpp
│   └── main.cpp
│
└── tests/
```

---

# Build

Requirements:

```text
C++17-compatible compiler
GNU Make
POSIX-compatible environment
```

Build all targets:

```bash
make all
```

Run tests:

```bash
make test
```

Run benchmarks:

```bash
make benchmark
```

Clean:

```bash
make clean
```

---

# Concepts Demonstrated

This repository explores several concepts relevant to high-performance and systems programming:

### Concurrency

* threads
* mutual exclusion
* atomic operations
* compare-and-swap
* non-blocking data structures

### C++ memory model

* relaxed atomics
* acquire/release semantics
* synchronization
* visibility
* ordering

### Memory management

* object lifetime
* concurrent reclamation
* hazard pointers
* use-after-free hazards

### Distributed systems

* Byzantine faults
* consensus
* adversarial participants
* fault tolerance

### Performance engineering

* contention
* synchronization overhead
* scalability
* comparative benchmarking

---

# Planned Improvements

The most important next steps are:

* [ ] Integrate hazard-pointer protection directly into queue dequeue operations
* [ ] Validate concurrent memory safety with AddressSanitizer and ThreadSanitizer
* [ ] Add deterministic high-contention stress tests
* [ ] Record reproducible benchmark results across producer/consumer configurations
* [ ] Measure p50, p95, and p99 operation latency
* [ ] Profile cache misses, branch misses, and context switches with `perf`
* [ ] Compare hazard pointers with epoch-based reclamation
* [ ] Investigate cache-line alignment and false sharing
* [ ] Add CPU-affinity experiments for reproducible benchmarks

---

# References

### Byzantine consensus

Lamport, L., Shostak, R., & Pease, M.
**The Byzantine Generals Problem**
ACM Transactions on Programming Languages and Systems, 1982.

### Lock-free queues

Michael, M. M., & Scott, M. L.
**Simple, Fast, and Practical Non-Blocking and Blocking Concurrent Queue Algorithms**

### Hazard pointers

Michael, M. M.
**Hazard Pointers: Safe Memory Reclamation for Lock-Free Objects**
IEEE Transactions on Parallel and Distributed Systems, 2004.

### Concurrent programming

Herlihy, M., & Shavit, N.
**The Art of Multiprocessor Programming**

---

## Why this project exists

Concurrency bugs often arise not because individual operations are complicated, but because seemingly correct operations interact in unexpected ways across threads or machines.

This repository is an attempt to understand those interactions at a lower level:

```text
correctness
    ↓
synchronization
    ↓
memory ordering
    ↓
memory lifetime
    ↓
contention
    ↓
performance
```

The focus is not only on making concurrent programs work, but on understanding **why they are correct, where they can fail, and what they cost on real hardware**.
