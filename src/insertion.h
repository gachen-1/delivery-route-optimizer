// insertion.h - Cheapest Insertion using our own circular doubly linked list
#ifndef INSERTION_H
#define INSERTION_H

#include <vector>

// One stop in the partial route. The list is circular: the last node points back to the depot.
struct DNode {
    int stop;
    DNode* prev;
    DNode* next;
};

// Inserts a new node for `stop` directly after node `a` in Θ(1) and returns it.
DNode* insertAfter(DNode* a, int stop);

// Deletes every node of the circular list that starts at head.
void freeList(DNode* head);

// Builds a route by repeatedly inserting the stop whose cheapest insertion
// D[a][k] + D[k][b] - D[a][b] over all edges (a, b) of the current route is smallest.
// Returns n + 1 indices that start and end at the depot (index 0).
std::vector<int> cheapestInsertion(double** D, int n);

#endif
