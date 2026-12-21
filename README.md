# Electric Vehicle Route Optimizer

A C++14 directed-graph routing system for computing all-pairs minimum **net energy** paths between EV charging stations using **Johnson's algorithm** (combining Bellman-Ford reweighting and Dijkstra's algorithm).

Each charging station is modeled as a vertex, and each directed road segment has net energy cost `consumed_kwh - recovered_kwh`. Negative edge weights represent net regenerative energy recovery and are preserved rather than filtered out.

## Features

- **All-pairs minimum-energy routing** via Johnson's algorithm (`BellmanFord` potentials + `Dijkstra` per source).
- **Negative-weight & negative-cycle handling**: preserves regenerative-recovery edges and rejects networks containing negative energy cycles.
- **Interactive CLI**: query single routes (`ROUTE`), single-source routes (`FROM`), full all-pairs matrix (`ALL_PAIRS`), stations (`LIST_STATIONS`), and edges (`LIST_EDGES`).
- **Zero external dependencies**: uses only the C++14 standard library.
- **Unit tests & benchmarks**: includes 21 unit tests and a benchmark suite cross-validated against Floyd-Warshall / Bellman-Ford.

## Build & Run

Requires a C++14 compiler (GCC 6.3+, MinGW-w64, Clang, or MSVC).

### Using PowerShell scripts (Windows / MinGW)

```powershell
.\build.ps1
.\run.ps1 tests       # Run all 21 unit tests
.\run.ps1 cli         # Start interactive CLI
.\run.ps1 benchmark   # Run benchmark and write benchmarks/results.csv
```

Or specify a compiler explicitly:

```powershell
.\build.ps1 -Compiler 'C:\path\to\g++.exe'
```

### Using CMake

```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
.\build\ev_cli.exe
```

Run executables from the project root so default `data/stations.csv` and `data/roads.csv` paths resolve. You can also pass custom CSV files: `ev_cli.exe stations.csv roads.csv`.

## Console Example

```text
> ROUTE A B
Ridge Hub -> Valley Charge: A -> B | -1.500000 kWh (net regenerative-energy recovery) | 1 road segments
> ROUTE "Ridge Hub" "City Central"
Ridge Hub -> City Central: A -> B -> C -> D | 1.000000 kWh | 3 road segments
> ROUTE A J
Ridge Hub -> Remote Island: No route
> FROM A
...one route result per station...
> ALL_PAIRS
kWh |    A     B     C    D    E    F    G    H    I    J    K    L
----+--------------------------------------------------------------
A   |    0  -1.5  -0.5    1    2    2  3.5  4.5    6  inf  inf  inf
...
> EXIT
```

- Commands are uppercase. Quote station names containing spaces.
- Station IDs take precedence over names; duplicate names require IDs.
- Negative values represent net regenerative energy recovery in kWh; `inf` means unreachable.

## Data Format & Scope

See [data/FORMAT.md](data/FORMAT.md). The included sample network (`data/stations.csv` and `data/roads.csv`) has 12 stations and 17 directed roads, including an isolated station and a separate two-station component.

Johnson's algorithm rejects a network if a negative cycle is detected anywhere, as the additive minimum-energy objective becomes undefined. This project models net energy per segment and does not model battery capacity, state of charge, charging time, or traffic.
