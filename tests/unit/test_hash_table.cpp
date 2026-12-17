#include "test_util.h"
#include "HashTable.h"
#include <string>

void EmptyTable() {
    HashTable table;
    CHECK(table.Get("missing").empty());
}
void InsertAndGet() {
    HashTable table;
    table.Add("cat", 4, 3);
    auto items = table.Get("cat");
    CHECK(items.size() == 1);
    CHECK(items[0].docId == 4);
    CHECK(items[0].count == 3);
}
void SameWordDifferentDocuments() {
    HashTable table;
    table.Add("cat", 1, 2);
    table.Add("cat", 7, 5);
    auto items = table.Get("cat");
    CHECK(items.size() == 2);
    CHECK(items[0].docId == 1 && items[0].count == 2);
    CHECK(items[1].docId == 7 && items[1].count == 5);
}
void Collision() {
    // "a" та "q" мають однакову остачу за модулем 16.
    HashTable table;
    table.Add("a", 1, 1);
    table.Add("q", 2, 2);
    CHECK(table.Get("a").size() == 1);
    CHECK(table.Get("q").size() == 1);
    CHECK(table.Get("q")[0].docId == 2);
}
void ResizeKeepsData() {
    HashTable table;
    for (int i = 0; i < 150; ++i)
        table.Add("word" + std::to_string(i), i, i + 1);
    for (int i = 0; i < 150; ++i) {
        auto items = table.Get("word" + std::to_string(i));
        CHECK(items.size() == 1);
        CHECK(items[0].docId == i);
        CHECK(items[0].count == i + 1);
    }
}
void ClearAndReuse() {
    HashTable table;
    table.Add("old", 1, 1);
    table.Clear();
    CHECK(table.Get("old").empty());
    table.Add("new", 2, 3);
    CHECK(table.Get("new").size() == 1);
}
int main() {
    try {
        RUN(EmptyTable); RUN(InsertAndGet); RUN(SameWordDifferentDocuments);
        RUN(Collision); RUN(ResizeKeepsData); RUN(ClearAndReuse);
        std::cout << "All HashTable tests passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n'; return 1;
    }
}
