#pragma once
// Undirected "clash" graph: vertex = course, edge = at least one student takes both courses.
// Welsh-Powell greedy colouring gives every course a slot so that clashing courses never
// share a slot.  Colours = exam slots.      Time: O(V^2 + E)   Space: O(V + E)
#include "Models.h"
#include "Algorithms.h"

class ConflictGraph {
    int n;
    SinglyLinkedList<int> adj[MAX_COURSES];     // adjacency lists
public:
    ConflictGraph() : n(0) {}
    void init(int vertices) { n = vertices; }
    int vertices() const { return n; }
    bool hasEdge(int u, int v) const {
        for (SNode<int>* p = adj[u].first(); p; p = p->next) if (p->data == v) return true;
        return false;
    }
    void addEdge(int u, int v) {
        if (u == v || hasEdge(u, v)) return;
        adj[u].pushBack(v); adj[v].pushBack(u);
    }
    int degree(int u) const { return adj[u].size(); }
    const SinglyLinkedList<int>& neighbors(int u) const { return adj[u]; }

    // Fills color[0..n-1]; returns number of colours used.
    int colorWelshPowell(int color[]) const {
        int order[MAX_COURSES];
        for (int i = 0; i < n; ++i) { order[i] = i; color[i] = -1; }
        Algo::insertionSort(order, n, [this](int a, int b) { return degree(a) > degree(b); });  // highest degree first
        int colored = 0, c = 0;
        while (colored < n) {
            for (int k = 0; k < n; ++k) {
                int v = order[k];
                if (color[v] != -1) continue;
                bool ok = true;
                for (SNode<int>* p = adj[v].first(); p; p = p->next)
                    if (color[p->data] == c) { ok = false; break; }
                if (ok) { color[v] = c; ++colored; }
            }
            ++c;
        }
        return c;
    }
};
