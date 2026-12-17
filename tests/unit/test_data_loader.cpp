#include "test_util.h"
#include "DataLoader.h"
#include <filesystem>
#include <fstream>
#include <algorithm>
#include <chrono>

namespace fs = std::filesystem;
void ListsAndReadsFiles() {
    auto dir = fs::temp_directory_path() /
        ("threadline_loader_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir);
    try {
        { std::ofstream f(dir / "one.txt"); f << "cat dog"; }
        { std::ofstream f(dir / "other.csv"); f << "ignored"; }
        DataLoader loader(dir.string());
        auto files = loader.ListFiles();
        CHECK(files.size() == 1);
        CHECK(fs::path(files[0]).filename() == "one.txt");
        CHECK(loader.ReadFile(files[0]) == "cat dog");
    } catch (...) {
        fs::remove_all(dir); throw;
    }
    fs::remove_all(dir);
}
int main() {
    try { RUN(ListsAndReadsFiles); return 0; }
    catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
