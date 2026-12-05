#include "HashTable.h"

HashTable::HashTable(int initialCapacity)
    : capacity_(nextPrime(initialCapacity < 11 ? 11 : initialCapacity)),
      wordCount_(0),
      deletedCount_(0),
      totalCollisions_(0) {
    table_.resize(capacity_);
}

/**
 * Custom hash function for Arabizi words (letters + digits):
 * Uses a polynomial rolling hash with prime base 41 (larger than the ~37
 * Arabizi characters: 26 letters + 10 digits + apostrophe) modded by a prime
 * table capacity to minimize clustering on short mixed strings like "3ayez".
 */
int HashTable::hashFunction(const std::string& key) const {
    unsigned long hash = 0;
    for (char c : key) {
        hash = (hash * 41 + static_cast<unsigned char>(c)) % capacity_;
    }
    return static_cast<int>(hash);
}

bool HashTable::insert(const std::string& word, int frequency) {
    if (word.empty()) return false;

    // Grow automatically when occupied + deleted slots exceed 65% of capacity
    if (static_cast<double>(wordCount_ + deletedCount_ + 1) / capacity_ > MAX_LOAD_FACTOR) {
        rehash();
    }

    int start = hashFunction(word);
    int firstTombstone = -1;

    for (int step = 0; step < capacity_; ++step) {
        int idx = (start + step) % capacity_;

        if (table_[idx].state == State::OCCUPIED) {
            if (table_[idx].entry.word == word) {
                table_[idx].entry.frequency += frequency;
                return true;
            }
            totalCollisions_++;
        } else if (table_[idx].state == State::DELETED) {
            if (firstTombstone == -1) firstTombstone = idx;
            totalCollisions_++;
        } else { // State::EMPTY
            int target = (firstTombstone != -1) ? firstTombstone : idx;
            if (firstTombstone != -1) deletedCount_--;

            table_[target].entry = {word, frequency};
            table_[target].state = State::OCCUPIED;
            wordCount_++;
            return true;
        }
    }
    return false;
}

HashTable::WordEntry* HashTable::search(const std::string& word) {
    if (word.empty()) return nullptr;

    int start = hashFunction(word);
    for (int step = 0; step < capacity_; ++step) {
        int idx = (start + step) % capacity_;

        if (table_[idx].state == State::EMPTY) return nullptr;
        if (table_[idx].state == State::OCCUPIED && table_[idx].entry.word == word) {
            return &table_[idx].entry;
        }
        // Keep probing after DELETED tombstones
    }
    return nullptr;
}

bool HashTable::remove(const std::string& word) {
    if (word.empty()) return false;

    int start = hashFunction(word);
    for (int step = 0; step < capacity_; ++step) {
        int idx = (start + step) % capacity_;

        if (table_[idx].state == State::EMPTY) return false;
        if (table_[idx].state == State::OCCUPIED && table_[idx].entry.word == word) {
            // Mark DELETED instead of EMPTY so later linear probes still succeed
            table_[idx].state = State::DELETED;
            table_[idx].entry = {"", 0};
            wordCount_--;
            deletedCount_++;
            return true;
        }
    }
    return false;
}

bool HashTable::incrementFrequency(const std::string& word, int delta) {
    WordEntry* entry = search(word);
    if (!entry) return false;
    entry->frequency += delta;
    return true;
}

bool HashTable::updateWordSpelling(const std::string& oldWord, const std::string& newWord) {
    WordEntry* oldEntry = search(oldWord);
    if (!oldEntry || oldWord == newWord || newWord.empty()) return false;

    int freq = oldEntry->frequency;
    remove(oldWord);
    return insert(newWord, freq);
}

std::vector<HashTable::WordEntry> HashTable::getAllEntries() const {
    std::vector<WordEntry> entries;
    for (const auto& slot : table_) {
        if (slot.state == State::OCCUPIED) {
            entries.push_back(slot.entry);
        }
    }
    return entries;
}

HashTable::TableStats HashTable::getStats() const {
    TableStats stats{wordCount_, capacity_, 0.0, totalCollisions_, 0.0, 0};
    if (wordCount_ == 0) return stats;

    stats.loadFactor = static_cast<double>(wordCount_) / capacity_;
    int totalProbes = 0;

    for (const auto& slot : table_) {
        if (slot.state != State::OCCUPIED) continue;

        int start = hashFunction(slot.entry.word);
        int probes = 0;
        for (int step = 0; step < capacity_; ++step) {
            probes++;
            int idx = (start + step) % capacity_;
            if (table_[idx].state == State::OCCUPIED &&
                table_[idx].entry.word == slot.entry.word) {
                break;
            }
        }
        totalProbes += probes;
        if (probes > stats.maxProbes) stats.maxProbes = probes;
    }

    stats.averageProbes = static_cast<double>(totalProbes) / wordCount_;
    return stats;
}

void HashTable::rehash() {
    std::vector<Slot> oldTable = table_;
    capacity_ = nextPrime(capacity_ * 2);
    table_.assign(capacity_, Slot{});
    wordCount_ = 0;
    deletedCount_ = 0;

    for (const auto& slot : oldTable) {
        if (slot.state == State::OCCUPIED) {
            insert(slot.entry.word, slot.entry.frequency);
        }
    }
}

bool HashTable::isPrime(int n) {
    if (n <= 1) return false;
    for (int i = 2; i * i <= n; ++i) {
        if (n % i == 0) return false;
    }
    return true;
}

int HashTable::nextPrime(int n) {
    while (!isPrime(n)) n++;
    return n;
}