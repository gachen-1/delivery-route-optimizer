# Experiments: Nearest Neighbor vs Cheapest Insertion

`experiment.cpp` runs both algorithms on exactly the same inputs and writes the raw
measurements to `results.csv`.

## Reproduce

From the repository root:

```
g++ -std=c++17 -O2 -Wall experiments/experiment.cpp src/stops.cpp src/distance.cpp src/route.cpp src/insertion.cpp src/exact.cpp -o experiment
./experiment
```

The full run takes about 10–30 seconds, depending on the computer.

## What is measured

| Setting | Value |
|---|---|
| Input sizes n (stops including the depot) | 10, 50, 100, 200, 500, 1000 |
| Inputs per size | 5, generated with `std::mt19937` and seed `1000 * n + instance` |
| Stop locations | uniform in latitude 42.28–42.40, longitude −71.18 to −71.00 (Boston area); depot fixed at 42.3318, −71.0950 |
| Timing | `std::chrono::steady_clock`; each algorithm is repeated until at least 200 ms have passed (at least 5 runs) and the average per run is reported |
| Not timed | reading or generating the stops and building the distance matrix, which both algorithms share |
| Solution quality | route length in km; for n = 10 also the gap to the optimal route found by brute force (5 more inputs, seed `7205 + instance`) |
| Memory | extra bytes each algorithm allocates beyond the shared n × n distance matrix (n² × 8 bytes) |

`std::mt19937` produces the same sequence on every platform, so every machine generates the
same inputs. Running times depend on the computer and compiler.

## results.csv columns

`n, instance, algorithm (NN, CI or OPT), length_km, avg_time_ms, repeats, extra_memory_bytes`
