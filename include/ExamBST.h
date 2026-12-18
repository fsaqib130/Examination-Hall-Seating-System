#pragma once
// Binary Search Tree of exams keyed by (slot*100 + courseIdx).
// In-order traversal therefore lists the timetable in chronological order.
// insert/remove/contains: O(h) = O(log n) average, O(n) worst case (skewed tree).
#include "Models.h"

class ExamBST {
    struct Node {
        int key; Exam exam; Node *left, *right;
        Node(int k, const Exam& e) : key(k), exam(e), left(nullptr), right(nullptr) {}
    };
    Node* root;
    int count;

    Node* insertRec(Node* n, int key, const Exam& e) {            // recursion
        if (!n) { ++count; return new Node(key, e); }
        if (key < n->key) n->left = insertRec(n->left, key, e);
        else if (key > n->key) n->right = insertRec(n->right, key, e);
        else n->exam = e;
        return n;
    }
    Node* minNode(Node* n) const { while (n->left) n = n->left; return n; }
    Node* removeRec(Node* n, int key, bool& removed) {
        if (!n) return nullptr;
        if (key < n->key) n->left = removeRec(n->left, key, removed);
        else if (key > n->key) n->right = removeRec(n->right, key, removed);
        else {
            removed = true;
            if (!n->left)  { Node* r = n->right; delete n; return r; }   // 0 or 1 child
            if (!n->right) { Node* l = n->left;  delete n; return l; }
            Node* s = minNode(n->right);                                 // 2 children: use in-order successor
            n->key = s->key; n->exam = s->exam;
            bool dummy = false;
            n->right = removeRec(n->right, s->key, dummy);
        }
        return n;
    }
    template <typename F> void inorderRec(Node* n, F& visit) const {
        if (!n) return;
        inorderRec(n->left, visit); visit(n->exam); inorderRec(n->right, visit);
    }
    int heightRec(Node* n) const {
        if (!n) return 0;
        int l = heightRec(n->left), r = heightRec(n->right);
        return 1 + (l > r ? l : r);
    }
    void destroy(Node* n) { if (!n) return; destroy(n->left); destroy(n->right); delete n; }
public:
    ExamBST() : root(nullptr), count(0) {}
    ~ExamBST() { clear(); }
    ExamBST(const ExamBST&) = delete;
    ExamBST& operator=(const ExamBST&) = delete;

    void insert(const Exam& e) { root = insertRec(root, e.slot * 100 + e.courseIdx, e); }
    bool remove(int slot, int courseIdx) {
        bool removed = false;
        root = removeRec(root, slot * 100 + courseIdx, removed);
        if (removed) --count;
        return removed;
    }
    bool contains(int slot, int courseIdx) const {
        int key = slot * 100 + courseIdx;
        Node* n = root;
        while (n) { if (key == n->key) return true; n = key < n->key ? n->left : n->right; }
        return false;
    }
    template <typename F> void inorder(F visit) const { inorderRec(root, visit); }
    int height() const { return heightRec(root); }
    int size() const { return count; }
    void clear() { destroy(root); root = nullptr; count = 0; }
};
