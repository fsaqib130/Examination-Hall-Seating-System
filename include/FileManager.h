#pragma once
// File handling: everything is stored in plain CSV-like text files inside data/.
#include <string>
#include "ExamSystem.h"

struct FileManager {
    static void loadAll(ExamSystem& sys);
    static void saveAll(ExamSystem& sys);
    static std::string exportRoomChart(const ExamSystem& sys, int slot, int roomIdx);   // returns file path
};
