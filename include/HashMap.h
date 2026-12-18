#pragma once
// Hash table with separate chaining (each bucket is a linked list). Keys are strings.
// Average O(1) put / find / remove; the table doubles when the load factor passes 0.75.
#include <string>

template <typename V>
class HashMap {
    struct Entry {
        std::string key; V value; Entry* next;
        Entry(const std::string& k, const V& v) : key(k), value(v), next(nullptr) {}
    };
    Entry** table;
    int capacity;
    int count;

    static unsigned long hashStr(const std::string& s) {          // djb2
        unsigned long h = 5381;
        for (size_t i = 0; i < s.size(); ++i) h = ((h << 5) + h) + (unsigned char)s[i];
        return h;
    }
    int indexFor(const std::string& k, int cap) const { return (int)(hashStr(k) % (unsigned long)cap); }

    void grow() {                                                  // O(n), amortised O(1) per put
        int newCap = capacity * 2 + 1;
        Entry** nt = new Entry*[newCap]();
        for (int i = 0; i < capacity; ++i) {
            Entry* e = table[i];
            while (e) {
                Entry* nx = e->next;
                int idx = indexFor(e->key, newCap);
                e->next = nt[idx]; nt[idx] = e;
                e = nx;
            }
        }
        delete[] table; table = nt; capacity = newCap;
    }
public:
    explicit HashMap(int cap = 31) : capacity(cap), count(0) { table = new Entry*[capacity](); }
    ~HashMap() { clear(); delete[] table; }
    HashMap(const HashMap&) = delete;
    HashMap& operator=(const HashMap&) = delete;

    // Inserts or updates. Returns true when a NEW key was added.
    bool put(const std::string& k, const V& v) {
        int idx = indexFor(k, capacity);
        for (Entry* e = table[idx]; e; e = e->next)
            if (e->key == k) { e->value = v; return false; }
        Entry* n = new Entry(k, v);
        n->next = table[idx]; table[idx] = n; ++count;
        if (count * 4 > capacity * 3) grow();
        return true;
    }
    V* find(const std::string& k) const {                          // pointer to the value or nullptr
        for (Entry* e = table[indexFor(k, capacity)]; e; e = e->next)
            if (e->key == k) return &e->value;
        return nullptr;
    }
    bool remove(const std::string& k) {
        int idx = indexFor(k, capacity);
        Entry* prev = nullptr;
        for (Entry* e = table[idx]; e; prev = e, e = e->next) {
            if (e->key == k) {
                if (prev) prev->next = e->next; else table[idx] = e->next;
                delete e; --count; return true;
            }
        }
        return false;
    }
    template <typename F> void forEach(F f) const {
        for (int i = 0; i < capacity; ++i)
            for (Entry* e = table[i]; e; e = e->next) f(e->key, e->value);
    }
    int size() const { return count; }
    void clear() {
        for (int i = 0; i < capacity; ++i) {
            Entry* e = table[i];
            while (e) { Entry* nx = e->next; delete e; e = nx; }
            table[i] = nullptr;
        }
        count = 0;
    }
};
