#include "InvertedIndex.h"

#include <algorithm>
#include <cctype>
#include <functional>
#include <mutex>
#include <set>
#include <unordered_map>


void IndexShard::AddTerm(const std::string& term, int docId, int count) {
    std::unique_lock<std::shared_mutex> lock(mutex);
    terms.Add(term, docId, count);
}

std::vector<Posting> IndexShard::GetPostings(const std::string& term) const {
    std::shared_lock<std::shared_mutex> lock(mutex);
    return terms.Get(term);
}

void IndexShard::Clear() {
    std::unique_lock<std::shared_mutex> lock(mutex);
    terms.Clear();
}


std::vector<std::string> InvertedIndex::Tokenize(const std::string& text) {
    std::vector<std::string> words;
    std::string word;

    for (unsigned char c : text) {
        if (std::isalnum(c)) {
            word += static_cast<char>(std::tolower(c));
        } else {
            if (word.size() > 2) {
                words.push_back(word);
            }
            word.clear();
        }
    }

    if (word.size() > 2) {
        words.push_back(word);
    }

    return words;
}


static std::string MakePreview(const std::string& text) {
    if (text.size() <= 200) {
        return text;
    }

    std::size_t length = 200;

    while (length > 0 &&
           (static_cast<unsigned char>(text[length]) & 0xC0) == 0x80) {
        --length;
    }

    return text.substr(0, length);
}


std::size_t InvertedIndex::ShardIndex(const std::string& term) {
    std::size_t hash = std::hash<std::string>{}(term);
    std::size_t index = hash % kShardCount;

    return index;
}


void InvertedIndex::AddDocument(const Document& doc) {
    if (doc.id < 0) {
        return;
    }

    std::shared_lock<std::shared_mutex> indexLock(indexMutex);

    // Підраховуємо кількість входжень кожного слова
    std::unordered_map<std::string, int> counts;

    std::vector<std::string> words = Tokenize(doc.text);

    for (const std::string& word : words) {
        counts[word]++;
    }

    // Додаємо слова до відповідних частин індексу
    for (const auto& entry : counts) {
        const std::string& word = entry.first;
        int count = entry.second;

        std::size_t index = ShardIndex(word);

        shards[index].AddTerm(word, doc.id, count);
    }

    std::unique_lock<std::shared_mutex> docsLock(docsMutex);

    std::size_t docId = static_cast<std::size_t>(doc.id);

    if (docId >= docs.size()) {
        docs.resize(docId + 1);
    }

    DocInfo& info = docs[docId];

    if (!info.exists) {
        docsCount++;
    }

    info.filename = doc.filename;
    info.snippet = MakePreview(doc.text);
    info.exists = true;
}


struct Match {
    int docId = 0;
    int matchedWords = 0;
    int totalCount = 0;
};


static bool IsBetter(const Match& a, const Match& b) {
    if (a.matchedWords != b.matchedWords) {
        return a.matchedWords > b.matchedWords;
    }

    if (a.totalCount != b.totalCount) {
        return a.totalCount > b.totalCount;
    }

    return a.docId < b.docId;
}


std::vector<SearchResult> InvertedIndex::Search(
    const std::vector<std::string>& words) const {

    std::shared_lock<std::shared_mutex> indexLock(indexMutex);
    std::shared_lock<std::shared_mutex> docsLock(docsMutex);

    // Прибираємо повторення слів у запиті
    std::set<std::string> uniqueWords;

    for (const std::string& word : words) {
        uniqueWords.insert(word);
    }

    std::unordered_map<int, Match> matches;

    for (const std::string& word : uniqueWords) {
        std::size_t index = ShardIndex(word);

        std::vector<Posting> postings = shards[index].GetPostings(word);

        for (const Posting& posting : postings) {
            int docId = posting.docId;

            if (docId < 0) {
                continue;
            }

            std::size_t position = static_cast<std::size_t>(docId);

            if (position >= docs.size()) {
                continue;
            }

            if (!docs[position].exists) {
                continue;
            }

            Match& match = matches[docId];

            match.docId = docId;
            match.matchedWords++;
            match.totalCount += posting.count;
        }
    }

    std::vector<Match> sorted;

    for (const auto& entry : matches) {
        sorted.push_back(entry.second);
    }

    std::sort(sorted.begin(), sorted.end(), IsBetter);

    std::vector<SearchResult> results;
    results.reserve(sorted.size());

    for (const Match& match : sorted) {
        const DocInfo& info = docs[match.docId];

        SearchResult result;

        result.docId = info.filename;
        result.score = match.matchedWords;
        result.snippet = info.snippet;

        results.push_back(result);
    }

    return results;
}


void InvertedIndex::Clear() {
    std::unique_lock<std::shared_mutex> indexLock(indexMutex);

    for (IndexShard& shard : shards) {
        shard.Clear();
    }

    std::unique_lock<std::shared_mutex> docsLock(docsMutex);

    docs.clear();
    docsCount = 0;
}


int InvertedIndex::DocumentCount() const {
    std::shared_lock<std::shared_mutex> lock(docsMutex);

    return docsCount;
}