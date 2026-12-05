#ifndef HASHTABLE_H
#define HASHTABLE_H

#include <string>
#include <vector>

/**
 * @class HashTable
 * @brief Custom open-addressing hash table using linear probing for storing
 *        Arabizi words and their usage frequencies (Feature F2).
 *
 * Responsibilities:
 * - Stores words and frequencies using only std::vector and std::string no STL.
 * - Handles deletions safely with tombstones (DELETED state) so probe chains never break.
 * - Automatically doubles to the next prime size when load factor exceeds 0.65.
 * - Tracks word count, capacity, load factor, total collisions, and average/max probes.
 */
class HashTable {
public:
    struct WordEntry {
        std::string word;
        int frequency;
    };

    struct TableStats {
        int wordCount;
        int tableSize;
        double loadFactor;
        int totalCollisions;
        double averageProbes;
        int maxProbes;
    };

    explicit HashTable(int initialCapacity = 53);

    bool insert(const std::string& word, int frequency = 1);
    WordEntry* search(const std::string& word);
    bool remove(const std::string& word);
    bool incrementFrequency(const std::string& word, int delta = 1);
    bool updateWordSpelling(const std::string& oldWord, const std::string& newWord);

    std::vector<WordEntry> getAllEntries() const;
    TableStats getStats() const;

private:
    enum class State { EMPTY, OCCUPIED, DELETED };

    struct Slot {
        WordEntry entry;
        State state = State::EMPTY;
    };

    std::vector<Slot> table_;
    int capacity_;
    int wordCount_;
    int deletedCount_;
    int totalCollisions_;

    // Rehash at 0.65 load factor to prevent primary clustering in linear probing
    static constexpr double MAX_LOAD_FACTOR = 0.65;

    int hashFunction(const std::string& key) const;
    void rehash();
    static bool isPrime(int n);
    static int nextPrime(int n);
};

#endif 