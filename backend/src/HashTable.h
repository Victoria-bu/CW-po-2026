#pragma once

#include <cstddef>
#include <string>
#include <vector>

struct Posting {
  int docId = 0;
  int count = 0;
};

class HashTable {
 public:
  HashTable();
  ~HashTable();

  HashTable(const HashTable&) = delete;
  HashTable& operator=(const HashTable&) = delete;

  void Add(const std::string& word, int docId, int count);
  std::vector<Posting> Get(const std::string& word) const;
  void Clear();

 private:
  struct Slot {
    std::string word;
    std::vector<Posting> postings;
    bool used = false;
  };

  static const std::size_t START_SIZE = 16;
  Slot* slots;
  std::size_t size;
  std::size_t usedCount;

  std::size_t Hash(const std::string& word) const;
  void Resize();
};
