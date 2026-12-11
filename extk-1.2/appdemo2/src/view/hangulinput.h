// SPDX-License-Identifier: GPL-2.0+

#ifndef _hangulinput_h_
#define _hangulinput_h_

#include <cstddef>
#include <string>
#include <string_view>

namespace demo2 {

/** @brief 두벌식 자모와 천지인 입력으로 한글을 조합한다. */
class HangulInput {
public:
    enum class CheonjiinKey {
        Vertical, Dot, Horizontal,
        Giyeok, Nieun, Digeut, Bieup, Siot, Jieut, Ieung,
    };

    // Return the text that is complete. Any pending strokes remain in preedit().
    std::u32string inputJamo(char32_t jamo);
    // cycle is true only for a timely repeat of the same consonant button.
    std::u32string inputCheonjiin(CheonjiinKey key, bool cycle = false);

    std::u32string preedit() const;
    bool backspace();
    std::u32string commit();
    void reset();

private:
    char32_t leading = 0;
    char32_t medial = 0;
    char32_t trailing = 0;
    std::u32string medial_strokes;
    std::u32string pending_vowels;
    CheonjiinKey tap_key = CheonjiinKey::Vertical;
    std::size_t tap_variant = 0;

    void emitSyllable(std::u32string& out);
    void addJamo(char32_t jamo, std::u32string& out, bool allow_tense_pair = true);
    void addVowel(char32_t vowel, std::u32string_view strokes, std::u32string& out);
    void settleVowels(std::u32string& out);
    void settleConsonant(std::u32string& out);
};

} // namespace demo2

#endif // _hangulinput_h_
