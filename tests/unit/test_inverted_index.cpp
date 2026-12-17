#include "test_util.h"
#include "InvertedIndex.h"
#include <thread>
#include <vector>
#include <string>

void Tokenization() {
    auto words = InvertedIndex::Tokenize("Hello, WORLD! A 12 123 cat-dog");
    CHECK((words == std::vector<std::string>{"hello", "world", "123", "cat", "dog"}));
}
void EmptyIndex() {
    InvertedIndex index;
    CHECK(index.DocumentCount() == 0);
    CHECK(index.Search({"cat"}).empty());
}
void SearchAndRanking() {
    InvertedIndex index;
    index.AddDocument({0, "a.txt", "cat dog cat"});
    index.AddDocument({1, "b.txt", "dog bird"});
    index.AddDocument({2, "c.txt", "cat bird"});
    CHECK(index.DocumentCount() == 3);
    auto results = index.Search({"cat", "dog"});
    CHECK(results.size() == 3);
    CHECK(results[0].docId == "a.txt");
    CHECK(results[0].score == 2);
    CHECK(results[1].docId == "b.txt");
    CHECK(results[2].docId == "c.txt");
}
void DuplicateQueryTerms() {
    InvertedIndex index;
    index.AddDocument({0, "a.txt", "cat dog"});
    auto results = index.Search({"cat", "cat", "cat"});
    CHECK(results.size() == 1);
    CHECK(results[0].score == 1);
}
void MissingAndClear() {
    InvertedIndex index;
    index.AddDocument({0, "a.txt", "cat"});
    CHECK(index.Search({"unseen"}).empty());
    index.Clear();
    CHECK(index.DocumentCount() == 0);
    CHECK(index.Search({"cat"}).empty());
}
void ParallelInsert() {
    InvertedIndex index;
    std::vector<std::thread> threads;
    for (int t = 0; t < 8; ++t) {
        threads.emplace_back([&, t] {
            for (int i = 0; i < 40; ++i) {
                int id = t * 40 + i;
                index.AddDocument({id, "file" + std::to_string(id) + ".txt", "common unique"});
            }
        });
    }
    for (auto& t : threads) t.join();
    CHECK(index.DocumentCount() == 320);
    CHECK(index.Search({"common"}).size() == 320);
}
void PreviewLength() {
    InvertedIndex index;
    index.AddDocument({0, "large.txt", std::string(300, 'a')});
    auto results = index.Search({std::string(300, 'a')});
    CHECK(results.size() == 1);
    CHECK(results[0].snippet.size() <= 200);
}
int main() {
    try {
        RUN(Tokenization); RUN(EmptyIndex); RUN(SearchAndRanking);
        RUN(DuplicateQueryTerms); RUN(MissingAndClear);
        RUN(ParallelInsert); RUN(PreviewLength);
        std::cout << "All InvertedIndex tests passed\n"; return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n'; return 1;
    }
}
