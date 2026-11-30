// experiment.cpp - compares Nearest Neighbor and Cheapest Insertion on the same inputs
//
// Build and run from the repository root:
//   g++ -std=c++17 -O2 -Wall experiments/experiment.cpp src/stops.cpp src/distance.cpp
//       src/route.cpp src/insertion.cpp src/exact.cpp -o experiment   (one line)
//   ./experiment
// Writes experiments/results.csv (one row per instance and algorithm).
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "../src/distance.h"
#include "../src/exact.h"
#include "../src/insertion.h"
#include "../src/route.h"
#include "../src/stops.h"

const int SIZES[] = {10, 50, 100, 200, 500, 1000};
const int INSTANCES = 5;            // different random inputs per size
const double MIN_TOTAL_MS = 200.0;  // repeat each run until at least this much time has passed
const int MIN_REPEATS = 5;

// Synthetic stops inside the Boston area. std::mt19937 produces the same numbers on every
// platform, so the inputs are identical on every machine (the distributions are not used for
// that reason).
std::vector<Stop> makeStops(int n, uint32_t seed) {
    std::mt19937 gen(seed);
    auto u = [&gen]() { return gen() / 4294967296.0; };      // uniform in [0, 1)
    std::vector<Stop> s;
    s.push_back({0, "Depot", 42.3318, -71.0950});
    for (int i = 1; i < n; i++)
        s.push_back({i, "Stop " + std::to_string(i), 42.28 + 0.12 * u(), -71.18 + 0.18 * u()});
    return s;
}

// Average time per call in milliseconds over at least MIN_REPEATS calls and MIN_TOTAL_MS.
template <class F>
double timeIt(F f, int& repeats) {
    using clk = std::chrono::steady_clock;
    repeats = 0;
    auto t0 = clk::now();
    double elapsed = 0.0;
    while (repeats < MIN_REPEATS || elapsed < MIN_TOTAL_MS) {
        f();
        repeats++;
        elapsed = std::chrono::duration<double, std::milli>(clk::now() - t0).count();
    }
    return elapsed / repeats;
}

int main() {
#if defined(__clang__)
    std::cout << "Compiler: clang " << __clang_version__ << "\n";
#elif defined(__GNUC__)
    std::cout << "Compiler: g++ " << __VERSION__ << "\n";
#endif
    std::cout << "Instances per size: " << INSTANCES << ", each run repeated until >= "
              << MIN_TOTAL_MS << " ms (at least " << MIN_REPEATS << " runs)\n\n";

    std::ofstream csv("experiments/results.csv");
    csv << "n,instance,algorithm,length_km,avg_time_ms,repeats,extra_memory_bytes\n";

    std::cout << std::fixed;
    std::cout << std::setw(6) << "n" << std::setw(14) << "NN time ms" << std::setw(14) << "CI time ms"
              << std::setw(13) << "NN km" << std::setw(13) << "CI km" << std::setw(16) << "CI shorter by"
              << std::setw(14) << "CI better on" << "\n";

    for (int n : SIZES) {
        double sumTnn = 0, sumTci = 0, sumLnn = 0, sumLci = 0, sumGain = 0;
        int ciBetter = 0;
        for (int inst = 1; inst <= INSTANCES; inst++) {
            std::vector<Stop> stops = makeStops(n, 1000u * n + inst);
            double** D = buildDistanceMatrix(stops);
            std::vector<int> rNN, rCI;
            int repNN, repCI;
            double tNN = timeIt([&] { rNN = nearestNeighbor(D, n); }, repNN);
            double tCI = timeIt([&] { rCI = cheapestInsertion(D, n); }, repCI);
            if (!validateRoute(rNN, n) || !validateRoute(rCI, n)) {
                std::cout << "Invalid route at n = " << n << "\n";
                return 1;
            }
            double lNN = routeLength(D, rNN), lCI = routeLength(D, rCI);
            // Extra memory beyond the shared n x n distance matrix (n * n * 8 bytes):
            long memNN = n * (long)sizeof(bool) + (n + 1) * (long)sizeof(int);
            long memCI = n * (long)sizeof(DNode) + n * (long)sizeof(bool) + (n + 1) * (long)sizeof(int);
            csv << n << "," << inst << ",NN," << lNN << "," << tNN << "," << repNN << "," << memNN << "\n";
            csv << n << "," << inst << ",CI," << lCI << "," << tCI << "," << repCI << "," << memCI << "\n";
            sumTnn += tNN; sumTci += tCI; sumLnn += lNN; sumLci += lCI;
            sumGain += 100.0 * (lNN - lCI) / lNN;
            if (lCI < lNN) ciBetter++;
            freeDistanceMatrix(D, n);
        }
        std::cout << std::setw(6) << n
                  << std::setw(14) << std::setprecision(4) << sumTnn / INSTANCES
                  << std::setw(14) << std::setprecision(4) << sumTci / INSTANCES
                  << std::setw(13) << std::setprecision(2) << sumLnn / INSTANCES
                  << std::setw(13) << std::setprecision(2) << sumLci / INSTANCES
                  << std::setw(15) << std::setprecision(1) << sumGain / INSTANCES << "%"
                  << std::setw(10) << ciBetter << " of " << INSTANCES << "\n";
    }

    // Solution quality against the exact optimum, possible only for small inputs.
    const int N_EXACT = 10;
    std::cout << "\nGap to the optimal route (brute force), n = " << N_EXACT << "\n"
              << std::setw(10) << "instance" << std::setw(12) << "optimal km"
              << std::setw(12) << "NN gap" << std::setw(12) << "CI gap" << "\n";
    double gNN = 0, gCI = 0;
    for (int inst = 1; inst <= INSTANCES; inst++) {
        std::vector<Stop> stops = makeStops(N_EXACT, 7205u + inst);
        double** D = buildDistanceMatrix(stops);
        double opt = routeLength(D, bruteForceRoute(D, N_EXACT));
        double a = 100.0 * (routeLength(D, nearestNeighbor(D, N_EXACT)) - opt) / opt;
        double b = 100.0 * (routeLength(D, cheapestInsertion(D, N_EXACT)) - opt) / opt;
        std::cout << std::setw(10) << inst << std::setw(12) << std::setprecision(3) << opt
                  << std::setw(11) << std::setprecision(1) << a << "%"
                  << std::setw(11) << b << "%" << "\n";
        csv << N_EXACT << "," << inst << ",OPT," << opt << ",,,\n";
        gNN += a; gCI += b;
        freeDistanceMatrix(D, N_EXACT);
    }
    std::cout << std::setw(10) << "average" << std::setw(12) << ""
              << std::setw(11) << gNN / INSTANCES << "%" << std::setw(11) << gCI / INSTANCES << "%\n";
    std::cout << "\nRaw results written to experiments/results.csv\n";
    return 0;
}
