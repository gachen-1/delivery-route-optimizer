// main.cpp - Delivery Route Optimizer, final application
//
// Interactive menu:   ./route_optimizer <stops.csv>
// One command:        ./route_optimizer <stops.csv> nn|ci|compare [output_route.csv]
#include <chrono>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#include "distance.h"
#include "insertion.h"
#include "route.h"
#include "stops.h"

// Everything known about the currently loaded file.
struct Session {
    std::vector<Stop> stops;
    double** D = nullptr;
    int n = 0;
    std::vector<int> lastRoute;          // most recent route, for saving
    std::string lastName;
};

struct RunResult {
    std::string name;
    std::vector<int> route;
    double km;
    double ms;
};

// Loads a file into the session. Returns false (and keeps nothing) if no route can be planned.
bool loadSession(Session& s, const std::string& file) {
    freeDistanceMatrix(s.D, s.n);
    s.D = nullptr; s.n = 0; s.stops.clear(); s.lastRoute.clear();

    std::cout << "Reading " << file << "\n";
    LoadResult data = loadStops(file);
    if (!data.fileOpened) {
        std::cout << "Error: cannot open file " << file << "\n";
        return false;
    }
    std::cout << "Loaded " << data.stops.size() << " valid stops, skipped "
              << data.badRows << " invalid rows\n";
    if (data.stops.empty()) {
        std::cout << "No valid stops: nothing to plan.\n";
        return false;
    }
    s.stops = data.stops;
    s.n = static_cast<int>(s.stops.size());
    s.D = buildDistanceMatrix(s.stops);
    std::cout << "Depot: " << s.stops[0].id << " " << s.stops[0].name << "\n";
    return true;
}

RunResult runAlgorithm(const Session& s, const std::string& which) {
    RunResult r;
    auto t0 = std::chrono::steady_clock::now();
    if (which == "nn") { r.name = "Nearest Neighbor";   r.route = nearestNeighbor(s.D, s.n); }
    else               { r.name = "Cheapest Insertion"; r.route = cheapestInsertion(s.D, s.n); }
    auto t1 = std::chrono::steady_clock::now();
    r.ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    r.km = routeLength(s.D, r.route);
    return r;
}

void printResult(const Session& s, const RunResult& r) {
    double base = routeLength(s.D, inputOrderRoute(s.n));
    std::cout << std::fixed << std::setprecision(3)
              << "\n" << r.name << " route (stop IDs):\n  ";
    printRoute(s.stops, r.route);
    std::cout << "Route valid:            " << (validateRoute(r.route, s.n) ? "yes" : "NO") << "\n"
              << "Route length:           " << r.km << " km\n"
              << "Input order (baseline): " << base << " km\n";
    if (base > 0)
        std::cout << "Saving vs baseline:     " << std::setprecision(1)
                  << 100.0 * (base - r.km) / base << " %\n" << std::setprecision(3);
    std::cout << "Running time:           " << r.ms << " ms\n";
}

void compareBoth(Session& s) {
    RunResult a = runAlgorithm(s, "nn");
    RunResult b = runAlgorithm(s, "ci");
    double base = routeLength(s.D, inputOrderRoute(s.n));
    printResult(s, a);
    printResult(s, b);
    std::cout << "\nComparison on " << s.n << " stops\n" << std::fixed;
    std::cout << "  " << std::left << std::setw(20) << "Algorithm" << std::right
              << std::setw(12) << "Length km" << std::setw(12) << "vs input" << std::setw(12) << "Time ms" << "\n";
    const RunResult* rs[2] = {&a, &b};
    for (const RunResult* r : rs) {
        std::cout << "  " << std::left << std::setw(20) << r->name << std::right
                  << std::setw(12) << std::setprecision(3) << r->km
                  << std::setw(11) << std::setprecision(1) << (base > 0 ? 100.0 * (base - r->km) / base : 0.0) << "%"
                  << std::setw(12) << std::setprecision(3) << r->ms << "\n";
    }
    if (b.km < a.km - 1e-9)
        std::cout << "Cheapest Insertion is " << std::setprecision(1) << 100.0 * (a.km - b.km) / a.km
                  << " % shorter than Nearest Neighbor.\n";
    else if (a.km < b.km - 1e-9)
        std::cout << "Nearest Neighbor is " << std::setprecision(1) << 100.0 * (b.km - a.km) / b.km
                  << " % shorter than Cheapest Insertion.\n";
    else
        std::cout << "Both routes have the same length.\n";
    s.lastRoute = b.km <= a.km ? b.route : a.route;
    s.lastName = b.km <= a.km ? b.name : a.name;
}

void saveLast(const Session& s, const std::string& file) {
    if (s.lastRoute.empty()) {
        std::cout << "No route yet: run an algorithm first.\n";
        return;
    }
    if (saveRoute(file, s.stops, s.lastRoute, s.D))
        std::cout << s.lastName << " route saved to " << file << "\n";
    else
        std::cout << "Error: cannot write " << file << "\n";
}

// Reads one line and converts it to an integer in [lo, hi]. Returns false on end of input.
bool readChoice(int lo, int hi, int& choice) {
    std::string line;
    while (true) {
        std::cout << "Choice: ";
        if (!std::getline(std::cin, line)) return false;
        try {
            size_t used = 0;
            int v = std::stoi(line, &used);
            if (used == line.size() && v >= lo && v <= hi) { choice = v; return true; }
        } catch (...) {}
        std::cout << "Please enter a number from " << lo << " to " << hi << ".\n";
    }
}

void menu(Session& s) {
    while (true) {
        std::cout << "\n=== Delivery Route Optimizer (" << s.n << " stops loaded) ===\n"
                  << "1. Nearest Neighbor\n2. Cheapest Insertion\n3. Compare both\n"
                  << "4. Save last route to CSV\n5. Load another file\n0. Quit\n";
        int c;
        if (!readChoice(0, 5, c) || c == 0) { std::cout << "Goodbye.\n"; return; }
        if (c == 1 || c == 2) {
            RunResult r = runAlgorithm(s, c == 1 ? "nn" : "ci");
            printResult(s, r);
            s.lastRoute = r.route; s.lastName = r.name;
        } else if (c == 3) {
            compareBoth(s);
        } else if (c == 4) {
            if (s.lastRoute.empty()) { std::cout << "No route yet: run an algorithm first.\n"; continue; }
            std::cout << "Output file name: ";
            std::string f;
            if (std::getline(std::cin, f) && !f.empty()) saveLast(s, f);
            else std::cout << "No file name given.\n";
        } else {
            std::cout << "Input file name: ";
            std::string f;
            Session next;
            if (std::getline(std::cin, f) && loadSession(next, f)) {
                freeDistanceMatrix(s.D, s.n);
                s = next;
                next.D = nullptr;      // ownership moved to s
            } else {
                freeDistanceMatrix(next.D, next.n);
                std::cout << "Keeping the previous file.\n";
            }
        }
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "Usage: ./route_optimizer <stops.csv>                                  (menu)\n"
                     "       ./route_optimizer <stops.csv> nn|ci|compare [output_route.csv]\n";
        return 1;
    }
    Session s;
    if (!loadSession(s, argv[1])) return 1;

    int status = 0;
    if (argc == 2) {
        menu(s);
    } else {
        std::string mode = argv[2];
        if (mode == "nn" || mode == "ci") {
            RunResult r = runAlgorithm(s, mode);
            printResult(s, r);
            s.lastRoute = r.route; s.lastName = r.name;
        } else if (mode == "compare") {
            compareBoth(s);
        } else {
            std::cout << "Error: unknown algorithm '" << mode << "'. Use nn, ci or compare.\n";
            status = 1;
        }
        if (status == 0 && argc >= 4) saveLast(s, argv[3]);
    }
    freeDistanceMatrix(s.D, s.n);
    return status;
}
