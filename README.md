# Electric Vehicle Route Optimizer

A C++14 graph-theory routing engine that computes **all-pairs minimum-energy paths** between Electric Vehicle (EV) charging stations — accounting for both **energy consumption** and **regenerative braking recovery**.

---

## Why This Matters for Electric Vehicles

Traditional GPS and routing systems optimize for **distance** or **travel time** using non-negative edge weights. For Electric Vehicles, however, the shortest or fastest route is often **not** the most energy-efficient route:

- **Elevation & Regenerative Braking:** Driving uphill consumes significant battery power, while driving downhill allows an EV's regenerative braking system to recover kinetic energy back into the battery.
- **Negative Edge Weights:** When a road segment recovers more energy than it consumes (`consumed_kwh - recovered_kwh < 0`), the segment has a **negative net energy weight**.
- **Why Standard Dijkstra Fails:** Dijkstra's algorithm assumes all edge weights are non-negative and can return suboptimal paths or fail to recognize downhill recovery detours when negative weights are present.
- **Why All-Pairs Precomputation:** EV fleet dispatchers, range-anxiety planners, and station-to-station navigation tools frequently query optimal routes between *any* pair of charging stations. Precomputing all-pairs minimum-energy paths enables instant route lookups.

This project models road networks as directed weighted graphs and uses **Johnson's Algorithm** to handle negative regenerative-recovery edges safely and efficiently.

---

## How It Works

Each charging station is a **vertex** ($V$) and each directed road segment is an **edge** ($E$) weighted by net energy:

$$w(u, v) = \text{consumed\_kwh} - \text{recovered\_kwh}$$

### Johnson's Algorithm Pipeline

Instead of running Bellman-Ford from every station ($O(V^2 E)$) or Floyd-Warshall ($O(V^3)$), Johnson's algorithm combines **Bellman-Ford** and **Dijkstra** to achieve $O(V E + V^2 \log V)$ on sparse road networks:

1. **Potential Computation & Cycle Detection (`BellmanFord::potentials`)**  
   Runs Bellman-Ford from a virtual zero-cost super-source connected to all vertices to compute vertex potentials $h(v)$. If a **negative energy cycle** exists anywhere in the network (making minimum energy unbounded), the optimizer rejects the graph immediately.
2. **Non-Negative Edge Reweighting (`Johnson::run`)**  
   Transforms each edge weight into a non-negative weight while preserving all shortest paths:
   $$w'(u, v) = w(u, v) + h(u) - h(v) \ge 0$$
3. **All-Pairs Dijkstra (`Dijkstra::run`)**  
   Runs priority-queue Dijkstra from every station on the reweighted non-negative graph.
4. **Distance Un-shifting & Path Reconstruction (`reconstructPath`)**  
   Converts reweighted distances back to true kWh values ($d(u, v) = d'(u, v) - h(u) + h(v)$) and reconstructs the exact sequence of charging stations.

---

## Project Structure

```text
ev-route-optimizer-cpp/
├── include/ev/
│   ├── Numeric.h               # Infinity, epsilon tolerance, overflow checks
│   └── Optional.h              # C++14-compatible Optional<T> type
├── src/
│   ├── algorithms/
│   │   ├── BellmanFord.h/.cpp  # Single-source shortest paths & Johnson potentials
│   │   ├── Dijkstra.h/.cpp     # Non-negative priority-queue shortest paths
│   │   └── Johnson.h/.cpp      # All-pairs reweighting & orchestration
│   ├── data/
│   │   └── NetworkLoader.h/.cpp# CSV parser & schema validation
│   ├── graph/
│   │   └── Graph.h/.cpp        # Directed graph, station resolution & adjacency list
│   ├── models/
│   │   ├── ChargingStation.h   # Station ID, name, optional coordinates, metadata
│   │   └── RoadSegment.h       # Source, destination, consumed/recovered kWh
│   ├── services/
│   │   └── RouteOptimizer.h/.cpp # High-level route(), from(), allPairs() API
│   ├── utils/
│   │   └── PathReconstruction.h/.cpp # Predecessor-chain path builder
│   └── main.cpp                # Interactive CLI
├── data/
│   ├── stations.csv            # Sample 12-station hill-to-city network
│   ├── roads.csv               # Sample 17-road directed network (with regen edges)
│   └── FORMAT.md               # Input CSV specification
├── tests/
│   ├── Support.h               # Deterministic test graph & oracle helpers
│   └── tests.cpp               # 21 unit & cross-validation tests
├── benchmarks/
│   └── benchmark.cpp           # Performance & correctness benchmark vs Floyd-Warshall
├── CMakeLists.txt              # CMake build configuration
├── build.ps1                   # PowerShell build script
└── run.ps1                     # PowerShell runner (cli / tests / benchmark)
```

---

## Build & Run

Requires any **C++14** compiler (GCC 6.3+, MinGW-w64, Clang, or MSVC) and uses **zero external dependencies**.

### PowerShell (Windows)

```powershell
.\build.ps1
.\run.ps1 tests       # Run all 21 unit tests
.\run.ps1 cli         # Launch the interactive CLI
.\run.ps1 benchmark   # Run benchmarks and write benchmarks/results.csv
```

To use a specific compiler binary:

```powershell
.\build.ps1 -Compiler 'C:\path\to\g++.exe'
```

### CMake (Cross-Platform)

```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
.\build\ev_cli.exe
```

Run executables from the project root so `data/stations.csv` and `data/roads.csv` resolve automatically, or pass custom CSV files:

```powershell
.\build-direct\ev_cli.exe path\to\stations.csv path\to\roads.csv
```

---

## Interactive CLI Walkthrough

The included sample dataset models a 12-station (`A`–`L`) hill-to-city corridor with 17 directed roads — including a downhill regenerative segment (`A -> B` with `-1.5 kWh` net energy), an isolated station (`J`), and a disconnected two-station component (`K <-> L`).

| Command | Description |
| --- | --- |
| `LIST_STATIONS` | List all charging station IDs and names |
| `LIST_EDGES` | Show each road's consumed, recovered, and net kWh |
| `ROUTE <src> <dst>` | Minimum-energy path between two stations (quote names with spaces) |
| `FROM <src>` | Minimum-energy paths from `<src>` to every station |
| `ALL_PAIRS` | Print the full aligned all-pairs minimum-energy matrix (kWh) |
| `EXIT` | Exit the CLI |

### Sample Session

```text
> ROUTE A B
Ridge Hub -> Valley Charge: A -> B | -1.500000 kWh (net regenerative-energy recovery) | 1 road segments

> ROUTE "Ridge Hub" "City Central"
Ridge Hub -> City Central: A -> B -> C -> D | 1.000000 kWh | 3 road segments

> ROUTE A J
Ridge Hub -> Remote Island: No route

> ALL_PAIRS
kWh |    A     B     C    D    E    F    G    H    I    J    K    L
----+--------------------------------------------------------------
A   |    0  -1.5  -0.5    1    2    2  3.5  4.5    6  inf  inf  inf
B   |   12     0     1  2.5  3.5  3.5    5    6  7.5  inf  inf  inf
...
J   |  inf   inf   inf  inf  inf  inf  inf  inf  inf    0  inf  inf
K   |  inf   inf   inf  inf  inf  inf  inf  inf  inf  inf    0  1.5
L   |  inf   inf   inf  inf  inf  inf  inf  inf  inf  inf  1.8    0
```

- Station IDs take precedence over names; duplicate names require IDs.
- Negative values denote **net regenerative energy recovery**; `inf` denotes unreachable stations.

---

## Testing & Verification

The test suite (`tests/tests.cpp`) validates:
- Empty, single-station, disconnected, parallel-edge, and self-loop graphs
- Positive, negative, and zero-weight edge handling in Bellman-Ford, Dijkstra, and Johnson
- Negative-cycle detection (both connected and disconnected components)
- Cross-validation of Johnson's all-pairs matrix against Floyd-Warshall and Bellman-Ford oracles
- CSV validation, malformed input error reporting, ambiguous station names, and arithmetic overflow protection

Run `.\run.ps1 tests` to execute all 21 tests.

---

## Scope & Limitations

- See [data/FORMAT.md](data/FORMAT.md) for CSV input rules and constraints.
- Road energy costs are static per-segment values (`consumed_kwh - recovered_kwh`).
- This project focuses on graph-theoretic minimum-energy routing and does not model battery capacity / state-of-charge (SoC) constraints, charging durations, or dynamic traffic conditions.
