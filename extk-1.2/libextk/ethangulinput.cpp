/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "ethangulinput.h"
#include "ettextinput.h"
#include <exiconv.h>
#include <utility>

namespace {

// The indices are the modern Hangul vowel, onset and coda order in Unicode.
constexpr std::u32string_view leading_order = U"ㄱㄲㄴㄷㄸㄹㅁㅂㅃㅅㅆㅇㅈㅉㅊㅋㅌㅍㅎ";
constexpr std::u32string_view medial_order = U"ㅏㅐㅑㅒㅓㅔㅕㅖㅗㅘㅙㅚㅛㅜㅝㅞㅟㅠㅡㅢㅣ";
constexpr std::u32string_view trailing_order = U" ㄱㄲㄳㄴㄵㄶㄷㄹㄺㄻㄼㄽㄾㄿㅀㅁㅂㅄㅅㅆㅇㅈㅊㅋㅌㅍㅎ";

/** @brief 순서가 있는 두 자모와 그 결합 결과를 한 항목으로 보관한다. */
struct JamoPair {
    char32_t first;
    char32_t second;
    char32_t joined;
};

constexpr JamoPair compound_vowels[] = {
    {U'ㅗ', U'ㅏ', U'ㅘ'}, {U'ㅗ', U'ㅐ', U'ㅙ'}, {U'ㅗ', U'ㅣ', U'ㅚ'},
    {U'ㅜ', U'ㅓ', U'ㅝ'}, {U'ㅜ', U'ㅔ', U'ㅞ'}, {U'ㅜ', U'ㅣ', U'ㅟ'},
    {U'ㅡ', U'ㅣ', U'ㅢ'},
};

constexpr JamoPair compound_finals[] = {
    {U'ㄱ', U'ㅅ', U'ㄳ'}, {U'ㄴ', U'ㅈ', U'ㄵ'}, {U'ㄴ', U'ㅎ', U'ㄶ'},
    {U'ㄹ', U'ㄱ', U'ㄺ'}, {U'ㄹ', U'ㅁ', U'ㄻ'}, {U'ㄹ', U'ㅂ', U'ㄼ'},
    {U'ㄹ', U'ㅅ', U'ㄽ'}, {U'ㄹ', U'ㅌ', U'ㄾ'}, {U'ㄹ', U'ㅍ', U'ㄿ'},
    {U'ㄹ', U'ㅎ', U'ㅀ'}, {U'ㅂ', U'ㅅ', U'ㅄ'},
};

/**
 * @brief 두 자모의 결합 결과를 표에서 찾는다.
 *
 * 겹모음, 겹받침 표에 같은 규칙을 적용할 수 있도록 두 항목의 순서를 비교한다.
 * @tparam N 결합 표의 항목 수.
 * @param pairs 결합할 수 있는 자모 두 개와 결과를 담은 표.
 * @param first 결합의 첫 번째 자모.
 * @param second 결합의 두 번째 자모.
 * @return 결합 결과 또는 표에 조합이 없으면 0.
 */
template <std::size_t N>
char32_t combine(const JamoPair (&pairs)[N], const char32_t first, const char32_t second) noexcept
{
    for (const JamoPair& pair : pairs) {
        if ((pair.first == first) && (pair.second == second)) {
            return pair.joined;
        }
    }
    return 0;
}

/**
 * @brief 결합 자모를 구성하는 두 자모를 표에서 찾는다.
 *
 * 받침을 다음 초성으로 넘기거나 조합을 되돌릴 때 결합된 값을 검색한다.
 * @tparam N 결합 표의 항목 수.
 * @param pairs 결합 관계를 담고 있는 표.
 * @param joined 분해할 결합 자모.
 * @return 대응 항목의 주소 또는 항목이 없으면 nullptr.
 */
template <std::size_t N>
const JamoPair* split(const JamoPair (&pairs)[N], const char32_t joined) noexcept
{
    for (const JamoPair& pair : pairs) {
        if (pair.joined == joined) {
            return &pair;
        }
    }
    return nullptr;
}

/**
 * @brief 현대 한글의 초성으로 사용할 수 있는지 판별한다.
 *
 * 유니코드 초성 순서와 같은 호환 자모 표를 사용한다.
 * @param jamo 확인할 호환 자모.
 * @return 초성 표에 있으면 true, 그 외에는 false.
 */
bool isLeading(const char32_t jamo) noexcept
{
    return leading_order.find(jamo) != std::u32string_view::npos;
}

/**
 * @brief 현대 한글의 종성으로 사용할 수 있는지 판별한다.
 *
 * 종성 표에서 받침이 없는 상태를 나타내는 첫 항목을 제외하고 찾는다.
 * @param jamo 확인할 호환 자모.
 * @return 종성 표에 있으면 true, 그 외에는 false.
 */
bool isTrailing(const char32_t jamo) noexcept
{
    return trailing_order.find(jamo, 1) != std::u32string_view::npos;
}

/**
 * @brief 현대 한글 자모를 내부 호환 자모 표기로 정규화한다.
 *
 * 분해된 초성, 중성 또는 종성 코드 포인트를 해당 유니코드 순서의 호환 자모로 바꾼다.
 * @param jamo 정규화할 유니코드 코드 포인트.
 * @return 변환에 해당하면 호환 자모, 그 외에는 입력 값.
 */
char32_t compatibilityJamo(const char32_t jamo) noexcept
{
    if ((jamo >= U'\u1100') && (jamo <= U'\u1112')) {
        return leading_order[jamo - U'\u1100'];
    }
    if ((jamo >= U'\u1161') && (jamo <= U'\u1175')) {
        return medial_order[jamo - U'\u1161'];
    }
    if ((jamo >= U'\u11A8') && (jamo <= U'\u11C2')) {
        return trailing_order[jamo - U'\u11A7'];
    }
    return jamo;
}

/** @brief 천지인 모음 획의 순서와 완성 모음을 연결한다. */
struct StrokeVowel {
    std::u32string_view strokes;
    char32_t vowel;
};

constexpr StrokeVowel stroke_vowels[] = {
    {U"ㅣ", U'ㅣ'},         {U"ㅡ", U'ㅡ'},
    {U"ㅣㆍ", U'ㅏ'},       {U"ㅣㆍㅣ", U'ㅐ'},
    {U"ㅣㆍㆍ", U'ㅑ'},     {U"ㅣㆍㆍㅣ", U'ㅒ'},
    {U"ㆍㅣ", U'ㅓ'},       {U"ㆍㅣㅣ", U'ㅔ'},
    {U"ㆍㆍㅣ", U'ㅕ'},     {U"ㆍㆍㅣㅣ", U'ㅖ'},
    {U"ㆍㅡ", U'ㅗ'},       {U"ㆍㅡㅣㆍ", U'ㅘ'},
    {U"ㆍㅡㅣㆍㅣ", U'ㅙ'}, {U"ㆍㅡㅣ", U'ㅚ'},
    {U"ㆍㆍㅡ", U'ㅛ'},     {U"ㅡㆍ", U'ㅜ'},
    {U"ㅡㆍㆍㅣ", U'ㅝ'},   {U"ㅡㆍㆍㅣㅣ", U'ㅞ'},
    {U"ㅡㆍㅣ", U'ㅟ'},     {U"ㅡㆍㆍ", U'ㅠ'},
    {U"ㅡㅣ", U'ㅢ'},
};

/**
 * @brief 입력한 획을 천지인 모음으로 이어갈 수 있는지 확인한다.
 *
 * 모음 표에서 현재 입력으로 시작하는 항목을 찾는다. 완성된 모음과 이어 입력할 수 있는 중간 상태를 모두 허용한다.
 * @param strokes 지금까지 입력한 천지인 모음 획의 순서.
 * @return 모음 표의 항목과 접두부가 일치하면 true, 그 외에는 false.
 */
bool isVowelPrefix(const std::u32string_view strokes) noexcept
{
    for (const StrokeVowel& entry : stroke_vowels) {
        if (entry.strokes.substr(0, strokes.size()) == strokes) {
            return true;
        }
    }
    return false;
}

/**
 * @brief 천지인 획의 완성 모음을 찾는다.
 *
 * 모음 표 전체에서 획의 순서와 길이가 모두 같은 항목을 선택한다.
 * @param strokes 완성 여부를 확인할 모음 획.
 * @return 완성된 모음 또는 정확한 대응이 없으면 0.
 */
char32_t lookupVowel(const std::u32string_view strokes) noexcept
{
    for (const StrokeVowel& entry : stroke_vowels) {
        if (entry.strokes == strokes) {
            return entry.vowel;
        }
    }
    return 0;
}

/**
 * @brief 천지인 모음 키를 획 하나로 변환한다.
 *
 * 세로, 점, 가로 키를 각각 ㅣ, ㆍ, ㅡ에 대응한다.
 * @param key 천지인 키 종류.
 * @return 대응하는 모음 획 또는 다른 키이면 0.
 */
char32_t vowelStroke(const EtHangulInput::CheonjiinKey key) noexcept
{
    switch (key) {
        case EtHangulInput::CheonjiinKey::Vertical:   return U'ㅣ';
        case EtHangulInput::CheonjiinKey::Dot:        return U'ㆍ';
        case EtHangulInput::CheonjiinKey::Horizontal: return U'ㅡ';
        default: return 0;
    }
}

/**
 * @brief 천지인 자음 키에서 순환하는 자모 목록을 구한다.
 *
 * 목록을 키를 다시 눌렀을 때 전환되는 순서대로 반환한다.
 * @param key 후보를 찾을 천지인 키 종류.
 * @return 정적 자모 문자열의 뷰. 자음 키 외의 값에는 빈 뷰를 반환한다.
 */
std::u32string_view consonantCycle(const EtHangulInput::CheonjiinKey key) noexcept
{
    switch (key) {
        case EtHangulInput::CheonjiinKey::Giyeok: return U"ㄱㅋㄲ";
        case EtHangulInput::CheonjiinKey::Nieun:  return U"ㄴㄹ";
        case EtHangulInput::CheonjiinKey::Digeut: return U"ㄷㅌㄸ";
        case EtHangulInput::CheonjiinKey::Bieup:  return U"ㅂㅍㅃ";
        case EtHangulInput::CheonjiinKey::Siot:   return U"ㅅㅎㅆ";
        case EtHangulInput::CheonjiinKey::Jieut:  return U"ㅈㅊㅉ";
        case EtHangulInput::CheonjiinKey::Ieung:  return U"ㅇㅁ";
        default: return {};
    }
}

} // namespace

/**
 * @brief 영문 키를 두벌식 자모로 변환한다.
 *
 * 대문자 표에는 Shift 입력으로 만드는 된소리와 복합 모음이 포함된다.
 * @param key 영문 키에 해당하는 유니코드 문자.
 * @return 대응하는 한글 자모 또는 두벌식 문자 키가 아니면 0.
 */
char32_t EtHangulInput::dubeolsikJamo(const char32_t key) noexcept
{
    static constexpr std::u32string_view lower = U"ㅁㅠㅊㅇㄷㄹㅎㅗㅑㅓㅏㅣㅡㅜㅐㅔㅂㄱㄴㅅㅕㅍㅈㅌㅛㅋ";
    static constexpr std::u32string_view upper = U"ㅁㅠㅊㅇㄸㄹㅎㅗㅑㅓㅏㅣㅡㅜㅒㅖㅃㄲㄴㅆㅕㅍㅉㅌㅛㅋ";
    if ((key >= U'a') && (key <= U'z')) {
        return lower[key - U'a'];
    }
    if ((key >= U'A') && (key <= U'Z')) {
        return upper[key - U'A'];
    }
    return 0;
}

/**
 * @brief 조합 중인 음절이나 단독 자모를 확정한다.
 *
 * 초성과 중성이 있으면 유니코드 한글 음절 공식으로 완성하고, 하나만 있으면 해당 자모를 기록한다. 조합 슬롯과 중성 획 정보를 초기화한다.
 * @param[in,out] out 확정된 코드 포인트를 덧붙일 출력 문자열.
 */
void EtHangulInput::emitSyllable(std::u32string& out)
{
    if ((leading != 0) && (medial != 0)) {
        const std::size_t onset = leading_order.find(leading);
        const std::size_t vowel = medial_order.find(medial);
        const std::size_t coda = (trailing == 0) ? 0 : trailing_order.find(trailing);
        out.push_back(static_cast<char32_t>(U'가' + (onset * 21 + vowel) * 28 + coda));
    } else if (leading != 0) {
        out.push_back(leading);
    } else if (medial != 0) {
        out.push_back(medial);
    }
    leading = medial = trailing = 0;
    medial_strokes.clear();
}

/**
 * @brief 중성 후보를 현재 음절에 반영한다.
 *
 * 받침 뒤의 모음에서 단일 받침 또는 겹받침의 뒤 자모를 다음 초성으로 넘긴다. 기존 중성이 있으면 겹모음을 시도하고 음절을 닫아야 할 때 출력한다.
 * @param vowel 추가할 호환 모음.
 * @param strokes 되돌리기에 사용할 천지인 획 또는 빈 뷰.
 * @param[in,out] out 조합 경계에서 확정된 글자를 덧붙일 문자열.
 */
void EtHangulInput::addVowel(const char32_t vowel, const std::u32string_view strokes, std::u32string& out)
{
    if (trailing != 0) {
        // Compound codas split across the syllable boundary. A tense consonant
        // such as ㄲ moves to the next onset as a single consonant.
        const JamoPair* const pair = split(compound_finals, trailing);
        const char32_t onset = (pair != nullptr) ? pair->second : trailing;
        trailing = (pair != nullptr) ? pair->first : 0;
        emitSyllable(out);
        leading = onset;
    } else if (medial != 0) {
        const char32_t joined = combine(compound_vowels, medial, vowel);
        if (joined != 0) {
            medial = joined;
            if (medial_strokes.empty() || strokes.empty()) {
                medial_strokes.clear();
            } else {
                medial_strokes.append(strokes);
            }
            return;
        }
        emitSyllable(out);
    } else if ((leading != 0) && !isLeading(leading)) {
        emitSyllable(out);
    }
    medial = vowel;
    medial_strokes.assign(strokes);
}

/**
 * @brief 자모 종류와 진행 중인 조합에 따라 입력을 처리한다.
 *
 * 모음은 중성으로 추가한다. 자음은 초성, 받침, 겹받침 순으로 현재 음절에 들어갈 자리를 판단하고 필요 시 이전 음절을 확정한다.
 * @param jamo 입력할 호환 자모 또는 그대로 출력할 문자.
 * @param[in,out] out 조합 경계에서 확정된 글자를 덧붙일 문자열.
 */
void EtHangulInput::addJamo(const char32_t jamo, std::u32string& out)
{
    if (medial_order.find(jamo) != std::u32string_view::npos) {
        addVowel(jamo, {}, out);
        return;
    }
    if (!isLeading(jamo) && !isTrailing(jamo)) {
        emitSyllable(out);
        out.push_back(jamo);
        return;
    }

    // Repeated keys begin a new syllable. Shift or a Cheonjiin cycle
    // supplies a tense consonant in a single stroke.
    if (medial != 0 && leading != 0) {
        if ((trailing == 0) && isTrailing(jamo)) {
            trailing = jamo;
            return;
        }
        const char32_t joined = combine(compound_finals, trailing, jamo);
        if (isTrailing(joined)) {
            trailing = joined;
            return;
        }
    }
    emitSyllable(out);
    leading = jamo;
}

/**
 * @brief 대기 중인 천지인 획 입력을 마무리한다.
 *
 * 완성 모음이 있으면 중성으로 적용한다. 모음을 만들 수 없으면 이전 음절과 입력한 획 자체를 출력하고 획 버퍼를 비운다.
 * @param[in,out] out 확정된 글자나 모음 획을 덧붙일 문자열.
 */
void EtHangulInput::settleVowels(std::u32string& out)
{
    if (pending_vowels.empty()) {
        return;
    }
    const char32_t vowel = lookupVowel(pending_vowels);
    if (vowel != 0) {
        addVowel(vowel, pending_vowels, out);
    } else {
        emitSyllable(out);
        out.append(pending_vowels);
    }
    pending_vowels.clear();
}

/**
 * @brief 대기 중인 천지인 자음을 조합에 넣는다.
 *
 * 현재 순환 후보를 선택해 별도의 자음 입력으로 처리한 뒤 대기 키와 후보 인덱스를 초기화한다.
 * @param[in,out] out 자음을 적용하면서 확정된 글자를 덧붙일 문자열.
 */
void EtHangulInput::settleConsonant(std::u32string& out)
{
    const std::u32string_view letters = consonantCycle(tap_key);
    if (!letters.empty()) {
        // A separate tap group is a separate keystroke. Tense consonants in
        // Cheonjiin are selected by cycling, not by joining timed-out taps.
        addJamo(letters[tap_variant], out);
        tap_key = CheonjiinKey::Vertical;
        tap_variant = 0;
    }
}

/**
 * @brief 유효한 유니코드 코드 포인트 하나를 조합기에 입력한다.
 *
 * 천지인 대기 입력을 먼저 정리한 뒤 현대 한글 자모를 호환 자모로 변환해 조합한다. 남은 조합 상태는 다음 입력에도 유지한다.
 * @param jamo 입력할 유니코드 코드 포인트.
 * @return 이번에 확정된 글자. 0, 서로게이트, 유니코드 범위 밖 값에는 빈 문자열을 반환한다.
 */
std::u32string EtHangulInput::inputJamo(const char32_t jamo)
{
    std::u32string out;
    if ((jamo == 0) || (jamo > U'\U0010FFFF') || ((jamo >= 0xD800) && (jamo <= 0xDFFF))) {
        return out;
    }
    settleConsonant(out);
    settleVowels(out);
    addJamo(compatibilityJamo(jamo), out);
    return out;
}

/**
 * @brief 천지인 키를 획 입력 또는 자음 후보 선택으로 처리한다.
 *
 * 모음 획이 더 이상 유효한 접두부가 되지 않으면 이전 획을 마무리한다. 자음 키를 다시 누르는 동작은 현재 키의 다음 후보를 선택한다.
 * @param key 입력한 천지인 키 종류.
 * @param cycle 같은 자음 키를 반복한 경우 후보를 순환할지 여부.
 * @return 이번 입력에서 확정된 글자. 대기 중인 조합은 preedit()로 볼 수 있다.
 */
std::u32string EtHangulInput::inputCheonjiin(const CheonjiinKey key, const bool cycle)
{
    std::u32string out;
    const char32_t stroke = vowelStroke(key);
    if (stroke != 0) {
        settleConsonant(out);
        pending_vowels.push_back(stroke);
        if (!isVowelPrefix(pending_vowels)) {
            pending_vowels.pop_back();
            settleVowels(out);
            pending_vowels.push_back(stroke);
        }
        return out;
    }

    const std::u32string_view letters = consonantCycle(key);
    if (letters.empty()) {
        return out;
    }
    settleVowels(out);
    if (cycle && (key == tap_key)) {
        tap_variant = (tap_variant + 1) % letters.size();
    } else {
        settleConsonant(out);
        tap_key = key;
        tap_variant = 0;
    }
    return out;
}

/**
 * @brief 현재 조합이 확정될 경우 표시될 문자열을 구한다.
 *
 * 조합기를 복사해 그 사본에 commit()을 적용하므로 실제 입력 조합은 유지된다.
 * @return 입력 필드에 표시할 UTF-32 조합 미리보기.
 */
std::u32string EtHangulInput::preedit() const
{
    EtHangulInput preview(*this);
    return preview.commit();
}

/**
 * @brief 가장 최근의 조합 요소를 하나 되돌린다.
 *
 * 대기 모음 획, 자음 후보, 종성, 중성, 초성 순으로 검사한다. 결합 자모는 가능한 경우 첫 구성 자모까지 되돌린다.
 * @return 조합에서 지운 요소가 있으면 true, 없으면 false.
 */
bool EtHangulInput::backspace()
{
    if (!pending_vowels.empty()) {
        pending_vowels.pop_back();
    } else if (!consonantCycle(tap_key).empty()) {
        tap_key = CheonjiinKey::Vertical;
        tap_variant = 0;
    } else if (trailing != 0) {
        const JamoPair* pair = split(compound_finals, trailing);
        trailing = (pair != nullptr) ? pair->first : 0;
    } else if (!medial_strokes.empty()) {
        pending_vowels = std::exchange(medial_strokes, {});
        pending_vowels.pop_back();
        medial = 0;
    } else if (medial != 0) {
        const JamoPair* const pair = split(compound_vowels, medial);
        medial = (pair != nullptr) ? pair->first : 0;
    } else if (leading != 0) {
        leading = 0;
    } else {
        return false;
    }
    return true;
}

/**
 * @brief 대기 중인 입력과 음절을 모두 확정한다.
 *
 * 대기 자음과 모음 획을 조합에 반영한 후 남은 자모나 음절을 출력한다.
 * @return 이번에 확정한 UTF-32 문자열.
 */
std::u32string EtHangulInput::commit()
{
    std::u32string out;
    settleConsonant(out);
    settleVowels(out);
    emitSyllable(out);
    return out;
}

/**
 * @brief 입력 조합 상태를 초기화한다.
 *
 * 초성, 중성, 종성과 모음 획을 비우고 천지인 키와 자음 후보를 초기값으로 되돌린다.
 */
void EtHangulInput::reset() noexcept
{
    leading = medial = trailing = 0;
    medial_strokes.clear();
    pending_vowels.clear();
    tap_key = CheonjiinKey::Vertical;
    tap_variant = 0;
}

bool EtHangulInput::dispatch(EtTextInputTarget& target, std::u32string_view committed) const
{
    std::string bytes, pending;
    if (!exU32ToUtf8(committed, bytes) || !exU32ToUtf8(preedit(), pending)) return false;
    if (!bytes.empty() && !target.textInput({EtTextInput::Commit, bytes})) return false;
    if (!pending.empty()) return target.textInput({EtTextInput::Preedit, pending, pending.size()});
    return !bytes.empty() || target.textInput({EtTextInput::Cancel, {}});
}
