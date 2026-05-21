# MiniDB Engine

A lightweight, crash-resilient relational database engine built from scratch in C++17. Designed as an educational clone of SQLite internals, this engine bypasses high-level abstractions to interact directly with the operating system storage layer via low-level POSIX system calls.

This project implements architectural patterns used in production engines, including custom object serialization, cache-managed disk paging, and auto-committing durability.

## 🚀 Key Features

*   **Custom REPL & SQL Parser:** A front-end command-line loop that compiles basic string inputs into query execution statements.
*   **Disk I/O Pager (Lazy Loading):** Allocates memory and maps file streams in strict 4KB blocks aligned with standard operating system virtual memory pages.
*   **Zero-Overhead Serialization:** Packs complex runtime structs into continuous binary byte streams using precise memory offsets and raw pointer manipulation.
*   **Durability & Crash Resilience:** Implements an immediate write-through auto-commit system that flushes modified pages to the storage drive instantly, preventing data corruption or loss from process failures.
*   **Cursor Abstraction Layer:** Decouples query execution layers from physical page tracking via stateful database iterators.

---

## 🛠️ Architecture Overview

The core design centers around isolating the query layer from raw byte storage:

```text
  [ SQL Query / REPL ]
           │
           ▼
   [ Statement Parser ]
           │
           ▼
   [ Virtual Machine ]  ◄───►  [ Cursor Iterator ]
                                      │
                                      ▼
                               [ Pager (4KB RAM Cache) ]
                                      │  (read / write)
                                      ▼
                               [ Raw Binary File ]