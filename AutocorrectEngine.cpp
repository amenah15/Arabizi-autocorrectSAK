#include "AutocorrectEngine.h"
#include <fstream>
#include <sstream>
#include <cctype>
#include <algorithm>

AutocorrectEngine::AutocorrectEngine() : dictTable(1031) {}

std::string AutocorrectEngine::cleanToken(const std::string& rawToken) {
    if (rawToken.empty()) return "";

    size_t start = 0;
    while (start < rawToken.size() && std::ispunct(static_cast<unsigned char>(rawToken[start]))) {
        ++start;
    }

    size_t end = rawToken.size();
    while (end > start && std::ispunct(static_cast<unsigned char>(rawToken[end - 1]))) {
        --end;
    }

    std::string cleaned;
    cleaned.reserve(end - start);
    for (size_t i = start; i < end; ++i) {
        char c = static_cast<char>(std::tolower(static_cast<unsigned char>(rawToken[i])));
        // Keep internal hyphens for Arabizi definite articles (e.g., "el-meeting")
        if (std::isalnum(static_cast<unsigned char>(c)) || c == '-') {
            cleaned.push_back(c);
        }
    }
    return cleaned;
}

int AutocorrectEngine::loadDictionary(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        return -1;
    }

    int count = 0;
    std::string line;
    while (std::getline(file, line)) {
        if (line.empty()) continue;

        std::istringstream iss(line);
        std::string word;
        int freq = 1;
        if (iss >> word) {
            if (!(iss >> freq)) {
                freq = 1;
            }
            std::string cleaned = cleanToken(word);
            if (!cleaned.empty()) {
                if (!dictTable.insert(cleaned, freq)) {
                    dictTable.incrementFrequency(cleaned, freq);
                }
                ++count;
            }
        }
    }
    return count;
}

int AutocorrectEngine::computeEditDistance(const std::string& a, const std::string& b) {
    const size_t n = a.size();
    const size_t m = b.size();

    if (n == 0) return static_cast<int>(m);
    if (m == 0) return static_cast<int>(n);

    std::vector<int> prev(m + 1);
    std::vector<int> curr(m + 1);

    for (size_t j = 0; j <= m; ++j) {
        prev[j] = static_cast<int>(j);
    }

    for (size_t i = 1; i <= n; ++i) {
        curr[0] = static_cast<int>(i);
        for (size_t j = 1; j <= m; ++j) {
            int cost = (a[i - 1] == b[j - 1]) ? 0 : 1;
            int delCost = prev[j] + 1;
            int insCost = curr[j - 1] + 1;
            int subCost = prev[j - 1] + cost;

            int minVal = delCost < insCost ? delCost : insCost;
            if (subCost < minVal) minVal = subCost;
            curr[j] = minVal;
        }
        prev = curr;
    }
    return prev[m];
}

bool AutocorrectEngine::compareSuggestions(const Suggestion& a, const Suggestion& b) {
    // 1. Recognized Arabizi spelling variants take priority over arbitrary typos
    if (a.isVariant != b.isVariant) {
        return a.isVariant > b.isVariant;
    }
    // 2. Smaller edit distance ranks higher
    if (a.editDistance != b.editDistance) {
        return a.editDistance < b.editDistance;
    }
    // 3. Higher corpus frequency ranks higher
    if (a.frequency != b.frequency) {
        return a.frequency > b.frequency;
    }
    // 4. Alphabetical tie-breaker
    return a.word < b.word;
}

TokenReport AutocorrectEngine::checkWord(const std::string& rawWord, int topK) const {
    TokenReport report;
    report.originalToken = rawWord;
    report.cleanedToken = cleanToken(rawWord);
    report.status = WordStatus::MISSPELLED;

    if (report.cleanedToken.empty()) {
        report.status = WordStatus::EXACT_MATCH;
        return report;
    }

    // Feature F1: Exact O(1) average-time lookup in the custom open-addressing hash table
    HashTable::WordEntry* found = const_cast<HashTable&>(dictTable).search(report.cleanedToken);
    if (found != nullptr) {
        report.status = WordStatus::EXACT_MATCH;
        report.matchedDictWord = report.cleanedToken;
        return report;
    }

    // Collect all dictionary entries to evaluate variants (F3) and edit distance (F2)
    std::vector<HashTable::WordEntry> allEntries = dictTable.getAllEntries();
    std::vector<Suggestion> candidates;

    // Max edit distance threshold scales with word length so nonsensical words don't return junk
    int maxAllowedDist = (report.cleanedToken.size() <= 4) ? 2 : 3;

    std::string bestVariantWord;
    std::string bestVariantRule;
    int bestVariantFreq = -1;

    for (size_t i = 0; i < allEntries.size(); ++i) {
        const std::string& dictWord = allEntries[i].word;
        int dictFreq = allEntries[i].frequency;

        std::string matchedRule;
        bool isVar = VariantEngine::areVariants(report.cleanedToken, dictWord, matchedRule);
        int dist = computeEditDistance(report.cleanedToken, dictWord);

        if (isVar) {
            if (dictFreq > bestVariantFreq) {
                bestVariantFreq = dictFreq;
                bestVariantWord = dictWord;
                bestVariantRule = matchedRule;
            }
            Suggestion s;
            s.word = dictWord;
            s.editDistance = dist;
            s.frequency = dictFreq;
            s.isVariant = true;
            s.note = matchedRule;
            candidates.push_back(s);
        } else if (dist <= maxAllowedDist) {
            Suggestion s;
            s.word = dictWord;
            s.editDistance = dist;
            s.frequency = dictFreq;
            s.isVariant = false;
            s.note = "Edit distance " + std::to_string(dist);
            candidates.push_back(s);
        }
    }

    std::sort(candidates.begin(), candidates.end(), compareSuggestions);

    if (static_cast<int>(candidates.size()) > topK) {
        candidates.resize(static_cast<size_t>(topK));
    }
    report.suggestions = candidates;

    if (!bestVariantWord.empty()) {
        report.status = WordStatus::VARIANT_MATCH;
        report.matchedDictWord = bestVariantWord;
        report.variantRule = bestVariantRule;
    } else {
        report.status = WordStatus::MISSPELLED;
    }

    return report;
}

std::vector<TokenReport> AutocorrectEngine::checkSentence(const std::string& text, int topK) const {
    std::vector<TokenReport> reports;
    std::istringstream iss(text);
    std::string rawToken;

    while (iss >> rawToken) {
        std::string cleaned = cleanToken(rawToken);
        if (!cleaned.empty()) {
            reports.push_back(checkWord(rawToken, topK));
        }
    }
    return reports;
}

std::vector<Suggestion> AutocorrectEngine::autocomplete(const std::string& prefix, int topK) const {
    std::string cleanedPrefix = cleanToken(prefix);
    std::vector<Suggestion> matches;
    if (cleanedPrefix.empty()) return matches;

    std::vector<HashTable::WordEntry> allEntries = dictTable.getAllEntries();
    for (size_t i = 0; i < allEntries.size(); ++i) {
        const std::string& dictWord = allEntries[i].word;
        if (dictWord.size() >= cleanedPrefix.size() &&
            dictWord.compare(0, cleanedPrefix.size(), cleanedPrefix) == 0) {
            Suggestion s;
            s.word = dictWord;
            s.editDistance = static_cast<int>(dictWord.size() - cleanedPrefix.size());
            s.frequency = allEntries[i].frequency;
            s.isVariant = false;
            s.note = "Prefix match";
            matches.push_back(s);
        }
    }

    // Rank autocomplete matches purely by frequency descending, then alphabetically
    std::sort(matches.begin(), matches.end(), [](const Suggestion& a, const Suggestion& b) {
        if (a.frequency != b.frequency) return a.frequency > b.frequency;
        return a.word < b.word;
    });

    if (static_cast<int>(matches.size()) > topK) {
        matches.resize(static_cast<size_t>(topK));
    }
    return matches;
}

bool AutocorrectEngine::learnWord(const std::string& rawWord, int frequencyDelta) {
    std::string cleaned = cleanToken(rawWord);
    if (cleaned.empty()) return false;

    if (dictTable.insert(cleaned, frequencyDelta)) {
        return true; // Newly inserted
    }
    dictTable.incrementFrequency(cleaned, frequencyDelta);
    return false; // Already existed, boosted frequency
}

int AutocorrectEngine::getDictionarySize() const {
    return dictTable.getStats().wordCount;
}

int AutocorrectEngine::getTableCapacity() const {
    return dictTable.getStats().tableSize;
}

double AutocorrectEngine::getLoadFactor() const {
    return dictTable.getStats().loadFactor;
}

long long AutocorrectEngine::getCollisionCount() const {
    return dictTable.getStats().totalCollisions;
}