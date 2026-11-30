// exact.h - brute-force optimal route, used only as a reference for testing and evaluation
#ifndef EXACT_H
#define EXACT_H

#include <vector>

// Largest n accepted by bruteForceRoute: (n - 1)! orders are checked.
const int EXACT_MAX_N = 10;

// Tries every order of stops 1..n-1 and returns a shortest route (n + 1 indices).
// Returns an empty vector if n < 1 or n > EXACT_MAX_N.
std::vector<int> bruteForceRoute(double** D, int n);

#endif
