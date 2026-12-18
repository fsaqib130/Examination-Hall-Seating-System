#pragma once
// ============================================================================
//  Data-structure library written from scratch (no STL containers).
//    SinglyLinkedList, DoublyLinkedList, CircularLinkedList,
//    ArrayStack, LinkedStack, ArrayQueue (circular), LinkedQueue
// ============================================================================

// ---------------------------------------------------------------- Singly list
template <typename T>
struct SNode {
    T data;
    SNode* next;
    explicit SNode(const T& d) : data(d), next(nullptr) {}
};

template <typename T>
class SinglyLinkedList {
    SNode<T>* head;
    SNode<T>* tail;
    int count;
public:
    SinglyLinkedList() : head(nullptr), tail(nullptr), count(0) {}
    ~SinglyLinkedList() { clear(); }
    SinglyLinkedList(const SinglyLinkedList&) = delete;
    SinglyLinkedList& operator=(const SinglyLinkedList&) = delete;

    void pushBack(const T& v) {                      // O(1) thanks to the tail pointer
        SNode<T>* n = new SNode<T>(v);
        if (tail) tail->next = n; else head = n;
        tail = n; ++count;
    }
    void pushFront(const T& v) {                     // O(1)
        SNode<T>* n = new SNode<T>(v);
        n->next = head; head = n;
        if (!tail) tail = n;
        ++count;
    }
    // Removes every node for which pred(data) is true. Returns how many were removed. O(n)
    template <typename Pred>
    int removeIf(Pred pred) {
        int removed = 0;
        SNode<T>* prev = nullptr;
        SNode<T>* cur = head;
        while (cur) {
            SNode<T>* nxt = cur->next;
            if (pred(cur->data)) {
                if (prev) prev->next = nxt; else head = nxt;
                if (cur == tail) tail = prev;
                delete cur; --count; ++removed;
            } else prev = cur;
            cur = nxt;
        }
        return removed;
    }
    bool remove(const T& v) { return removeIf([&](const T& x) { return x == v; }) > 0; }   // O(n)
    SNode<T>* first() const { return head; }
    int size() const { return count; }
    bool empty() const { return count == 0; }
    void clear() {
        while (head) { SNode<T>* n = head; head = head->next; delete n; }
        tail = nullptr; count = 0;
    }
};

// ---------------------------------------------------------------- Doubly list
// Has a built-in cursor so a user can walk forward / backward in O(1) per step.
template <typename T>
class DoublyLinkedList {
    struct DNode {
        T data; DNode* prev; DNode* next;
        explicit DNode(const T& d) : data(d), prev(nullptr), next(nullptr) {}
    };
    DNode *head, *tail, *cursor;
    int count, pos;
public:
    DoublyLinkedList() : head(nullptr), tail(nullptr), cursor(nullptr), count(0), pos(0) {}
    ~DoublyLinkedList() { clear(); }
    DoublyLinkedList(const DoublyLinkedList&) = delete;
    DoublyLinkedList& operator=(const DoublyLinkedList&) = delete;

    void pushBack(const T& v) {                      // O(1)
        DNode* n = new DNode(v);
        n->prev = tail;
        if (tail) tail->next = n; else { head = n; cursor = n; }
        tail = n; ++count;
    }
    bool empty() const { return count == 0; }
    int size() const { return count; }
    int position() const { return pos; }
    void resetCursor() { cursor = head; pos = 0; }
    T& current() { return cursor->data; }
    bool moveNext() { if (cursor && cursor->next) { cursor = cursor->next; ++pos; return true; } return false; }  // O(1)
    bool movePrev() { if (cursor && cursor->prev) { cursor = cursor->prev; --pos; return true; } return false; }  // O(1)
    void clear() {
        while (head) { DNode* n = head; head = head->next; delete n; }
        tail = cursor = nullptr; count = 0; pos = 0;
    }
};

// ------------------------------------------------------------- Circular list
// Used for round-robin ("take turns") scheduling.
template <typename T>
class CircularLinkedList {
    struct CNode {
        T data; CNode* next;
        explicit CNode(const T& d) : data(d), next(nullptr) {}
    };
    CNode* last;     // last->next is the first node
    CNode* turn;     // whose turn is it now
    int count;
public:
    CircularLinkedList() : last(nullptr), turn(nullptr), count(0) {}
    ~CircularLinkedList() { clear(); }
    CircularLinkedList(const CircularLinkedList&) = delete;
    CircularLinkedList& operator=(const CircularLinkedList&) = delete;

    void add(const T& v) {                           // O(1)
        CNode* n = new CNode(v);
        if (!last) { n->next = n; last = n; turn = n; }
        else { n->next = last->next; last->next = n; last = n; }
        ++count;
    }
    T& nextTurn() { T& v = turn->data; turn = turn->next; return v; }   // O(1), wraps around
    void resetTurn() { if (last) turn = last->next; }
    int size() const { return count; }
    void clear() {
        if (!last) return;
        CNode* cur = last->next;
        last->next = nullptr;                        // break the circle, then delete normally
        while (cur) { CNode* n = cur; cur = cur->next; delete n; }
        last = turn = nullptr; count = 0;
    }
};

// ---------------------------------------------------------------- Array stack
template <typename T, int CAP = 50>
class ArrayStack {
    T data[CAP];
    int topIdx;
public:
    ArrayStack() : topIdx(-1) {}
    bool push(const T& v) { if (topIdx == CAP - 1) return false; data[++topIdx] = v; return true; }   // O(1)
    // When full, the oldest entry (bottom) is discarded: O(CAP) shift, otherwise O(1).
    void pushDropOldest(const T& v) {
        if (topIdx == CAP - 1) { for (int i = 1; i < CAP; ++i) data[i - 1] = data[i]; --topIdx; }
        data[++topIdx] = v;
    }
    bool pop(T& out) { if (topIdx < 0) return false; out = data[topIdx--]; return true; }            // O(1)
    bool peek(T& out) const { if (topIdx < 0) return false; out = data[topIdx]; return true; }
    bool empty() const { return topIdx < 0; }
    int size() const { return topIdx + 1; }
};

// --------------------------------------------------------------- Linked stack
template <typename T>
class LinkedStack {
    SNode<T>* topNode;
    int count;
public:
    LinkedStack() : topNode(nullptr), count(0) {}
    ~LinkedStack() { T tmp; while (pop(tmp)) {} }
    LinkedStack(const LinkedStack&) = delete;
    LinkedStack& operator=(const LinkedStack&) = delete;

    void push(const T& v) { SNode<T>* n = new SNode<T>(v); n->next = topNode; topNode = n; ++count; }   // O(1)
    bool pop(T& out) {                                                                                 // O(1)
        if (!topNode) return false;
        SNode<T>* n = topNode; out = n->data; topNode = n->next; delete n; --count; return true;
    }
    // Visits items from the top (newest) to the bottom without removing them.  O(n)
    template <typename F> void forEach(F f) const { for (SNode<T>* p = topNode; p; p = p->next) f(p->data); }
    bool empty() const { return count == 0; }
    int size() const { return count; }
};

// -------------------------------------------------------------- Circular queue
template <typename T, int CAP = 100>
class ArrayQueue {
    T data[CAP];
    int front, rear, count;
public:
    ArrayQueue() : front(0), rear(-1), count(0) {}
    bool enqueue(const T& v) {                       // O(1)
        if (count == CAP) return false;
        rear = (rear + 1) % CAP; data[rear] = v; ++count; return true;
    }
    bool dequeue(T& out) {                           // O(1)
        if (count == 0) return false;
        out = data[front]; front = (front + 1) % CAP; --count; return true;
    }
    bool empty() const { return count == 0; }
    bool full() const { return count == CAP; }
    int size() const { return count; }
};

// ---------------------------------------------------------------- Linked queue
template <typename T>
class LinkedQueue {
    SNode<T>* head;
    SNode<T>* tail;
    int count;
public:
    LinkedQueue() : head(nullptr), tail(nullptr), count(0) {}
    ~LinkedQueue() { clear(); }
    LinkedQueue(const LinkedQueue&) = delete;
    LinkedQueue& operator=(const LinkedQueue&) = delete;

    void enqueue(const T& v) {                       // O(1)
        SNode<T>* n = new SNode<T>(v);
        if (tail) tail->next = n; else head = n;
        tail = n; ++count;
    }
    bool dequeue(T& out) {                           // O(1)
        if (!head) return false;
        SNode<T>* n = head; out = n->data; head = n->next;
        if (!head) tail = nullptr;
        delete n; --count; return true;
    }
    template <typename Pred>
    int removeIf(Pred pred) {                        // O(n)
        int removed = 0; SNode<T>* prev = nullptr; SNode<T>* cur = head;
        while (cur) {
            SNode<T>* nxt = cur->next;
            if (pred(cur->data)) {
                if (prev) prev->next = nxt; else head = nxt;
                if (cur == tail) tail = prev;
                delete cur; --count; ++removed;
            } else prev = cur;
            cur = nxt;
        }
        return removed;
    }
    template <typename F> void forEach(F f) const { for (SNode<T>* p = head; p; p = p->next) f(p->data); }
    bool empty() const { return count == 0; }
    int size() const { return count; }
    void clear() { T tmp; while (dequeue(tmp)) {} }
};
