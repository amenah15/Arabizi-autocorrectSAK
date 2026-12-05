#ifndef VARIANTENGINE_H
#define VARIANTENGINE_H

#include <string>
#include <vector>

/**
 * @class VariantEngine
 * @brief Recognizes non-standard Arabizi spelling variants by normalizing words
 *        into phonetic/orthographic skeletons and generating candidate forms.
 *
 * Responsibilities:
 * - Implements 6 distinct Egyptian Arabizi spelling variation rules (Feature F3):
 *   1. Number-to-letter substitutions (e.g., 3<->a, 7<->h, 5<->kh, 2<->a/e, 9<->s, 6<->t, 8<->gh)
 *   2. Digraph equivalents (e.g., sh<->ch, kh<->5, gh<->8, th<->s/t)
 *   3. Internal short vowel omission & substitution (e.g., 3ayez <-> 3ayz, msh <-> mesh <-> mish)
 *   4. Double-letter collapsing (e.g., wallahi <-> walahi, yalla <-> yala)
 *   5. Definite article prefix normalization (e.g., el- / el / al)
 *   6. Terminal taa-marbuta variations (-a <-> -ah / -eh, e.g., bokra <-> bokrah)
 */
class VariantEngine {
public:
    // Converts any Arabizi word into a canonical phonetic skeleton so different
    // spellings of the same word produce the exact same normalized key.
    static std::string normalizeSkeleton(const std::string& word);

    // Checks whether two words are recognized spelling variants of each other
    // and returns a human-readable label of the primary variation rule matched.
    static bool areVariants(const std::string& inputWord,
                            const std::string& dictWord,
                            std::string& matchedRuleOut);

private:
    static std::string normalizePrefix(const std::string& word);
    static std::string normalizeSuffix(const std::string& word);
    static std::string replaceDigraphsAndNumbers(const std::string& word);
    static std::string collapseDoubles(const std::string& word);
    static std::string stripInternalShortVowels(const std::string& word);
    static bool isVowel(char c);
};

#endif // VARIANTENGINE_H