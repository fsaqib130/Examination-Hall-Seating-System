#pragma once
// Small helper functions shared by every module (string handling, input, hashing).
#include <string>
#include <iostream>
#include <cstdlib>
#include <cctype>

namespace Utils {

inline std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

inline std::string upper(std::string s) {
    for (size_t i = 0; i < s.size(); ++i) s[i] = (char)std::toupper((unsigned char)s[i]);
    return s;
}

// Splits s on delim into out[] (at most maxParts parts, the last part keeps the rest).
// Returns the number of parts produced.                                   Time: O(n)
inline int split(const std::string& s, char delim, std::string out[], int maxParts) {
    int n = 0;
    std::string cur;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == delim && n < maxParts - 1) { out[n++] = trim(cur); cur.clear(); }
        else cur += s[i];
    }
    out[n++] = trim(cur);
    return n;
}

// Educational salted djb2 hash (NOT secure enough for production use).
inline unsigned int hashPassword(const std::string& pw) {
    unsigned int h = 5381;
    std::string salted = "giki$" + pw;
    for (size_t i = 0; i < salted.size(); ++i) h = h * 33u + (unsigned char)salted[i];
    return h;
}

// Slot 0 = Day 1 Morning, slot 1 = Day 1 Afternoon, slot 2 = Day 2 Morning ...
inline std::string slotLabel(int s) {
    return "Day " + std::to_string(s / 2 + 1) + (s % 2 == 0 ? " Morning (09:00-12:00)" : " Afternoon (14:00-17:00)");
}

inline std::string padRight(const std::string& s, int w) {
    if ((int)s.size() >= w) return s.substr(0, w);
    return s + std::string(w - (int)s.size(), ' ');
}

// Prompts and reads one line. Exits cleanly if the input stream is closed.
inline std::string ask(const std::string& prompt) {
    std::string s;
    std::cout << prompt;
    if (!std::getline(std::cin, s)) { std::cout << "\n[Input closed - exiting]\n"; std::exit(0); }
    return trim(s);
}

inline int askInt(const std::string& prompt, int lo, int hi) {
    while (true) {
        std::string s = ask(prompt);
        char* end = nullptr;
        long v = std::strtol(s.c_str(), &end, 10);
        if (!s.empty() && *end == '\0' && v >= lo && v <= hi) return (int)v;
        std::cout << "  Please enter a number between " << lo << " and " << hi << ".\n";
    }
}

} // namespace Utils
