#include "test_util.h"
#include "ApiJson.h"
#include <vector>

void ConvertsResults() {
    std::vector<SearchResult> results{{"a.txt", 2, "cat dog"}, {"b.txt", 1, "dog"}};
    auto json = apijson::Results(results);
    CHECK(json.is_array());
    CHECK(json.size() == 2);
    CHECK(json[0]["doc_id"] == "a.txt");
    CHECK(json[0]["score"] == 2);
    CHECK(json[0]["snippet"] == "cat dog");
    CHECK(json[1]["doc_id"] == "b.txt");
}
void ConvertsEmpty() {
    auto json = apijson::Results({});
    CHECK(json.is_array());
    CHECK(json.empty());
}
void DumpsJson() {
    nlohmann::json value = {{"stage", "done"}};
    auto text = apijson::Dump(value);
    CHECK(nlohmann::json::parse(text)["stage"] == "done");
}
int main() {
    try { RUN(ConvertsResults); RUN(ConvertsEmpty); RUN(DumpsJson); return 0; }
    catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
