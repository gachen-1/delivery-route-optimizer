// exact.cpp - brute-force optimal route for small inputs
#include "exact.h"

#include <algorithm>

std::vector<int> bruteForceRoute(double** D, int n) {
    std::vector<int> best;
    if (n < 1 || n > EXACT_MAX_N) return best;

    std::vector<int> order;                     // stops 1..n-1 in increasing order
    for (int i = 1; i < n; i++) order.push_back(i);

    double bestLen = -1.0;
    do {
        double len = 0.0;
        int prev = 0;
        for (int s : order) { len += D[prev][s]; prev = s; }
        len += D[prev][0];
        if (bestLen < 0 || len < bestLen) {
            bestLen = len;
            best.assign(1, 0);
            best.insert(best.end(), order.begin(), order.end());
            best.push_back(0);
        }
    } while (std::next_permutation(order.begin(), order.end()));
    return best;
}
