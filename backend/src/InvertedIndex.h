#pragma once

#include <array>
#include <shared_mutex>
#include <string>
#include <vector>

#include "HashTable.h"
#include "DataLoader.h"

struct SearchResult {
  std::string docId;
  double score = 0;
  std::string snippet;
};

class IndexShard {
 public:
  void AddTerm(const std::string& term, int docId, int count);
  std::vector<Posting> GetPostings(const std::string& term) const;
  void Clear();

 private:
  HashTable terms;
  mutable std::shared_mutex mutex;
};

class InvertedIndex {
 public:
  static std::vector<std::string> Tokenize(const std::string& text);

  void AddDocument(const Document& doc);
  std::vector<SearchResult> Search(const std::vector<std::string>& words) const;
  void Clear();
  int DocumentCount() const;

 private:
  static constexpr std::size_t kShardCount = 64;
  static std::size_t ShardIndex(const std::string& term);

  struct DocInfo {
    std::string filename;
    std::string snippet;
    bool exists = false;
  };

  std::array<IndexShard, kShardCount> shards;
  std::vector<DocInfo> docs;
  int docsCount = 0;

  mutable std::shared_mutex docsMutex;
  mutable std::shared_mutex indexMutex;
};