/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include <ethangulinput.h>
#include <cassert>

namespace {
std::u32string typeKeys(std::string_view keys) {
    EtHangulInput input;
    std::u32string result;
    for (char key : keys) result += input.inputJamo(EtHangulInput::dubeolsikJamo(key));
    result += input.commit();
    return result;
}
}

void testHangulInput() {
    assert(typeKeys("gksrmf") == U"한글");
    assert(typeKeys("gkrry") == U"학교");
    assert(typeKeys("gkRy") == U"하꾜");
    assert(typeKeys("rkqtdl") == U"값이");
    assert(typeKeys("rkrtk") == U"각사");
    assert(typeKeys("rhk") == U"과");
    assert(!EtHangulInput::dubeolsikJamo(U'1'));

    EtHangulInput input;
    for (char32_t i = 0; i < 11172; ++i) {
        assert(input.inputJamo(0x1100 + i / 588).empty());
        assert(input.inputJamo(0x1161 + i / 28 % 21).empty());
        if (i % 28) assert(input.inputJamo(0x11a7 + i % 28).empty());
        const std::u32string expected(1, U'가' + i);
        assert(input.preedit() == expected && input.commit() == expected);
    }
    for (char32_t c : std::u32string_view(U"ㄱㅗㅏㄹㄱ")) input.inputJamo(c);
    assert(input.backspace() && input.preedit() == U"괄");
    assert(input.backspace() && input.preedit() == U"과");
    assert(input.backspace() && input.preedit() == U"고");
    input.reset();
    input.inputJamo(U'ㄲ');
    assert(input.backspace() && input.preedit().empty() && !input.backspace());

    using Key = EtHangulInput::CheonjiinKey;
    input.inputCheonjiin(Key::Giyeok);
    input.inputCheonjiin(Key::Giyeok, true);
    assert(input.preedit() == U"ㅋ");
    input.inputCheonjiin(Key::Giyeok, true);
    input.inputCheonjiin(Key::Vertical);
    input.inputCheonjiin(Key::Dot);
    assert(input.preedit() == U"까");
    assert(input.backspace() && input.commit() == U"끼");
    input.inputCheonjiin(Key::Giyeok);
    input.inputCheonjiin(Key::Giyeok);
    assert(input.commit() == U"ㄱㄱ");
}
