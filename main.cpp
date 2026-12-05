/*
 * ============================================================================
 * CSCE 2211 - Applied Data Structures (Fall 2026)
 * Assignment 2: Arabizi Autocorrect & Spell Checker
 *
 * Team Members:
 *   1. [Person 1 Amenah Ahmed] - ID: [900252442] (Core Hash Table & Probing)
 *   2. [Person 2 Kenzy Louay] - ID: [900252314] (Variant Engine, Dictionary & Tests)
 *   3. [Person 3 Salma Mohamed Amin] - ID: [900253077] (Autocorrect Engine, Ranking & CLI)
 *
 * Compilation:
 *    g++ -std=c++17 -Wall -Wextra -O2 main.cpp HashTable.cpp VariantEngine.cpp AutocorrectEngine.cpp -o arabizi_autocorrect
 * ============================================================================
 */

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <iomanip>
#include "AutocorrectEngine.h"

static void printBanner() {
    std::cout << "====================================================================\n";
    std::cout << "          EGYPTIAN ARABIZI AUTOCORRECT & SPELL CHECKER\n";
    std::cout << "====================================================================\n";
}

static void printMenu() {
    std::cout << "\n---------------------------- MAIN MENU -----------------------------\n";
    std::cout << "  [1] Check a single word (Exact lookup, Variants & Top-K suggestions)\n";
    std::cout << "  [2] Check a full sentence or paragraph\n";
    std::cout << "  [3] Autocomplete by prefix\n";
    std::cout << "  [4] Add / Learn a new word or boost word frequency\n";
    std::cout << "  [5] Run automated test suite (test_sentences.txt)\n";
    std::cout << "  [6] View Hash Table & Dictionary statistics\n";
    std::cout << "  [0] Exit\n";
    std::cout << "--------------------------------------------------------------------\n";
    std::cout << "Select an option: ";
}

static void displayTokenReport(const TokenReport& rep) {
    std::cout << "  Token: \"" << rep.originalToken << "\" (normalized: \"" << rep.cleanedToken << "\")\n";

    if (rep.status == WordStatus::EXACT_MATCH) {
        std::cout << "    -> Status: [OK] Exact dictionary match.\n";
    } else if (rep.status == WordStatus::VARIANT_MATCH) {
        std::cout << "    -> Status: [VARIANT] Recognized Arabizi variant of \""
                  << rep.matchedDictWord << "\"\n";
        std::cout << "       Rule:   " << rep.variantRule << "\n";
        if (!rep.suggestions.empty()) {
            std::cout << "       Ranked alternatives:\n";
            for (size_t i = 0; i < rep.suggestions.size(); ++i) {
                std::cout << "         " << (i + 1) << ". " << rep.suggestions[i].word
                          << " (dist=" << rep.suggestions[i].editDistance
                          << ", freq=" << rep.suggestions[i].frequency
                          << ", " << rep.suggestions[i].note << ")\n";
            }
        }
    } else {
        std::cout << "    -> Status: [UNKNOWN / MISSPELLED]\n";
        if (rep.suggestions.empty()) {
            std::cout << "       No close dictionary suggestions found.\n";
        } else {
            std::cout << "       Top suggestions:\n";
            for (size_t i = 0; i < rep.suggestions.size(); ++i) {
                std::cout << "         " << (i + 1) << ". " << rep.suggestions[i].word
                          << " (dist=" << rep.suggestions[i].editDistance
                          << ", freq=" << rep.suggestions[i].frequency
                          << ", " << rep.suggestions[i].note << ")\n";
            }
        }
    }
}

static void handleSingleWordCheck(const AutocorrectEngine& engine) {
    std::cout << "\nEnter an Arabizi word: ";
    std::string word;
    if (!std::getline(std::cin, word) || word.empty()) return;

    TokenReport rep = engine.checkWord(word, 5);
    std::cout << "\nResult:\n";
    displayTokenReport(rep);
}

static void handleSentenceCheck(AutocorrectEngine& engine) {
    std::cout << "\nEnter a sentence or paragraph:\n> ";
    std::string line;
    if (!std::getline(std::cin, line) || line.empty()) return;

    std::vector<TokenReport> reports = engine.checkSentence(line, 5);
    if (reports.empty()) {
        std::cout << "No valid word tokens found.\n";
        return;
    }

    int exactCount = 0;
    int variantCount = 0;
    int misspelledCount = 0;
    std::string autoCorrectedSentence;

    std::cout << "\n--- Detailed Word-by-Word Report ---\n";
    for (size_t i = 0; i < reports.size(); ++i) {
        displayTokenReport(reports[i]);

        if (reports[i].status == WordStatus::EXACT_MATCH) {
            ++exactCount;
            autoCorrectedSentence += reports[i].cleanedToken;
        } else if (reports[i].status == WordStatus::VARIANT_MATCH) {
            ++variantCount;
            autoCorrectedSentence += reports[i].matchedDictWord;
        } else {
            ++misspelledCount;
            if (!reports[i].suggestions.empty()) {
                autoCorrectedSentence += reports[i].suggestions[0].word;
            } else {
                autoCorrectedSentence += "[" + reports[i].cleanedToken + "?]";
            }
        }
        if (i + 1 < reports.size()) autoCorrectedSentence += " ";
    }

    std::cout << "\nSummary: " << exactCount << " exact, "
              << variantCount << " variant(s), "
              << misspelledCount << " misspelled.\n";
    std::cout << "Suggested canonical sentence:\n  \"" << autoCorrectedSentence << "\"\n";

    // Optional interactive learning for unknown words
    for (size_t i = 0; i < reports.size(); ++i) {
        if (reports[i].status == WordStatus::MISSPELLED && !reports[i].cleanedToken.empty()) {
            std::cout << "Add \"" << reports[i].cleanedToken << "\" to dictionary? (y/n): ";
            std::string ans;
            if (std::getline(std::cin, ans) && (ans == "y" || ans == "Y")) {
                engine.learnWord(reports[i].cleanedToken, 10);
                std::cout << "  -> Added \"" << reports[i].cleanedToken << "\" to dictionary.\n";
            }
        }
    }
}

static void handleAutocomplete(const AutocorrectEngine& engine) {
    std::cout << "\nEnter a prefix (e.g., \"3a\", \"el\", \"bo\", \"sh\"): ";
    std::string prefix;
    if (!std::getline(std::cin, prefix) || prefix.empty()) return;

    std::vector<Suggestion> matches = engine.autocomplete(prefix, 8);
    if (matches.empty()) {
        std::cout << "No dictionary words start with \"" << prefix << "\".\n";
        return;
    }

    std::cout << "\nTop autocomplete completions for \"" << prefix << "\":\n";
    for (size_t i = 0; i < matches.size(); ++i) {
        std::cout << "  " << (i + 1) << ". " << matches[i].word
                  << " (freq=" << matches[i].frequency << ")\n";
    }
}

static void handleLearnWord(AutocorrectEngine& engine) {
    std::cout << "\nEnter word to add or boost: ";
    std::string word;
    if (!std::getline(std::cin, word) || word.empty()) return;

    std::cout << "Enter frequency weight to add (default 10): ";
    std::string freqStr;
    int weight = 10;
    if (std::getline(std::cin, freqStr) && !freqStr.empty()) {
        try {
            weight = std::stoi(freqStr);
            if (weight <= 0) weight = 1;
        } catch (...) {
            weight = 10;
        }
    }

    bool isNew = engine.learnWord(word, weight);
    if (isNew) {
        std::cout << "Inserted new word \"" << AutocorrectEngine::cleanToken(word)
                  << "\" with frequency " << weight << ".\n";
    } else {
        std::cout << "Updated existing word \"" << AutocorrectEngine::cleanToken(word)
                  << "\" (+" << weight << " frequency).\n";
    }
}

static void runTestSuite(const AutocorrectEngine& engine, const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cout << "Could not open \"" << filename << "\".\n";
        return;
    }

    std::cout << "\n==================== AUTOMATED TEST SUITE ====================\n";
    std::string line;
    int caseNum = 0;
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        ++caseNum;
        std::cout << "\n[Test #" << caseNum << "] Input: \"" << line << "\"\n";

        std::vector<TokenReport> reports = engine.checkSentence(line, 3);
        for (size_t i = 0; i < reports.size(); ++i) {
            const TokenReport& r = reports[i];
            if (r.status == WordStatus::EXACT_MATCH) {
                std::cout << "   - " << r.cleanedToken << " -> EXACT\n";
            } else if (r.status == WordStatus::VARIANT_MATCH) {
                std::cout << "   - " << r.cleanedToken << " -> VARIANT of \""
                          << r.matchedDictWord << "\" [" << r.variantRule << "]\n";
            } else {
                std::cout << "   - " << r.cleanedToken << " -> MISSPELLED";
                if (!r.suggestions.empty()) {
                    std::cout << " (Top suggestion: " << r.suggestions[0].word
                              << ", dist=" << r.suggestions[0].editDistance << ")";
                } else {
                    std::cout << " (No close matches)";
                }
                std::cout << "\n";
            }
        }
    }
    std::cout << "\n================== END OF TEST SUITE (" << caseNum << " cases) ==================\n";
}

static void printStats(const AutocorrectEngine& engine) {
    std::cout << "\n--- Custom Open-Addressing Hash Table Metrics ---\n";
    std::cout << "  Total Stored Words : " << engine.getDictionarySize() << "\n";
    std::cout << "  Bucket Capacity    : " << engine.getTableCapacity() << "\n";
    std::cout << "  Current Load Factor: " << std::fixed << std::setprecision(4)
              << engine.getLoadFactor() << " (max threshold: 0.7000)\n";
    std::cout << "  Probing Collisions : " << engine.getCollisionCount() << "\n";
}

int main() {
    printBanner();

    AutocorrectEngine engine;
    const std::string dictFile = "dictionary.txt";
    int loaded = engine.loadDictionary(dictFile);

    if (loaded < 0) {
        std::cerr << "ERROR: Could not open '" << dictFile
                  << "'. Ensure it is in the working directory.\n";
        return 1;
    }

    std::cout << "Loaded " << loaded << " Arabizi dictionary entries from '" << dictFile << "'.\n";
    printStats(engine);

    while (true) {
        printMenu();
        std::string choice;
        if (!std::getline(std::cin, choice)) break;

        if (choice == "1") {
            handleSingleWordCheck(engine);
        } else if (choice == "2") {
            handleSentenceCheck(engine);
        } else if (choice == "3") {
            handleAutocomplete(engine);
        } else if (choice == "4") {
            handleLearnWord(engine);
        } else if (choice == "5") {
            runTestSuite(engine, "test_sentences.txt");
        } else if (choice == "6") {
            printStats(engine);
        } else if (choice == "0") {
            std::cout << "Goodbye!\n";
            break;
        } else {
            std::cout << "Invalid selection. Please enter a number from 0 to 6.\n";
        }
    }

    return 0;
}