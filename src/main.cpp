#include <filesystem>
#include "ExamSystem.h"
#include "FileManager.h"
#include "Menus.h"

int main()
{
    std::filesystem::create_directories("data");
    std::filesystem::create_directories("output");
    std::filesystem::create_directories("logs");
    ExamSystem sys;
    FileManager::loadAll(sys);
    runApp(sys);
    FileManager::saveAll(sys);
    return 0;
}
