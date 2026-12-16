# Delivery Route Optimizer

**Planning multi-stop delivery routes in C++ and comparing route-building algorithms**
EECE 7205 Fundamentals of Computer Engineering, Fall 2026, Final Project
Team: Jiachen Hou, Yuxuan Wei, Somber Xie

A delivery driver leaves a depot, visits every stop once and returns to the depot. Choosing
the visiting order is the Traveling Salesman Problem (TSP). This program reads the stops from
a CSV file, computes the great-circle (Haversine) distance between every pair of stops, builds
a route with **Nearest Neighbor** or **Cheapest Insertion**, checks that the route is valid,
and compares the two algorithms by route length and running time.

## Folder layout

```
src/            C++ source code
  stops.h/.cpp      Stop record, CSV loading with validation, Haversine distance
  distance.h/.cpp   n x n distance matrix (dynamically allocated 2D array)
  route.h/.cpp      Nearest Neighbor, route length, route validation, saving
  insertion.h/.cpp  Cheapest Insertion with our own circular doubly linked list
  exact.h/.cpp      brute-force optimal route (n <= 10), used as a reference in tests and experiments
  main.cpp          the application: interactive menu and command-line modes
data/           sample input files (synthetic, see data/README.md)
tests/          unit test program, end-to-end application tests, test input files
experiments/    comparison program, results and instructions (see experiments/README.md)
requirements.txt  tools and packages needed (no third-party packages)
```

## Requirements and setup

No third-party packages or libraries are used: the code needs only a C++17 compiler and the
C++ standard library (listed in `requirements.txt`). `bash` is needed for the application tests.

| System | Install a C++ compiler | Check that it works |
|---|---|---|
| macOS | `xcode-select --install` (Command Line Tools; `g++` runs Apple clang) | `g++ --version` |
| Ubuntu / Debian | `sudo apt install build-essential` | `g++ --version` |
| Windows | install WSL with Ubuntu, then follow the Ubuntu row | `g++ --version` |

Get the code:

```
git clone https://github.com/gachen-1/delivery-route-optimizer.git
cd delivery-route-optimizer
```

Tested with Apple clang 21.0.0 on macOS and with g++ on Linux. All commands below are run from
the repository root.

## Build

From the repository root (macOS with Clang or Linux with g++):

```
g++ -std=c++17 -O2 -Wall src/*.cpp -o route_optimizer
g++ -std=c++17 -O2 -Wall tests/test_runner.cpp src/stops.cpp src/distance.cpp src/route.cpp src/insertion.cpp src/exact.cpp -o test_runner
g++ -std=c++17 -O2 -Wall experiments/experiment.cpp src/stops.cpp src/distance.cpp src/route.cpp src/insertion.cpp src/exact.cpp -o experiment
```

## Run

```
./route_optimizer data/stops_10.csv                          # interactive menu
./route_optimizer data/stops_10.csv nn                       # Nearest Neighbor only
./route_optimizer data/stops_10.csv ci                       # Cheapest Insertion only
./route_optimizer data/stops_10.csv compare                  # both, with a comparison table
./route_optimizer data/stops_10.csv compare my_route.csv     # also saves the shorter route
```

Menu options: 1 Nearest Neighbor, 2 Cheapest Insertion, 3 compare both, 4 save the last
route to CSV, 5 load another file, 0 quit. Invalid choices are rejected and asked again.

Input format: a header row, then `id,name,latitude,longitude` per row. The first data row is
the depot. Invalid rows (wrong field count, non-integer or out-of-range ID, empty name,
non-numeric or non-finite coordinates, coordinates out of range) are skipped and reported
with their line number.

## Test

```
./test_runner                    # 20 unit tests for loading, both algorithms and the reference
bash tests/run_app_tests.sh      # 12 end-to-end tests of the application (needs ./route_optimizer)
```

Run both from the repository root. Each test prints its expected and actual result.

## Reproduce our results

After the three build commands above:

1. **Tests.** `./test_runner` ends with `20 passed, 0 failed`, and
   `bash tests/run_app_tests.sh` ends with `12 passed, 0 failed`.
2. **Worked example.** `./route_optimizer data/stops_10.csv compare` gives
   Nearest Neighbor 31.150 km, Cheapest Insertion 30.365 km (file order: 57.185 km) and
   `Cheapest Insertion is 2.5 % shorter than Nearest Neighbor.`
3. **Comparison experiment.** Keep a copy of our results, then run the experiment
   (about 10–30 seconds). It prints the comparison tables and overwrites `experiments/results.csv`.

   ```
   cp experiments/results.csv results_ours.csv
   ./experiment
   ```

4. **Compare with our run.** The inputs come from `std::mt19937` with fixed seeds, so the
   route lengths and memory figures are the same on every machine; only the running times
   depend on the computer. This command compares every column except the times and prints
   nothing when they match:

   ```
   diff <(cut -d, -f1-4,7 results_ours.csv) <(cut -d, -f1-4,7 experiments/results.csv)
   ```

   To restore our original file afterwards: `git checkout experiments/results.csv`.

The committed `experiments/results.csv` is the run reported in our slides and final report
(Apple M3 Pro). Settings and the meaning of each column are in `experiments/README.md`.

## Status

| Feature | Status |
|---|---|
| CSV loading with validation, Haversine distance matrix | Complete |
| Nearest Neighbor | Complete |
| Cheapest Insertion with our own doubly linked list | Complete |
| Interactive menu and command-line modes, saving routes | Complete |
| Experimental comparison on six input sizes | Complete |
| 20 unit tests and 12 application tests | Complete |
| 2-opt improvement | Not implemented (future work) |
| Exact solver for larger inputs (branch and bound) | Not implemented; brute force is used only for n <= 10 as a reference |

## Known limitations

- Both algorithms are heuristics: neither guarantees the shortest route, and Cheapest Insertion
  is not shorter than Nearest Neighbor on every input.
- Cheapest Insertion is Θ(n³); about 0.5–1 s for 1000 stops.
- The distance matrix needs n² × 8 bytes (8 MB for 1000 stops).
- Coordinates must be latitude and longitude. Names cannot contain commas.
- One vehicle only; no capacity limits, time windows or road distances (straight-line distance).
- All data is synthetic.

## Data and external resources

- All sample data is synthetic (`data/README.md`, `experiments/README.md`).
- Only the C++ standard library is used; no external code or libraries.
- The Haversine great-circle distance formula and the Nearest Neighbor and Cheapest Insertion
  heuristics are standard methods described in Rosenkrantz, Stearns and Lewis (1977) and
  Johnson and McGeoch (1997).

## AI use

AI assistance is documented in each member's iteration report, following the course AI-use
policy. Every member has read, run and tested the submitted code. For the final submission,
`requirements.txt` and the "Requirements and setup" and "Reproduce our results" sections of
this README were drafted with Claude (Anthropic, Claude Opus 5.5); the team checked every step.
