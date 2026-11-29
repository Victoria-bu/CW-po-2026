#include "HashTable.h"

#include <utility>

HashTable::HashTable() : slots(new Slot[START_SIZE]), size(START_SIZE), usedCount(0) {}

HashTable::~HashTable() {
  delete[] slots;
}

std::size_t HashTable::Hash(const std::string& word) const {
  std::size_t hash = 0;
  for (unsigned char letter : word) {
    hash = hash * 31 + letter;
  }
  return hash;
}

void HashTable::Add(const std::string& word, int docId, int count) {
  if ((usedCount + 1) * 10 > size * 7) {
    Resize();
  }

  std::size_t index = Hash(word) % size;
  while (slots[index].used) {
    if (slots[index].word == word) {
      slots[index].postings.push_back({docId, count});
      return;
    }
    index = (index + 1) % size;
  }

  slots[index].used = true;
  slots[index].word = word;
  slots[index].postings.push_back({docId, count});
  ++usedCount;
}

std::vector<Posting> HashTable::Get(const std::string& word) const {
  std::size_t index = Hash(word) % size;
  while (slots[index].used) {
    if (slots[index].word == word) {
      return slots[index].postings;
    }
    index = (index + 1) % size;
  }
  return {};
}

void HashTable::Resize() {
  std::size_t newSize = size * 2;
  Slot* newSlots = new Slot[newSize];

  for (std::size_t i = 0; i < size; i++) {
    if (!slots[i].used) continue;

    std::size_t index = Hash(slots[i].word) % newSize;
    while (newSlots[index].used) {
      index = (index + 1) % newSize;
    }
    std::swap(newSlots[index], slots[i]);
  }

  delete[] slots;
  slots = newSlots;
  size = newSize;
}

void HashTable::Clear() {
  Slot* emptySlots = new Slot[START_SIZE];
  delete[] slots;
  slots = emptySlots;
  size = START_SIZE;
  usedCount = 0;
}
