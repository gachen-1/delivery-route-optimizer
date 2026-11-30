// insertion.cpp - Cheapest Insertion and the doubly linked list it uses
#include "insertion.h"

DNode* insertAfter(DNode* a, int stop) {
    DNode* node = new DNode{stop, a, a->next};
    a->next->prev = node;
    a->next = node;
    return node;
}

void freeList(DNode* head) {
    if (head == nullptr) return;
    DNode* cur = head->next;
    while (cur != head) {
        DNode* nxt = cur->next;      // save the next node before deleting this one
        delete cur;
        cur = nxt;
    }
    delete head;
}

std::vector<int> cheapestInsertion(double** D, int n) {
    std::vector<int> route;
    if (n < 1) return route;

    DNode* head = new DNode{0, nullptr, nullptr};   // the depot
    head->next = head;
    head->prev = head;
    bool* inTour = new bool[n];
    for (int j = 0; j < n; j++) inTour[j] = false;
    inTour[0] = true;

    if (n >= 2) {
        int first = 1;                              // start with the stop closest to the depot
        for (int j = 2; j < n; j++)
            if (D[0][j] < D[0][first]) first = j;
        insertAfter(head, first);
        inTour[first] = true;
    }

    for (int step = 2; step < n; step++) {
        int bestK = -1;
        DNode* bestA = nullptr;
        double bestCost = 0.0;
        for (int k = 1; k < n; k++) {               // every stop not yet in the route
            if (inTour[k]) continue;
            DNode* a = head;
            do {                                    // every edge (a, a->next) of the route
                DNode* b = a->next;
                double cost = D[a->stop][k] + D[k][b->stop] - D[a->stop][b->stop];
                if (bestK == -1 || cost < bestCost) {
                    bestCost = cost;
                    bestK = k;
                    bestA = a;
                }
                a = b;
            } while (a != head);
        }
        insertAfter(bestA, bestK);
        inTour[bestK] = true;
    }

    DNode* cur = head;                              // read the route from the depot
    do {
        route.push_back(cur->stop);
        cur = cur->next;
    } while (cur != head);
    route.push_back(0);                             // return to the depot

    freeList(head);
    delete[] inTour;
    return route;
}
