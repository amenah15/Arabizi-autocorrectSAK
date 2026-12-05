#ifndef AUTOCORRECTENGINE_H
#define AUTOCORRECTENGINE_H

#include <string>
#include <vector>
#include "HashTable.h"
#include "VariantEngine.h"

// Stores a suggested word and information about why it was suggested, ranking
struct Suggestion {
    std::string word;
    int editDistance;
    int frequency;
    bool isVariant;
    std::string note; // e.g., matched variant rule or "Prefix match"
};

// Shows whether a word is correct, a spelling variant, or misspelled
enum class WordStatus {
    EXACT_MATCH,
    VARIANT_MATCH,
    MISSPELLED
};

// Stores the results of checking one word, including its suggestions
struct TokenReport {
    std::string originalToken;
    std::string cleanedToken;
    WordStatus status;
    std::string matchedDictWord;
    std::string variantRule;
    std::vector<Suggestion> suggestions;
};

/**
 * class AutocorrectEngine: Manages the dictionary and handles spelling checks, corrections, spelling variants, and autocomplete.
 *
 * Features:
 * - Feature F1: Checking words and detecting unknown words
 * - Feature F2: Finding and ranking the best spelling suggestions
 * - Feature F3: Handling spelling variants using VariantEngine
 * - Feature F4: Checking full sentences and paragraphs
 * - Feature F5: Suggesting words that match a typed prefix
 * - Feature F6: Adding new words and updating their frequencies
 */
class AutocorrectEngine {
public:
    AutocorrectEngine();

    // Loads words and frequencies from dictionary.txt into the hash table
    // Returns the number of entries successfully loaded
    int loadDictionary(const std::string& filename);

    // Checks a single word and returns its status, matched form, and top-K suggestions.
    TokenReport checkWord(const std::string& rawWord, int topK = 5) const;

    // Tokenizes an entire sentence or paragraph and checks every word in order
    std::vector<TokenReport> checkSentence(const std::string& text, int topK = 5) const;

    // Returns up to topK dictionary words starting with the given prefix,
    // ranked by frequency descending, then alphabetically
    std::vector<Suggestion> autocomplete(const std::string& prefix, int topK = 5) const;

    // Feature F6: Adds a new word or updates an existing word's frequency at runtime
    // Returns true if a brand-new word was inserted, false if an existing word was updated.
    bool learnWord(const std::string& rawWord, int frequencyDelta = 1);

    // Normalizes a token by converting to lowercase and stripping leading punctuation
    static std::string cleanToken(const std::string& rawToken);

    // Provides information about the dictionary and hash table
    int getDictionarySize() const;
    int getTableCapacity() const;
    double getLoadFactor() const;
    long long getCollisionCount() const;

private:
    HashTable dictTable;

    // Calculates how many edits are needed to change one word into another
    static int computeEditDistance(const std::string& a, const std::string& b);

     // Decides which suggested word should come before another in the ranking
    static bool compareSuggestions(const Suggestion& a, const Suggestion& b);
};

#endif // AUTOCORRECTENGINE_H