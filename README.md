# LearnDSAwithME — Interactive DSA Learning & Visualization Studio (C11 Engine + React Studio)

An interactive full-stack **Data Structures & Algorithms (DSA) Learning & Visualization Studio** where **100% of data structure operations, dynamic memory allocations (`malloc`/`free`), pointer rewiring, tree/graph traversals, sorting/searching comparisons, and `<time.h>` `clock()` benchmarks execute genuinely in compiled C11** on the backend.

---

## Folder Structure

```text
LearnDSAwithME/
├── c_engine/                    # Pure C11 modular DSA engine
│   ├── common.h / common.c      # Dynamic JSON trace builder, CLI/stdin parser, <time.h> clock() & high-res timer
│   ├── co1_stack_queue.h / .c   # Linear/Circular/Deque/Priority Queues, CPU Scheduling, ArrayStack & Apps
│   ├── co2_linked_list.h / .c   # Dynamic Singly Linked List (malloc/free) & Doubly Linked List Polynomials
│   ├── co3_tree_graph.h / .c    # Binary Search Tree (0/1/2-child delete, 4 traversals) & Graph (BFS/DFS/Dijkstra)
│   ├── co4_search_sort.h / .c   # Linear/Sentinel/Binary/Fibonacci Search, 5 Sorts & N=100..10000 Benchmark Lab
│   ├── Makefile                 # Linux / macOS / MinGW GCC build
│   └── build.bat                # Windows GCC build script (-O2 -std=c11)
├── server/                      # Lightweight Node.js + Express API bridge
│   ├── package.json
│   └── index.js                 # Executes compiled C binaries via child_process.spawn & serves live C source
├── frontend/                    # React + TypeScript + Vite + Tailwind CSS Studio UI
│   ├── package.json
│   └── src/
└── README.md
```

---

## Prerequisites

- **GCC (C11 compiler)** — e.g. MinGW-w64 / WinLibs on Windows, `build-essential` on Ubuntu/Debian, or Xcode CLT on macOS.
- **Node.js v18+** and **npm**.

---

## Step-by-Step Build & Run Instructions

### 1. Windows (PowerShell + GCC)

**Step 1 — Compile the 4 C11 Engine Binaries:**
```powershell
.\c_engine\build.bat
```
This compiles `co1_stack_queue.exe`, `co2_linked_list.exe`, `co3_tree_graph.exe`, and `co4_search_sort.exe` into `c_engine\bin\` using `gcc -O2 -std=c11 -Wall -Wextra`.

**Step 2 — Install API Bridge & Frontend Dependencies:**
```powershell
npm --prefix server install
npm --prefix frontend install
```

**Step 3 — Start the API Bridge (Terminal 1):**
```powershell
npm --prefix server start
```
The bridge listens on `http://localhost:3001`.

**Step 4 — Start the Interactive Frontend (Terminal 2):**
```powershell
npm --prefix frontend run dev
```
Open `http://localhost:5173` in your browser.

*(Optional Production Build: run `npm --prefix frontend run build` and then `npm --prefix server start` to serve the built frontend directly from `http://localhost:3001`.)*

---

### 2. Linux / macOS

**Step 1 — Compile the 4 C11 Engine Binaries:**
```bash
make -C c_engine
```

**Step 2 — Install Dependencies:**
```bash
npm --prefix server install
npm --prefix frontend install
```

**Step 3 — Run Both Servers:**
```bash
# Terminal 1 (API Bridge)
npm --prefix server start

# Terminal 2 (Vite Dev Server)
npm --prefix frontend run dev
```
Open `http://localhost:5173`.

---

## Module & Syllabus Highlights

1. **CO1 — Stacks & Queues (`co1_stack_queue.c`)**
   - **Queues & CPU/Job Scheduling:** Linear Queue (FCFS), Circular Queue (Round Robin with configurable quantum), Double-Ended Queue (Work-Stealing / Urgent Front + Normal Rear), and Priority Queue. Outputs Gantt chart blocks, `front`/`rear` movement, Average Waiting Time, and Average Turnaround Time.
   - **Array-Based Stack & Applications:** `push`, `pop`, `peek`, `isEmpty`, `isFull` + String Reversal, Parenthesis/Delimiter Matching (`()`, `{}`, `[]`), and Infix-to-Postfix Conversion + Postfix Numeric Evaluation.
2. **CO2 — Linked Lists & Dynamic Memory (`co2_linked_list.c`)**
   - **Singly Linked List:** Explicit `malloc()`/`free()`, real heap hex addresses (`0x...`), insert (begin/end/position), delete (begin/end/value/position), search, and traversal with pointer-rewiring snapshots.
   - **Doubly Linked List Polynomials:** `prev`/`coeff`/`exp`/`next` nodes supporting polynomial representation, addition, evaluation at user-supplied $x$, and forward/backward traversal.
3. **CO3 — Trees & Graphs (`co3_tree_graph.c`)**
   - **Binary Search Tree:** Insert, Delete (0, 1, and 2 children cases), Search, Preorder, Inorder, Postorder, and Level Order (using a C queue).
   - **Graphs:** Dual Adjacency Matrix + linked Adjacency List in C for directed/undirected weighted graphs, running BFS, DFS, and Dijkstra's Shortest Path with edge relaxations.
4. **CO4 — Searching, Sorting & Empirical Benchmarking (`co4_search_sort.c`)**
   - **Searching:** Sequential Linear, Sentinel Linear, Binary, and Fibonacci Search with Best/Average/Worst/Custom case presets.
   - **Sorting & Benchmark Lab:** Visual step-by-step traces + C benchmark mode across $N = 100, 500, 1000, 5000, 10000$ for Random, Sorted, and Reverse-Sorted inputs measuring exact comparisons, swaps, and `<time.h>` `clock()` / microsecond timing.

---

## Testing Individual C Binaries Directly

You can run any compiled module directly from the terminal to inspect its JSON trace:
```powershell
.\c_engine\bin\co1_stack_queue.exe --op infix_postfix --payload "input=(12+3)*4"
.\c_engine\bin\co2_linked_list.exe --op sll --payload "init=10,20,30`nops=IB 5,DV 20"
.\c_engine\bin\co3_tree_graph.exe --op graph --payload "algo=dijkstra"
.\c_engine\bin\co4_search_sort.exe --op benchmark --payload "order=random`nsizes=100,500,1000"
```
