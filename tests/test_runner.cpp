// test_runner.cpp - automated tests for both algorithms and the shared modules
// Build from the repository root (one line):
//   g++ -std=c++17 -O2 -Wall tests/test_runner.cpp src/stops.cpp src/distance.cpp src/route.cpp
//       src/insertion.cpp src/exact.cpp -o test_runner
// Run from the repository root: ./test_runner
#include <cmath>
#include <iomanip>
#include <sstream>
#include <iostream>
#include <string>

#include "../src/distance.h"
#include "../src/exact.h"
#include "../src/insertion.h"
#include "../src/route.h"
#include "../src/stops.h"

int passed = 0, failed = 0;

void report(const std::string& name, const std::string& expected,
            const std::string& actual, bool ok) {
    std::cout << (ok ? "PASS  " : "FAIL  ") << name << "\n"
              << "      expected: " << expected << "\n"
              << "      actual:   " << actual << "\n";
    if (ok) passed++; else failed++;
}

std::string fmt(double x) {
    std::ostringstream s;
    s << std::fixed << std::setprecision(3) << x;
    return s.str();
}

std::string routeText(const std::vector<int>& r) {
    std::string t;
    for (size_t i = 0; i < r.size(); i++) t += std::to_string(r[i]) + (i + 1 < r.size() ? " " : "");
    return t;
}

// Loads a file, runs Nearest Neighbor and returns the route length (or -1 on failure).
double runNN(const std::string& file, int& n, bool& valid, std::vector<int>& route) {
    LoadResult data = loadStops(file);
    n = static_cast<int>(data.stops.size());
    valid = false;
    if (!data.fileOpened || n == 0) return -1;
    double** D = buildDistanceMatrix(data.stops);
    route = nearestNeighbor(D, n);
    valid = validateRoute(route, n);
    double len = routeLength(D, route);
    freeDistanceMatrix(D, n);
    return len;
}

int main() {
    int n; bool valid; std::vector<int> route;

    // T1 normal: four corners of a small square; NN must follow the perimeter.
    {
        double side = haversine({0, "a", 0.00, 0.00}, {1, "b", 0.01, 0.00});
        double len = runNN("tests/data/square.csv", n, valid, route);
        bool ok = valid && std::fabs(len - 4 * side) < 0.01;
        report("T1 normal: square, 4 stops",
               "valid route, length = 4 x side = " + fmt(4 * side) + " km",
               std::string(valid ? "valid" : "invalid") + ", route " + routeText(route) +
               ", length " + fmt(len) + " km", ok);
    }
    // T2 normal: 10 Boston stops; route valid and shorter than input order.
    {
        LoadResult data = loadStops("data/stops_10.csv");
        int m = static_cast<int>(data.stops.size());
        double** D = buildDistanceMatrix(data.stops);
        std::vector<int> r = nearestNeighbor(D, m);
        double nn = routeLength(D, r), base = routeLength(D, inputOrderRoute(m));
        bool ok = m == 10 && validateRoute(r, m) && nn < base;
        report("T2 normal: data/stops_10.csv",
               "10 stops, valid route, NN shorter than input order",
               std::to_string(m) + " stops, NN " + fmt(nn) + " km vs input order " + fmt(base) + " km", ok);
        freeDistanceMatrix(D, m);
    }
    // T3 boundary: depot only (n = 1).
    {
        double len = runNN("tests/data/depot_only.csv", n, valid, route);
        bool ok = n == 1 && valid && routeText(route) == "0 0" && len == 0.0;
        report("T3 boundary: depot only", "route 0 0, length 0.000 km",
               "route " + routeText(route) + ", length " + fmt(len) + " km", ok);
    }
    // T4 boundary: depot and one stop (n = 2).
    {
        LoadResult data = loadStops("tests/data/two_stops.csv");
        double d = haversine(data.stops[0], data.stops[1]);
        double len = runNN("tests/data/two_stops.csv", n, valid, route);
        bool ok = valid && routeText(route) == "0 1 0" && std::fabs(len - 2 * d) < 1e-9;
        report("T4 boundary: depot and one stop", "route 0 1 0, length 2 x D[0][1] = " + fmt(2 * d) + " km",
               "route " + routeText(route) + ", length " + fmt(len) + " km", ok);
    }
    // T5 boundary: two stops with identical coordinates.
    {
        LoadResult data = loadStops("tests/data/duplicate_coords.csv");
        double d = haversine(data.stops[1], data.stops[2]);
        runNN("tests/data/duplicate_coords.csv", n, valid, route);
        bool ok = d == 0.0 && valid;
        report("T5 boundary: identical coordinates", "distance 0.000 km between them, route valid",
               "distance " + fmt(d) + " km, route " + (valid ? "valid" : "invalid"), ok);
    }
    // T6 invalid: rows with missing fields, text, bad range, missing id and empty name.
    {
        std::cout << "(T6 loader messages)\n";
        LoadResult data = loadStops("tests/data/invalid_rows.csv");
        bool ok = data.fileOpened && data.stops.size() == 5 && data.badRows == 5;
        report("T6 invalid: 5 bad rows mixed with 5 good rows", "5 stops loaded, 5 rows skipped",
               std::to_string(data.stops.size()) + " stops loaded, " + std::to_string(data.badRows) + " rows skipped", ok);
    }
    // T7 invalid: file does not exist.
    {
        LoadResult data = loadStops("tests/data/no_such_file.csv");
        report("T7 invalid: missing file", "file not opened, no crash",
               data.fileOpened ? "file opened" : "file not opened", !data.fileOpened);
    }
    // T8 empty: header only, no stops.
    {
        LoadResult data = loadStops("tests/data/header_only.csv");
        bool ok = data.fileOpened && data.stops.empty() && data.badRows == 0;
        report("T8 empty: header only", "0 stops, 0 rows skipped",
               std::to_string(data.stops.size()) + " stops, " + std::to_string(data.badRows) + " rows skipped", ok);
    }
    // T9 validateRoute rejects broken routes.
    {
        bool a = !validateRoute({0, 1, 1, 0}, 3);      // stop 1 twice, stop 2 missing
        bool b = !validateRoute({1, 0, 2, 1}, 3);      // does not start at the depot
        bool c = !validateRoute({0, 1, 2}, 3);         // does not return to the depot
        report("T9 validateRoute on broken routes", "all three rejected",
               std::string(a && b && c ? "all three rejected" : "at least one accepted"), a && b && c);
    }
    // T10 larger input: 200 stops.
    {
        LoadResult data = loadStops("data/stops_200.csv");
        int m = static_cast<int>(data.stops.size());
        double** D = buildDistanceMatrix(data.stops);
        std::vector<int> r = nearestNeighbor(D, m);
        double nn = routeLength(D, r), base = routeLength(D, inputOrderRoute(m));
        bool ok = m == 200 && validateRoute(r, m) && nn < base;
        report("T10 larger input: data/stops_200.csv",
               "200 stops, valid route, NN shorter than input order",
               std::to_string(m) + " stops, NN " + fmt(nn) + " km vs input order " + fmt(base) + " km", ok);
        freeDistanceMatrix(D, m);
    }


    // ---------- Cheapest Insertion and the brute-force reference (added in Iteration 4) ----------

    // Loads a file and returns its distance matrix (caller frees it).
    auto load = [](const std::string& file, int& m) {
        LoadResult data = loadStops(file);
        m = static_cast<int>(data.stops.size());
        return buildDistanceMatrix(data.stops);
    };

    // T11 normal: Cheapest Insertion on the square follows the perimeter.
    {
        int m; double** D = load("tests/data/square.csv", m);
        double side = haversine({0, "a", 0.00, 0.00}, {1, "b", 0.01, 0.00});
        std::vector<int> r = cheapestInsertion(D, m);
        double len = routeLength(D, r);
        report("T11 CI normal: square, 4 stops", "valid route, length = " + fmt(4 * side) + " km",
               std::string(validateRoute(r, m) ? "valid" : "invalid") + ", route " + routeText(r) + ", length " + fmt(len) + " km",
               validateRoute(r, m) && std::fabs(len - 4 * side) < 0.01);
        freeDistanceMatrix(D, m);
    }
    // T12 boundary: Cheapest Insertion with the depot only and with depot + one stop.
    {
        int m1, m2;
        double** D1 = load("tests/data/depot_only.csv", m1);
        double** D2 = load("tests/data/two_stops.csv", m2);
        std::string a = routeText(cheapestInsertion(D1, m1)), b = routeText(cheapestInsertion(D2, m2));
        report("T12 CI boundary: n = 1 and n = 2", "routes 0 0 and 0 1 0", "routes " + a + " and " + b,
               a == "0 0" && b == "0 1 0");
        freeDistanceMatrix(D1, m1); freeDistanceMatrix(D2, m2);
    }
    // T13 boundary: identical coordinates do not break the insertion cost.
    {
        int m; double** D = load("tests/data/duplicate_coords.csv", m);
        std::vector<int> r = cheapestInsertion(D, m);
        report("T13 CI boundary: identical coordinates", "valid route with all 4 stops",
               std::string(validateRoute(r, m) ? "valid" : "invalid") + ", route " + routeText(r), validateRoute(r, m));
        freeDistanceMatrix(D, m);
    }
    // T14 normal: both algorithms on data/stops_10.csv against the exact optimum.
    {
        int m; double** D = load("data/stops_10.csv", m);
        double opt = routeLength(D, bruteForceRoute(D, m));
        double nn = routeLength(D, nearestNeighbor(D, m)), ci = routeLength(D, cheapestInsertion(D, m));
        bool ok = validateRoute(cheapestInsertion(D, m), m) && nn >= opt - 1e-9 && ci >= opt - 1e-9;
        report("T14 NN and CI vs optimum: data/stops_10.csv", "both valid and never shorter than the optimum",
               "optimum " + fmt(opt) + ", NN " + fmt(nn) + ", CI " + fmt(ci) + " km", ok);
        freeDistanceMatrix(D, m);
    }
    // T15 correctness of the reference: brute force on the square equals the perimeter.
    {
        int m; double** D = load("tests/data/square.csv", m);
        double side = haversine({0, "a", 0.00, 0.00}, {1, "b", 0.01, 0.00});
        double opt = routeLength(D, bruteForceRoute(D, m));
        report("T15 brute force: square", "optimum = 4 x side = " + fmt(4 * side) + " km", fmt(opt) + " km",
               std::fabs(opt - 4 * side) < 0.01);
        freeDistanceMatrix(D, m);
    }
    // T16 boundary: brute force refuses inputs that are too large.
    {
        int m; double** D = load("data/stops_200.csv", m);
        bool ok = bruteForceRoute(D, m).empty();
        report("T16 brute force: n = 200 > limit", "empty result, no long run", ok ? "empty result" : "returned a route", ok);
        freeDistanceMatrix(D, m);
    }
    // T17 larger input: Cheapest Insertion on 200 stops.
    {
        int m; double** D = load("data/stops_200.csv", m);
        std::vector<int> r = cheapestInsertion(D, m);
        double ci = routeLength(D, r), base = routeLength(D, inputOrderRoute(m));
        bool ok = m == 200 && validateRoute(r, m) && ci < base;
        report("T17 CI larger input: data/stops_200.csv", "200 stops, valid route, shorter than input order",
               std::to_string(m) + " stops, CI " + fmt(ci) + " km vs input order " + fmt(base) + " km", ok);
        freeDistanceMatrix(D, m);
    }
    // T18 determinism: two runs on the same input give the same route.
    {
        int m; double** D = load("data/stops_200.csv", m);
        bool ok = cheapestInsertion(D, m) == cheapestInsertion(D, m) && nearestNeighbor(D, m) == nearestNeighbor(D, m);
        report("T18 determinism: CI and NN run twice", "identical routes", ok ? "identical routes" : "routes differ", ok);
        freeDistanceMatrix(D, m);
    }
    // T19 linked list: insertAfter links both directions.
    {
        DNode* head = new DNode{0, nullptr, nullptr};
        head->next = head; head->prev = head;
        DNode* x = insertAfter(head, 5);
        insertAfter(head, 3);                       // list is now 0 3 5
        bool ok = head->next->stop == 3 && head->next->next == x && x->next == head &&
                  head->prev == x && x->prev->stop == 3;
        report("T19 doubly linked list: insertAfter", "order 0 3 5, prev and next links consistent",
               ok ? "order 0 3 5, links consistent" : "links broken", ok);
        freeList(head);
    }
    // T20 invalid: non-finite coordinates and an ID outside the int range are skipped.
    {
        std::cout << "(T20 loader messages)\n";
        LoadResult data = loadStops("tests/data/nonfinite.csv");
        bool ok = data.stops.size() == 3 && data.badRows == 3;
        report("T20 invalid: nan, inf and an overflowing ID", "3 stops loaded, 3 rows skipped",
               std::to_string(data.stops.size()) + " stops loaded, " + std::to_string(data.badRows) + " rows skipped", ok);
    }

    std::cout << "\n" << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
