#include "test_util.h"
#include "SearchServer.h"
#include <filesystem>
#include <fstream>
#include <chrono>

namespace fs = std::filesystem;
void BuildAndSearch() {
    auto dir = fs::temp_directory_path() /
        ("threadline_server_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir);
    try {
        { std::ofstream f(dir / "cat.txt"); f << "cat dog cat"; }
        { std::ofstream f(dir / "dog.txt"); f << "dog bird"; }
        // Ollama не потрібна для keyword-пошуку.
        SearchServer server(dir.string(), "127.0.0.1", 11434, "llama3.2:3b");
        CHECK(!server.IsBuilding());
        auto build = server.BuildIndex(2);
        CHECK(build.success);
        CHECK(build.documentsIndexed == 2);
        CHECK(server.GetStats().documents == 2);
        CHECK(server.GetStats().threadsUsed == 2);
        auto result = server.Search("cat dog");
        CHECK(result.size() == 2);
        CHECK(result[0].docId == "cat.txt");
        CHECK(result[0].score == 2);
        CHECK(server.Search("unknown").empty());
        CHECK(!server.IsBuilding());
        CHECK(!server.BuildIndex(0).success);
    } catch (...) { fs::remove_all(dir); throw; }
    fs::remove_all(dir);
}
int main() {
    try { RUN(BuildAndSearch); return 0; }
    catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
