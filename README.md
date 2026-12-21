# Electric Vehicle Route Optimizer

![C++14](https://img.shields.io/badge/C%2B%2B-14-00599C?logo=cplusplus)
![Johnson's algorithm](https://img.shields.io/badge/Algorithm-Johnson%27s-orange)
![21 tests passed](https://img.shields.io/badge/Tests-21%20passed-brightgreen)
![No external libraries](https://img.shields.io/badge/External%20libraries-0-success)

Find the **minimum net energy** route between charging stations, including roads where regenerative braking returns more energy than the vehicle consumes. This C++14 command-line tool uses **Johnson's algorithm** to compute routes for every pair of stations when the network loads.

[Build and run](#build-and-run) · [CLI walkthrough](#interactive-cli-walkthrough) · [Benchmarks](#performance-benchmarks) · [CSV format](data/FORMAT.md)

## Why This Matters for Electric Vehicles

Many GPS routing systems optimize for **distance** or **travel time**. For an electric vehicle, the shortest or fastest route can use more battery energy than a longer alternative.

- **Elevation and regenerative braking.** Climbing a hill requires extra energy. On the descent, regenerative braking can return some of that energy to the battery.
- **Negative edge weights.** When a road segment returns more energy than the vehicle consumes, its net energy cost is negative (`consumed_kwh - recovered_kwh < 0`).
- **Why standard Dijkstra can fail.** Dijkstra assumes all edge weights are nonnegative. It can finalize a route to a station before discovering a detour that uses less energy thanks to a downhill segment.
- **Why precompute all pairs?** Fleet dispatchers may need to compare routes between many charging stations throughout the day. Once the optimizer resolves the station indices, it can look up the minimum energy in constant time and reconstruct the route on demand.

This project models the road network as a **directed, weighted graph** and uses **Johnson's algorithm** to handle negative road costs while computing minimum-energy routes between all pairs of stations.

## Project demo

<!-- Add the public recording URL here when available. -->


https://github.com/user-attachments/assets/b6beba6a-e15a-42d4-b30e-1df84bce5d7b


On the road from **Ridge Hub (A)** to **Valley Charge (B)**, the vehicle consumes **1.0 kWh** and recovers **2.5 kWh** through regenerative braking. The optimizer reports **−1.5 kWh**, meaning the battery gains **1.5 kWh** over the trip.

```text
> ROUTE A B
Ridge Hub -> Valley Charge: A -> B | -1.500000 kWh (net regenerative-energy recovery) | 1 road segments
```

| Road | Consumed | Recovered | Net energy |
| --- | ---: | ---: | ---: |
| A → B | 1.0 kWh | 2.5 kWh | −1.5 kWh |

## Key features

- Load directed roads and charging stations from validated CSV files.
- Query by station ID or name, list routes from one source, or display the full energy matrix.
- Handle parallel roads, isolated stations, and disconnected components.
- Detect negative-energy cycles across the network, including disconnected components.

## How it works

### Graph model

Each charging station is a vertex. Each road is a directed edge with a weight in kilowatt-hours.

$$w(u,v) = \text{energy consumed} - \text{energy recovered}$$

### Johnson's algorithm

1. **Compute potentials.** [Bellman-Ford](src/algorithms/BellmanFord.cpp) initializes every distance to zero, equivalent to adding a virtual source with zero-cost edges to every station. It computes a potential $h(v)$ for each station. If it detects a negative cycle, the optimizer rejects the network because repeating that cycle would reduce the modeled energy cost without limit.
2. **Reweight roads.** [Johnson](src/algorithms/Johnson.cpp) computes $w'(u,v) = w(u,v) + h(u) - h(v)$. The potential terms cancel at intermediate stations, so every path between the same endpoints receives the same adjustment.
3. **Compute shortest paths.** [Dijkstra](src/algorithms/Dijkstra.cpp) runs from each station on the nonnegative reweighted graph using a binary heap.
4. **Restore energy costs.** The optimizer converts distances back to kWh using $d(u,v) = d'(u,v) - h(u) + h(v)$. It stores distances and predecessors, then [reconstructs the station sequence](src/utils/PathReconstruction.cpp) when a route is requested.

## Time and space complexity

$V$ counts stations and $E$ counts directed roads, including parallel roads. The priority queue keeps older entries and skips them when popped.

| Operation | Worst-case cost |
| --- | --- |
| Bellman-Ford potentials | $O(V + VE)$ |
| One Dijkstra run | $O(V + E \log(E+1))$ |
| Johnson's algorithm, all sources | $O(V^2 + VE \log(E+1))$ |
| Energy lookup by resolved station indices | $O(1)$ |
| Path reconstruction | $O(V)$ |
| Total optimizer storage | $O(V^2 + E)$ |

Station IDs use a hash table. Looking up a station by name scans up to $V$ stations to detect duplicate names. The two $V \times V$ matrices are the main memory cost for large sparse networks.

## Performance benchmarks

One local run on synthetic directed graphs with four outgoing roads per station produced the following timings. Each graph includes a connected ring and uses generated potentials to avoid negative cycles.

| Stations | Roads | Johnson | Floyd–Warshall |
| ---: | ---: | ---: | ---: |
| 100 | 400 | 3.003 ms | 2.992 ms |
| 250 | 1,000 | 19.974 ms | 37.802 ms |
| 500 | 2,000 | 81.003 ms | — |
| 1,000 | 4,000 | 348.493 ms | — |

The [benchmark](benchmarks/benchmark.cpp) times the algorithms separately from path validation. It checks every reconstructed path. Through 250 stations, it compares the entire distance matrix with Floyd–Warshall. For larger graphs, it compares three source rows with Bellman-Ford. A dash means the benchmark skipped Floyd–Warshall.

Results vary by machine and compiler. The 50-station run measured 0.000 ms for both algorithms and is omitted from the table.

## Build and run

Run commands from the repository root so the CLI can find [stations.csv](data/stations.csv) and [roads.csv](data/roads.csv). The program uses the C++14 standard library and requires no third-party libraries.

### Windows with PowerShell and MinGW

Install a C++14-capable `g++` on your PATH or pass its location with `.\build.ps1 -Compiler 'C:\path\to\g++.exe'`.

```powershell
.\build.ps1
.\run.ps1 tests
.\run.ps1 cli
```

Type `EXIT` to return to PowerShell. Run `.\run.ps1 benchmark` to generate `benchmarks/results.csv` locally.

### CMake on Linux and macOS

Use CMake 3.16 or later with a C++14 compiler and a single-configuration generator such as Unix Makefiles.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
(cd build && ctest --output-on-failure)
./build/ev_cli
```

### CMake on Windows with Visual Studio

From a PowerShell session with the Visual Studio C++ tools installed, use the Visual Studio generator for your version. This example uses Visual Studio 2022.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022"
cmake --build build --config Release
Push-Location build
ctest -C Release --output-on-failure
Pop-Location
.\build\Release\ev_cli.exe
```

### Custom networks

Pass the stations file first and the roads file second. For example, after a PowerShell script build, run the following command with your own [CSV files](data/FORMAT.md).

```powershell
.\build-direct\ev_cli.exe path\to\stations.csv path\to\roads.csv
```

## Interactive CLI walkthrough

The sample network has 12 stations and 17 directed roads. Station `J` is isolated. Stations `K` and `L` form a separate component. Commands are case-sensitive.

| Command | Description |
| --- | --- |
| `LIST_STATIONS` | List all charging station IDs and names |
| `LIST_EDGES` | Show each road's consumed, recovered, and net kWh |
| `ROUTE <src> <dst>` | Minimum-energy path between two stations (quote names with spaces) |
| `FROM <src>` | Minimum-energy paths from `<src>` to every station |
| `ALL_PAIRS` | Print the full aligned all-pairs minimum-energy matrix (kWh) |
| `EXIT` | Exit the CLI |

### Sample session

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

Station IDs take precedence over names. Use IDs when stations share a name. Negative values indicate net energy recovery. The value `inf` means the destination is unreachable.

## Testing and verification

The [test suite](tests/tests.cpp) contains 21 tests covering graph validation, unreachable destinations, parallel edges, self-loops, negative cycles, ambiguous names, malformed CSV input, path reconstruction, and arithmetic overflow.

The tests compare Johnson's results with a hand-calculated matrix and an independent Floyd–Warshall implementation, including 25 deterministic synthetic graphs. The test badge records the last verified local run.

## Project structure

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
│   │   └── NetworkLoader.h/.cpp # CSV parser & schema validation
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

## Scope and limitations

- Energy values come from the input files. Coordinates are optional metadata. The optimizer does not estimate energy from elevation, traffic, or speed.
- Routes minimize total net energy. Battery capacity, initial charge, charging time, and charge limits along the route are outside the model. A low-energy route may still exceed the vehicle's available charge on an early segment.
- [Floating-point comparisons](include/ev/Numeric.h) use an absolute tolerance of `1e-10` kWh. Very small improvements and negative cycles can go undetected. The CLI matrix rounds to two decimal places.

## Future improvements

- Track the battery charge after each road to check whether a vehicle can complete a trip.
- Offer single-source queries for networks too large to store all pairs.
- Use station coordinates to visualize routes and energy recovery.
