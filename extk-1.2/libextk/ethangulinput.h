/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __ethangulinput_h__
#define __ethangulinput_h__

#include <cstddef>
#include <string>
#include <string_view>

class EtTextInputTarget;

/** @brief 두벌식 자모와 천지인 입력으로 한글을 조합한다. */
class EtHangulInput {
public:
    enum class CheonjiinKey {
        Vertical, Dot, Horizontal,
        Giyeok, Nieun, Digeut, Bieup, Siot, Jieut, Ieung,
    };

    static char32_t dubeolsikJamo(char32_t key) noexcept;

    // Return the text that is complete. Any pending strokes remain in preedit().
    std::u32string inputJamo(char32_t jamo);
    // cycle is true only for a timely repeat of the same consonant button.
    std::u32string inputCheonjiin(CheonjiinKey key, bool cycle = false);

    std::u32string preedit() const;
    bool backspace();
    std::u32string commit();
    void reset() noexcept;

    // Send the output of this keystroke, then the remaining composition.
    bool dispatch(EtTextInputTarget& target, std::u32string_view committed = {}) const;

private:
    char32_t leading = 0;
    char32_t medial = 0;
    char32_t trailing = 0;
    std::u32string medial_strokes;
    std::u32string pending_vowels;
    CheonjiinKey tap_key = CheonjiinKey::Vertical;
    std::size_t tap_variant = 0;

    void emitSyllable(std::u32string& out);
    void addJamo(char32_t jamo, std::u32string& out);
    void addVowel(char32_t vowel, std::u32string_view strokes, std::u32string& out);
    void settleVowels(std::u32string& out);
    void settleConsonant(std::u32string& out);
};

#endif//__ethangulinput_h__
