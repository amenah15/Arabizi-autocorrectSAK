#include "VariantEngine.h"
#include <cctype>

bool VariantEngine::isVowel(char c) {
    return c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u';
}

/**
 * Rule 5: Definite article normalization ("el-", "al-", "el", "al").
 * Egyptians inconsistently write "el meeting", "el-meeting", "elmeeting", or "almeeting".
 */
std::string VariantEngine::normalizePrefix(const std::string& word) {
    if (word.size() > 4 && (word.rfind("el-", 0) == 0 || word.rfind("al-", 0) == 0)) {
        return "el" + word.substr(3);
    }
    if (word.size() > 4 && word.rfind("al", 0) == 0) {
        return "el" + word.substr(2);
    }
    return word;
}

/**
 * Rule 6: Terminal taa-marbuta endings (-ah, -eh, -a, -e).
 * Words ending in "-ah" or "-eh" (e.g., "bokrah", "kedah") map to "-a".
 */
std::string VariantEngine::normalizeSuffix(const std::string& word) {
    if (word.size() > 3) {
        std::string lastTwo = word.substr(word.size() - 2);
        if (lastTwo == "ah" || lastTwo == "eh") {
            return word.substr(0, word.size() - 1); // strips trailing 'h', leaving 'a' or 'e'
        }
    }
    return word;
}

/**
 * Rules 1 & 2: Number-to-letter substitutions & digraph equivalents.
 * Maps Arabic-numeral stand-ins and multi-letter consonants to unified tokens:
 * - '3' -> 'a'  (3ayez / aayez)
 * - '2' -> 'a'  (a2ablak / aablak, su2al / soal)
 * - '7' -> 'h'  (7abibi / habibi)
 * - '5' / "kh" -> 'x' (5alas / khalas)
 * - '8' / "gh" -> 'g' (8ali / ghali)
 * - '6' -> 't'  (6ayeb / tayeb)
 * - '9' -> 's'  (9aba7 / saba7)
 * - "sh" / "ch" -> '$' (msh / mch, shokran / chokran)
 * - "th" -> 't' (katheer / kateer)
 * - 'q' -> 'k'  (qahwa / kahwa)
 */
std::string VariantEngine::replaceDigraphsAndNumbers(const std::string& word) {
    std::string result;
    result.reserve(word.size());

    for (size_t i = 0; i < word.size(); ++i) {
        // Check 2-character digraphs first
        if (i + 1 < word.size()) {
            std::string pair = word.substr(i, 2);
            if (pair == "kh") {
                result.push_back('x');
                ++i;
                continue;
            }
            if (pair == "gh") {
                result.push_back('g');
                ++i;
                continue;
            }
            if (pair == "sh" || pair == "ch") {
                result.push_back('$');
                ++i;
                continue;
            }
            if (pair == "th") {
                result.push_back('t');
                ++i;
                continue;
            }
            if (pair == "ou" || pair == "oo" || pair == "ee") {
                result.push_back(pair[0]);
                ++i;
                continue;
            }
        }

        char c = word[i];
        switch (c) {
            case '3': result.push_back('a'); break;
            case '2': result.push_back('a'); break;
            case '7': result.push_back('h'); break;
            case '5': result.push_back('x'); break;
            case '8': result.push_back('g'); break;
            case '6': result.push_back('t'); break;
            case '9': result.push_back('s'); break;
            case 'q': result.push_back('k'); break;
            case 'z': result.push_back('s'); break; // Egyptian dialect z/dh/th overlap (e.g., kaza/katha)
            default:  result.push_back(c);   break;
        }
    }
    return result;
}

/**
 * Rule 4: Double letter / gemination collapsing.
 * Arabizi writers often omit or add doubled consonants/vowels (e.g., "wallahi" vs "walahi",
 * "yalla" vs "yala", "keda" vs "kedaa").
 */
std::string VariantEngine::collapseDoubles(const std::string& word) {
    if (word.empty()) return word;
    std::string result;
    result.reserve(word.size());
    result.push_back(word[0]);

    for (size_t i = 1; i < word.size(); ++i) {
        if (word[i] != result.back()) {
            result.push_back(word[i]);
        }
    }
    return result;
}

/**
 * Rule 3: Short vowel omission & substitution.
 * Because Arabic short vowels (fatha, kasra, damma) are unwritten in Arabic script,
 * Arabizi writers freely drop or swap internal vowels: "3ayez" vs "3ayz",
 * "msh" vs "mesh" vs "mish", "bokra" vs "bukra".
 * Preserves the first character even if it is a vowel so words like "ana" stay distinct.
 */
std::string VariantEngine::stripInternalShortVowels(const std::string& word) {
    if (word.size() <= 2) return word;

    std::string result;
    result.reserve(word.size());
    result.push_back(word[0]); // Keep leading character intact

    for (size_t i = 1; i < word.size(); ++i) {
        // Keep final vowel if it distinguishes endings (e.g., "bokra" vs "bokr"),
        // or strip all internal short vowels
        if (!isVowel(word[i]) || i == word.size() - 1) {
            result.push_back(word[i]);
        }
    }
    return result;
}

std::string VariantEngine::normalizeSkeleton(const std::string& word) {
    if (word.empty()) return "";

    std::string step1 = normalizePrefix(word);
    std::string step2 = normalizeSuffix(step1);
    std::string step3 = replaceDigraphsAndNumbers(step2);
    std::string step4 = collapseDoubles(step3);
    std::string step5 = stripInternalShortVowels(step4);
    return step5;
}

bool VariantEngine::areVariants(const std::string& inputWord,
                                const std::string& dictWord,
                                std::string& matchedRuleOut) {
    if (inputWord == dictWord) return false; // Exact match, not a variant

    std::string skelIn = normalizeSkeleton(inputWord);
    std::string skelDict = normalizeSkeleton(dictWord);

    if (skelIn.empty() || skelIn != skelDict) {
        return false;
    }

    // Diagnose which specific variation rule triggered so we can report it clearly
    if (normalizePrefix(inputWord) != inputWord || normalizePrefix(dictWord) != dictWord) {
        matchedRuleOut = "Definite article prefix variation (el-/al)";
    } else if (normalizeSuffix(inputWord) != inputWord || normalizeSuffix(dictWord) != dictWord) {
        matchedRuleOut = "Terminal taa-marbuta ending (-a/-ah/-eh)";
    } else if (collapseDoubles(inputWord) != inputWord || collapseDoubles(dictWord) != dictWord) {
        matchedRuleOut = "Double-letter / gemination variation";
    } else if (replaceDigraphsAndNumbers(inputWord) == replaceDigraphsAndNumbers(dictWord)) {
        matchedRuleOut = "Number-to-letter or digraph substitution";
    } else {
        matchedRuleOut = "Short vowel omission or substitution";
    }

    return true;
}