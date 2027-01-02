/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "../demo_gl.h"
#include "../osal/osal.h"
#include "wgtuseredit.h"
#include <exlayout.h>
#include <extextlayout.h>
#include "../watch.h"
#include <algorithm>
#include <cstdio>
#include <utility>
#include "../message.h"
#include "drawing.h"

namespace demo2 {

static constexpr int32 margin = 16;
static constexpr int32 gap = 6;
static constexpr int32 key_h = 30;
static constexpr double name_font_size = 17.;
static constexpr const char* key_rows[] = {
    "1234567890", "qwertyuiop", "asdfghjkl", "zxcvbnm",
};
static constexpr const char* input_mode_names[] = {
    "user_mode_english", "user_mode_dubeolsik", "user_mode_cheonjiin",
};

using CheonjiinKey = ExHangulInput::CheonjiinKey;
static constexpr struct {
    CheonjiinKey key;
    const char* label;
} cheonjiin_keys[] = {
    { CheonjiinKey::Vertical,   "ㅣ" }, { CheonjiinKey::Dot,    "ㆍ" }, { CheonjiinKey::Horizontal, "ㅡ" },
    { CheonjiinKey::Giyeok, "ㄱ ㅋ ㄲ" }, { CheonjiinKey::Nieun, "ㄴ ㄹ" }, { CheonjiinKey::Digeut, "ㄷ ㅌ ㄸ" },
    { CheonjiinKey::Bieup,  "ㅂ ㅍ ㅃ" }, { CheonjiinKey::Siot, "ㅅ ㅎ ㅆ" }, { CheonjiinKey::Jieut, "ㅈ ㅊ ㅉ" },
    { CheonjiinKey::Ieung,     "ㅇ ㅁ" },
};
static constexpr size_t cheonjiin_count = sizeof(cheonjiin_keys) / sizeof(cheonjiin_keys[0]);
static constexpr uint64 cheonjiin_tap_window = 750000; // ExGetTickCount() uses microseconds

/**
 * @brief 이름 필드 내부의 텍스트 영역을 계산한다.
 *
 * 테두리 여백과 제목 표시 높이를 제외한 사각형을 그리기와 커서 위치 계산에서 함께 사용한다.
 * @param widget 이름 필드의 영역을 제공하는 위젯.
 * @return 윈도우 기준 좌표의 텍스트 영역.
 */
static ExglRect nameTextRect(const ExRect& widget)
{
    ExglRect rc(widget);
    rc.x += 10.;
    rc.w -= 20.;
    rc.y += 21.;
    rc.h -= 24.;
    return rc;
}

/**
 * @brief 편집 팝업의 배경과 제목을 그린다.
 *
 * 드래그 패널의 윈도우 기준 좌표를 구하고 현재 언어의 제목을 배치한다.
 * @param canvas 그리기 대상 캔버스.
 * @param widget 편집 오버레이의 위치를 제공하는 위젯.
 * @param damage 이번 그리기에 적용할 갱신 영역.
 */
void WgtUserEdit::onDraw(ExCanvas* canvas, const ExWgtRes* widget, const ExRegion* damage)
{
#if CONF_CAIRO
    if (!canvas->prepare<AppGl>()) return;
    AppGl& gl = canvas->gc<AppGl>();
    if (!gl.saveDraw()) return;
    cairo_identity_matrix(gl);
#else
    if (!canvas->isReady()) return;
    ExglCtx& gl = canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
#endif
    gl.clip(damage);
    try {
        const ExRect area_rect(widget->calcRect());

        ExRect dialog(drag.rect());
        dialog.move(area_rect.x, area_rect.y);
        drawModalPane(gl, ExglRect(area_rect), dialog, damage);
        drawText(gl, res.s.user_edit_title, ExglRect(dialog.x + margin, dialog.y + 12, 180, 32),
                 20., res.c.fg, ExglText::Left | ExglText::VCenter, true);
    } catch (...) {
        gl.restoreDraw();
        throw;
    }
    gl.restoreDraw();
}

// Drawing, hit testing and IME positioning use the same text metrics.
struct WgtUserEdit::NameLayout {
    const AppTextLayout* line = nullptr;
    ExglPoint at;
    double advance;

    bool shape(DemoGl& gl, const WgtUserEdit& edit, const ExglRect& text)
    {
#if CONF_CAIRO
        cairo_set_font_face(gl, res.f.gothic.crf);
        cairo_set_font_size(gl, name_font_size);
#else
        gl.set_font(res.f.gothic.crf, name_font_size);
#endif
        const auto& field = edit.name_field;
        std::string composed;
        std::string_view visible = edit.draft_name;
        if (!field.preview.empty()) {
            composed = edit.draft_name;
            composed.insert(edit.cursor, field.preview);
            visible = composed;
        }
        line = field.line->shape(gl.gc(), visible, res.f.gothic.crf, name_font_size);
        if (!line) return false;
        const size_t pos = edit.cursor + field.preview_cursor;
        advance = !field.preview.empty() && field.preview_cursor == field.preview.size()
            ? line->xAfter(pos) : line->xAt(pos);
        at = line->align(gl.gc(), text, ExglText::Left | ExglText::VCenter);
        // Editing preserves the advance of leading spaces on both backends.
        at.x = text.x - std::max(0., advance - (text.w - 2.));
        return true;
    }
};

ExRect WgtUserEdit::NameField::textCursorRect() const
{
    const auto* const window = getWindow();
    if (!window || !window->canvas || !window->canvas->isReady()) return ExRect(0);
    ExRect result(0);
#if CONF_CAIRO
    if (!window->canvas->prepare<AppGl>()) return result;
    AppGl& gl = window->canvas->gc<AppGl>();
    if (!gl.saveDraw()) return result;
    cairo_identity_matrix(gl);
#else
    if (!window->canvas->isReady()) return result;
    ExglCtx& gl = window->canvas->gc();
    if (!gl.saveDraw()) return result;
    gl.identityMatrix();
#endif
    gl.clip(nullptr);
    try {
        const auto text = nameTextRect(getRect());
        NameLayout layout;
        if (layout.shape(gl, editor, text)) {
            result.set(static_cast<int32>(layout.at.x + layout.advance), static_cast<int32>(text.y + 4.),
                       2, static_cast<int32>(text.h - 8.));
        }
    } catch (...) {
        gl.restoreDraw();
        throw;
    }
    gl.restoreDraw();
    return result;
}

bool WgtUserEdit::NameField::textInput(const ExTextInput& input)
{
    if (!editor.local_input && input.type != ExTextInput::Cancel && !editor.commitComposition()) {
        return false;
    }
    if (input.type == ExTextInput::Preedit) {
        if (!exValidUtf8(input.text)) return false;
        preview = input.text;
        preview_cursor = std::min(input.cursor, preview.size());
    } else {
        if (input.type == ExTextInput::Cancel && !editor.local_input && !editor.hangul.preedit().empty()) {
            return true; // A native focus change does not discard a touch-keyboard stroke.
        }
        preview.clear();
        preview_cursor = 0;
        if (input.type == ExTextInput::Commit && !input.text.empty()) {
            auto next = editor.draft_name;
            next.insert(editor.cursor, input.text);
            if (userNameFromUtf8(next).empty()) {
                editor.updateName();
                return false;
            }
            editor.cursor += input.text.size();
            editor.draft_name = std::move(next);
        }
    }
    editor.updateName();
    return true;
}

/**
 * @brief 이름 필드에 편집 중인 이름과 입력 커서를 그린다.
 *
 * 조합 중인 글자를 커서 위치에 삽입해 미리 보여 주고 밑줄을 긋는다. 커서가 필드 안에 보이도록 가로 스크롤을 계산한다.
 * @param canvas 그리기 대상 캔버스.
 * @param widget 이름 입력 필드.
 * @param damage 이번 그리기에 적용할 갱신 영역.
 */
void WgtUserEdit::onDrawName(ExCanvas* canvas, const ExWgtRes* widget, const ExRegion* damage)
{
#if CONF_CAIRO
    if (!canvas->prepare<AppGl>()) return;
    AppGl& gl = canvas->gc<AppGl>();
    if (!gl.saveDraw()) return;
    cairo_identity_matrix(gl);
#else
    if (!canvas->isReady()) return;
    ExglCtx& gl = canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
#endif
    gl.clip(damage);
    try {
        const ExglRect box(widget->calcRect());
        const bool focused = (widget->getFlags(Ex_Focused) != 0U);
        drawPane(gl, box, 5., res.c.bg, focused ? res.c.accent : res.c.line);
        drawText(gl, res.s.user_display_name, ExglRect(box.x + 10., box.y + 3., box.w - 20., 16.),
                 12., res.c.fg_dim, ExglText::Left | ExglText::VCenter);

        const ExglRect text(nameTextRect(widget->calcRect()));
#if CONF_CAIRO
        cairo_rectangle(gl, text.x, text.y, text.w, text.h);
        cairo_clip(gl);
#else
        gl.rectangle(text.x, text.y, text.w, text.h);
        gl.clip();
#endif
        const auto& preview = name_field.preview;
        NameLayout layout;
        if (!layout.shape(gl, *this, text)) return gl.restoreDraw();
        const auto& at = layout.at;
        const auto& foreground = res.c.fg;
#if CONF_CAIRO
        cairo_set_source_rgba(gl, foreground.r, foreground.g, foreground.b, foreground.a);
#else
        gl.setSourceRgba(foreground.r, foreground.g, foreground.b, foreground.a);
#endif
        layout.line->draw(gl.gc(), at.x, at.y);
        if (!preview.empty()) {
            const double start = layout.line->xAt(cursor);
            const double end = layout.line->xAfter(cursor + preview.size());
#if CONF_CAIRO
            cairo_set_source_rgba(gl, res.c.accent.r, res.c.accent.g, res.c.accent.b, res.c.accent.a);
            cairo_rectangle(gl, at.x + start, text.y + text.h - 2., end - start, 1.);
            cairo_fill(gl);
#else
            gl.fill_rect_rgba(at.x + start, text.y + text.h - 2., end - start, 1., res.c.accent);
#endif
        }
        if (focused) {
#if CONF_CAIRO
            cairo_set_source_rgba(gl, res.c.accent.r, res.c.accent.g, res.c.accent.b, res.c.accent.a);
            cairo_rectangle(gl, at.x + layout.advance, text.y + 4., 1.5, text.h - 8.);
            cairo_fill(gl);
#else
            gl.fill_rect_rgba(at.x + layout.advance, text.y + 4., 1.5, text.h - 8., res.c.accent);
#endif
        }
    } catch (...) {
        gl.restoreDraw();
        throw;
    }
    gl.restoreDraw();
}

/**
 * @brief 현재 입력 모드에 맞춰 화면 키패드와 편집 필드를 배치한다.
 *
 * 일반 키패드와 천지인 키패드의 행별 키 수를 각각 사용한다. 역할 버튼과 편집 동작은 패널 가장자리에 맞춘다.
 * @param widget 배치 콜백을 호출한 편집 팝업 위젯.
 * @param info 완료 시 Ex_LayoutDone을 기록할 콜백 정보.
 * @return Ex_Continue.
 */
uint32 WgtUserEdit::onLayout(ExWidget* /*widget*/, ExCbInfo* info)
{
    const ExRect dialog(drag.layout(area.u.sz, 600, 336, 12));
    const int32 left = dialog.x + margin;
    const int32 right = dialog.right() - margin;
    const int32 width = right - left;
    ExRect rect;
    (void)role_button.layout(rect.set(right - 148, dialog.y + 12, 148, 32));
    (void)name_field.layout(rect.set(left, dialog.y + 54, width, 46));

    const int32 y = layoutKeys(dialog);
    constexpr int32 modifier_w = 110;
    ExHBoxLayout modifiers;
    modifiers.setSpacing(gap);
    modifiers.addWidget(&shift_button, 0, modifier_w);
    modifiers.addWidget(&space_button);
    modifiers.addWidget(&backspace_button, 0, modifier_w);
    modifiers.apply({left, y, width, key_h});

    const int32 action_y = dialog.bottom() - 44;
    constexpr int32 mode_w = 82;
    for (int32 i = 0; i < 3; ++i) {
        (void)mode_buttons[i].layout(rect.set(left + i * (mode_w + gap), action_y, mode_w, 32));
    }
    (void)save_button.layout(rect.set(right - 218, action_y, 106, 32));
    (void)cancel_button.layout(rect.set(right - 106, action_y, 106, 32));
    info->subtype = Ex_LayoutDone;
    return Ex_Continue;
}

int32 WgtUserEdit::layoutKeys(const ExRect& dialog)
{
    const int32 left = dialog.x + margin;
    const int32 width = dialog.w - 2 * margin;
    ExRect rect;
    int32 y = dialog.y + 110;
    std::size_t index = 0;
    static constexpr int32 qwerty_counts[] = { 10, 10, 9, 7 };
    static constexpr int32 cheonjiin_counts[] = { 3, 3, 3, 1 };
    const auto& row_counts = mode == InputMode::Cheonjiin ? cheonjiin_counts : qwerty_counts;
    const int32 columns = row_counts[0];
    const int32 key_w = (width - (columns - 1) * gap) / columns;
    for (const int32 length : row_counts) {
        int32 x = left + (width - (length * key_w + (length - 1) * gap)) / 2;
        for (int32 column = 0; column < length; ++column) {
            (void)keys[index++].layout(rect.set(x, y, key_w, key_h));
            x += key_w + gap;
        }
        y += key_h + gap;
    }
    return y;
}

/**
 * @brief 이름 입력 상태에 따라 저장 버튼과 표시를 갱신한다.
 *
 * 확정 문자열과 조합 미리보기의 길이를 합산하고, 공백 이외의 글자나 조합 중인 글자가 있는지 검사한다.
 */
void WgtUserEdit::updateName()
{
    if (cursor && cursor < draft_name.size()) {
        cursor = exNextGrapheme(draft_name, cursor - 1); // Edits can join adjacent jamo.
    }
    const auto& preview = name_field.preview;
    const bool valid = (draft_name.find_first_not_of(' ') != std::string::npos || !preview.empty()) &&
                       !userNameFromUtf8(draft_name + preview).empty();
    if (valid != save_button.isEnabled()) {
        save_button.setEnabled(valid);
    }
    (void)name_field.damage();
}

/**
 * @brief 한글 조합기의 다음 상태와 완료 문자열을 적용한다.
 *
 * 이름 길이 상한을 지키면서 완료된 글자를 커서에 삽입한다. 성공하면 다음 조합 상태를 이동해 보관하고 화면을 갱신한다.
 * @param[in,out] next 적용할 다음 조합 상태. 성공하면 내부 상태로 이동된다.
 * @param committed 현재 조합 처리에서 확정된 UTF-32 문자열.
 * @return 변경을 적용했으면 true, 이름 길이 상한에 걸리면 false.
 */
bool WgtUserEdit::applyComposition(ExHangulInput& next, const std::u32string& committed)
{
    const size_t length = userNameFromUtf8(draft_name).size() + committed.size();
    if (length + next.preedit().size() > UserProfile::name_length) return false;
    local_input = true;
    const bool applied = next.dispatch(name_field, committed);
    local_input = false;
    if (applied) hangul = std::move(next);
    return applied;
}

/**
 * @brief 현재 한글 조합을 확정하고 천지인 연속 입력을 끊는다.
 *
 * 조합 상태의 사본을 먼저 확정한다. 길이 검사에 통과한 결과만 이름과 조합 상태에 반영한다.
 * @return 조합할 글자가 없거나 확정을 적용했으면 true, 이름 길이 상한에 걸리면 false.
 */
bool WgtUserEdit::commitComposition()
{
    last_cheonjiin_key = -1;
    if (hangul.preedit().empty()) {
        return true;
    }
    ExHangulInput next = hangul;
    const std::u32string committed = next.commit();
    return applyComposition(next, committed);
}

/**
 * @brief 숫자 키를 천지인 배열에 대응해 조합한다.
 *
 * 같은 자음 키를 750ms 안에 다시 누르면 다음 자음을 선택한다. 결과를 적용했을 때만 반복 판단용 키와 시각을 저장한다.
 * @param digit 천지인 키에 대응하는 U'0'부터 U'9'까지의 문자.
 */
void WgtUserEdit::inputCheonjiin(const char32_t digit)
{
    const int index = digit == U'0' ? 9 : static_cast<int>(digit - U'1');
    const auto key = cheonjiin_keys[index].key;
    const uint64 now = ExGetTickCount();
    const bool cycle = index >= 3 && index == last_cheonjiin_key &&
                       now - last_cheonjiin_tick <= cheonjiin_tap_window;
    ExHangulInput next = hangul;
    const std::u32string committed = next.inputCheonjiin(key, cycle);
    if (applyComposition(next, committed)) {
        last_cheonjiin_key = index;
        last_cheonjiin_tick = now;
    }
}

/**
 * @brief 현재 입력 모드의 규칙으로 문자를 입력한다.
 *
 * 천지인에서는 숫자 키를 조합기로 보낸다. 두벌식에서는 영문 키를 자모로 바꾸고, 직접 입력 문자는 검증 후 이름에 삽입한다.
 * @param ch 화면 키 또는 키보드에서 입력한 유니코드 문자.
 */
void WgtUserEdit::inputCharacter(const char32_t ch)
{
    if ((mode == InputMode::Cheonjiin) && (ch >= U'0') && (ch <= U'9')) {
        inputCheonjiin(ch);
    } else if (mode == InputMode::Dubeolsik) {
        if (const char32_t jamo = ExHangulInput::dubeolsikJamo(ch)) {
            ExHangulInput next = hangul;
            const std::u32string committed = next.inputJamo(jamo);
            (void)applyComposition(next, committed);
        } else {
            insertChar(ch);
        }
    } else {
        insertChar(ch);
    }
}

/**
 * @brief 허용되는 문자를 이름 초안의 커서 위치에 넣는다.
 *
 * 남아 있는 조합을 먼저 확정하고 이름에 빈자리가 있을 때 문자를 삽입한 뒤 커서를 한 칸 옮긴다.
 * @param ch 직접 삽입할 유니코드 문자.
 */
void WgtUserEdit::insertChar(const char32_t ch)
{
    if (isUserNameCharacter(ch)) {
        (void)name_field.textInput({ExTextInput::Commit, userNameToUtf8({&ch, 1})});
    }
}

/**
 * @brief 커서 앞의 글자 또는 조합 단계를 한 번 지운다.
 *
 * 천지인 반복 키를 초기화하고 조합 중인 요소를 먼저 지운다. 조합할 요소가 없으면 확정 문자열에서 커서 앞 문자를 삭제한다.
 */
void WgtUserEdit::backspace()
{
    last_cheonjiin_key = -1;
    if (hangul.backspace()) {
        local_input = true;
        (void)hangul.dispatch(name_field);
        local_input = false;
    } else if (cursor != 0) {
        const size_t start = exPrevGrapheme(draft_name, cursor);
        draft_name.erase(start, cursor - start);
        cursor = start;
        updateName();
    }
}

/**
 * @brief 편집본의 사용자 역할을 전환한다.
 *
 * 운영자와 관찰자를 번갈아 선택하고 현재 언어의 역할 버튼 문구를 갱신한다.
 */
void WgtUserEdit::toggleRole()
{
    draft_role = (draft_role == UserProfile::Role::Operator)
                 ? UserProfile::Role::Observer : UserProfile::Role::Operator;
    updateRoleLabel();
}

/**
 * @brief 편집본의 역할을 현재 언어의 버튼 문구로 표시한다.
 *
 * 선택한 역할의 문자열을 역할 표시 형식에 넣고 버튼에 복사한다.
 */
void WgtUserEdit::updateRoleLabel()
{
    const char* const role = draft_role == UserProfile::Role::Operator ? res.s.role_operator : res.s.role_observer;
    char label[64];
    (void)std::snprintf(label, sizeof(label), res.s.user_role_fmt, role);
    role_button.setText(label);
}

/**
 * @brief 한글 조합을 마친 뒤 입력 모드를 바꾼다.
 *
 * 선택 버튼 표시와 화면 키의 가시성을 바꾸고 Shift를 초기화한다. 변경한 키패드의 배치를 다시 계산한다.
 * @param inputMode 선택할 영문, 두벌식 또는 천지인 입력 모드.
 */
void WgtUserEdit::setMode(const InputMode inputMode)
{
    if (!commitComposition()) {
        return;
    }
    const bool changeLayout = (mode == InputMode::Cheonjiin) != (inputMode == InputMode::Cheonjiin);
    mode = inputMode;
    for (int32 i = 0; i < 3; ++i) {
        const bool selected = i == static_cast<int32>(mode);
        if ((mode_buttons[i].getFlags(Ex_Set) != 0U) != selected) {
            (void)mode_buttons[i].setFlags(Ex_Set, selected ? Ex_BitTrue : Ex_BitFalse);
            (void)mode_buttons[i].damage();
        }
    }
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); ++i) {
        keys[i].setVisible(mode != InputMode::Cheonjiin || i < cheonjiin_count);
    }
    setShift(false);
    // Both keypads have four rows. The modifier and action buttons stay put.
    if (changeLayout && isFlagVisible()) {
        (void)layoutKeys(drag.rect());
    }
}

/**
 * @brief 활성화된 버튼에 대응하는 입력 모드를 찾는다.
 *
 * 버튼 배열의 인덱스로 모드를 선택하고 모드 전환을 요청한다.
 * @param button 처리할 위젯. nullptr도 받을 수 있다.
 * @return 입력 모드 버튼에 해당하면 true, 다른 위젯이면 false.
 */
bool WgtUserEdit::setModeFromButton(const ExWidget* const button)
{
    for (int32 i = 0; i < 3; ++i) {
        if (button == &mode_buttons[i]) {
            setMode(static_cast<InputMode>(i));
            return true;
        }
    }
    return false;
}

/**
 * @brief Shift 상태와 화면 키패드의 표시를 갱신한다.
 *
 * 영문과 두벌식에서는 대소문자 상태에 따라 키 표시를 바꾼다. 천지인에서는 전용 자모 표시와 확정 버튼을 사용한다.
 * @param upper Shift를 적용할지 여부.
 */
void WgtUserEdit::setShift(const bool upper)
{
    shifted = upper;
    (void)shift_button.setFlags(Ex_Set, upper ? Ex_BitTrue : Ex_BitFalse);
    if (mode == InputMode::Cheonjiin) {
        shift_button.setText(res.s.input_commit);
        for (size_t i = 0; i < cheonjiin_count; ++i) {
            keys[i].setText(cheonjiin_keys[i].label);
        }
        return;
    }
    shift_button.setText(upper ? res.s.input_shift_on : res.s.input_shift);
    for (WgtButton& key : keys) {
        const char lower = static_cast<char>(key.id);
        const char32_t ch = upper && lower >= 'a' && lower <= 'z' ? lower - 'a' + 'A' : lower;
        const char32_t jamo = mode == InputMode::Dubeolsik ? ExHangulInput::dubeolsikJamo(ch) : 0;
        const char32_t label = jamo != 0 ? jamo : ch;
        key.setText(userNameToUtf8(std::u32string_view(&label, 1)).c_str());
    }
}

/**
 * @brief 유효한 이름과 조합을 확인하고 저장 응답으로 모달을 해제한다.
 *
 * 저장 버튼이 활성이고 남은 조합을 확정할 수 있을 때 이 위젯을 성공 결과로 전달한다.
 */
void WgtUserEdit::save()
{
    if (save_button.isEnabled() && commitComposition() && name_field.preview.empty() &&
        draft_name.find_first_not_of(' ') != std::string::npos) {
        accept();
    }
}

/**
 * @brief 이름 필드에 포커스를 주고 클릭 위치의 문자 경계로 커서를 옮긴다.
 *
 * 조합을 먼저 확정하고 텍스트 스크롤을 보정한다. 글자별 누적 전진량의 중간점을 기준으로 가장 가까운 경계를 선택한다.
 * @param x 윈도우 기준 포인터의 가로 좌표.
 */
void WgtUserEdit::focusNameAt(const int32 x)
{
    ExWindow* const window = getWindow();
    (void)window->giveFocus(&name_field);
    if (!commitComposition() || !name_field.preview.empty() ||
        (window->canvas == nullptr) || (!window->canvas->isReady())) {
        return;
    }
#if CONF_CAIRO
    if (!window->canvas->prepare<AppGl>()) return;
    AppGl& gl = window->canvas->gc<AppGl>();
    if (!gl.saveDraw()) return;
    cairo_identity_matrix(gl);
#else
    if (!window->canvas->isReady()) return;
    ExglCtx& gl = window->canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
#endif
    gl.clip(nullptr);
    try {
        NameLayout layout;
        if (layout.shape(gl, *this, nameTextRect(name_field.getRect()))) {
            cursor = layout.line->byteAt(x - layout.at.x);
        }
    } catch (...) {
        gl.restoreDraw();
        throw;
    }
    gl.restoreDraw();
    (void)name_field.damage();
}

/**
 * @brief 필드와 화면 키의 활성화를 편집 동작으로 처리한다.
 *
 * 이름 필드는 포인터 좌표로 커서를 정한다. 역할과 모드, 저장, 취소 버튼은 해당 동작을 실행하고 화면 키는 이름 필드에 입력한다.
 * @param widget 활성화된 필드 또는 버튼.
 * @param info 입력 단계와 포인터 메시지를 담은 콜백 정보.
 * @return 활성화 동작을 처리하면 Ex_Break, 그 외 단계나 종료 중에는 Ex_Continue.
 */
uint32 WgtUserEdit::onActivate(ExWidget* widget, ExCbInfo* info)
{
    LogViewCallback("WgtUserEdit::onActivate", widget, *info);
    if ((info->type != Ex_CbActivate) || !isActive()) {
        return Ex_Continue;
    }
    ExWindow* const window = getWindow();
    if (widget == &name_field) {
        focusNameAt(info->exmsg->pt.x);
    } else if (widget == &role_button) {
        (void)window->giveFocus(&role_button);
        toggleRole();
    } else if (widget == &save_button) {
        save();
    } else if (widget == &cancel_button) {
        reject();
    } else if (setModeFromButton(widget)) {
        (void)window->giveFocus(&name_field);
    } else {
        (void)window->giveFocus(&name_field);
        if (widget == &shift_button) {
            if (mode == InputMode::Cheonjiin) {
                (void)commitComposition();
            } else {
                setShift(!shifted);
            }
        } else if (widget == &backspace_button) {
            backspace();
        } else if (widget == &space_button) {
            insertChar(U' ');
        } else {
            const char32_t lower = static_cast<char32_t>(widget->id);
            inputCharacter(shifted && (lower >= U'a') && (lower <= U'z') ? lower - U'a' + U'A' : lower);
        }
    }
    return Ex_Break;
}

/**
 * @brief 편집 필드와 기능 버튼 사이의 포커스를 순환한다.
 *
 * 정해진 순서대로 후보를 탐색하고 저장 버튼이 비활성이면 다음 후보로 넘어간다.
 * @param reverse 역순으로 이동할 때 true.
 */
void WgtUserEdit::moveFocus(const bool reverse)
{
    ExFocusScope(*this).move(reverse ? -1 : 1,
                             { &name_field, &role_button, &save_button, &cancel_button,
                               &mode_buttons[0], &mode_buttons[1], &mode_buttons[2] });
}

/**
 * @brief 모달의 키보드 탐색과 이름 편집 키를 처리한다.
 *
 * Esc는 취소하고 Tab은 포커스를 옮기며 F6은 입력 모드를 순환한다. 이름 필드에 포커스가 있으면 문자 삭제와 커서 이동도 처리한다.
 * @param message 윈도우 필터에서 전달한 키 메시지.
 * @param shift Shift 키를 누른 상태.
 * @return Ex_Break를 반환해 키를 모달 내부에서 소비한다.
 */
uint32 WgtUserEdit::onKeyDown(ExMsg& message, const bool shift)
{
    LogViewEvent("WgtUserEdit::onKeyDown", this, message.message, message.wParam, message.lParam);
    ExWindow* const window = getWindow();
    if ((window == nullptr) || !isActive()) {
        return Ex_Break;
    }
    const uint32 key = message.wParam;
    if (!name_field.preview.empty() && hangul.preedit().empty() && key != VK_TAB) {
        if (key == VK_ESCAPE) (void)name_field.textInput({ExTextInput::Cancel, {}});
        return Ex_Break;
    }
    if (key == VK_TAB) {
        moveFocus(shift);
    } else if (key == VK_F6) {
        setMode(static_cast<InputMode>((static_cast<int>(mode) + 1) % 3));
        (void)window->giveFocus(&name_field);
    } else if (key == VK_ESCAPE || window->getFocused() != &name_field) {
        return ExDialog::onKeyDown(message, shift);
    } else {
        switch (key) {
            case VK_RETURN:
                save();
                break;
            case VK_BACK:
                backspace();
                break;
            case VK_DELETE:
                if (commitComposition()) {
                    draft_name.erase(cursor, exNextGrapheme(draft_name, cursor) - cursor);
                    updateName();
                }
                break;
            case VK_LEFT:
                if (commitComposition() && (cursor != 0)) {
                    cursor = exPrevGrapheme(draft_name, cursor);
                }
                (void)name_field.damage();
                break;
            case VK_RIGHT:
                if (commitComposition()) {
                    cursor = exNextGrapheme(draft_name, cursor);
                }
                (void)name_field.damage();
                break;
            case VK_HOME:
                if (commitComposition()) {
                    cursor = 0;
                }
                (void)name_field.damage();
                break;
            case VK_END:
                if (commitComposition()) {
                    cursor = draft_name.size();
                }
                (void)name_field.damage();
                break;
            default:
                break;
        }
    }
    return Ex_Break;
}

/**
 * @brief 이름 필드의 문자 메시지를 선택된 입력 모드에 전달한다.
 *
 * 이름 필드에 포커스가 있고 입력을 받을 수 있는 동안 허용된 문자를 처리한다.
 * @param ch 윈도우 필터에서 전달한 유니코드 코드 포인트.
 * @return Ex_Break를 반환해 문자 메시지를 모달 내부에서 소비한다.
 */
uint32 WgtUserEdit::onChar(const uint32 ch)
{
    LogViewEvent("WgtUserEdit::onChar", this, WM_CHAR, ch);
    ExWindow* const window = getWindow();
    if ((window != nullptr) && (window->getFocused() == &name_field) &&
        isActive() && isUserNameCharacter(ch)) {
        inputCharacter(static_cast<char32_t>(ch));
    }
    return Ex_Break;
}

/**
 * @brief 숨겨진 사용자 편집기와 화면 키패드를 구성한다.
 *
 * 이름 필드, 모드와 역할 버튼, 화면 키를 만들고 그리기와 배치, 활성화, 제목 드래그 콜백을 연결한다.
 * @param parent 편집기를 소유할 부모 위젯.
 */
bool WgtUserEdit::init(ExWidget* parent)
{
    if (initDialog(parent, "WgtUserEdit") != 0U) return false;
    drawFunc = ExDrawFunc(this, &WgtUserEdit::onDraw);
    if (!tryAddListenerCopy(gWatchGui.cbpool,
            ExCallback(this, &WgtUserEdit::onLayout), Ex_CbLayout)) return false;
    if (!drag.init(*this)) return false;

    (void)name_field.init(this, "user_name", nullptr);
    name_field.line = std::make_unique<AppTextCache>();
    (void)name_field.setFlags(Ex_Selectable | Ex_FocusRender);
    name_field.drawFunc = ExDrawFunc(this, &WgtUserEdit::onDrawName);
    const ExCallback activate(this, &WgtUserEdit::onActivate);
    if (!name_field.tryAddListenerCopy(gWatchGui.cbpool, activate, Ex_CbActivate)) return false;

    (void)role_button.init(this, "user_role", "", 0);
    (void)save_button.init(this, "user_save", "", 0);
    (void)cancel_button.init(this, "user_cancel", "", 0);
    (void)shift_button.init(this, "user_key_shift", "", 0);
    (void)space_button.init(this, "user_key_space", "", 0);
    (void)backspace_button.init(this, "user_key_backspace", "", 0);
    for (WgtButton* button : { &role_button, &save_button, &cancel_button,
                              &shift_button, &space_button, &backspace_button }) {
        if (!button->tryAddListenerCopy(gWatchGui.cbpool, activate, Ex_CbActivate)) return false;
    }
    for (int32 i = 0; i < 3; ++i) {
        (void)mode_buttons[i].init(this, input_mode_names[i], "", i);
        if (!mode_buttons[i].tryAddListenerCopy(gWatchGui.cbpool, activate, Ex_CbActivate)) return false;
    }

    std::size_t index = 0;
    for (const char* row : key_rows) {
        for (const char* ch = row; *ch != '\0'; ++ch) {
            char name[16];
            (void)std::snprintf(name, sizeof(name), "user_key_%c", *ch);
            const char label[2] = { *ch, '\0' };
            WgtButton& key = keys[index++];
            (void)key.init(this, name, label, *ch);
            if (!key.tryAddListenerCopy(gWatchGui.cbpool, activate, Ex_CbActivate)) return false;
        }
    }
    return true;
}

/**
 * @brief 프로필 이름과 역할의 편집 결과를 저장할 때만 반영한다.
 *
 * 현재 값을 초안으로 복사하고 영문 모드에서 이름에 포커스를 둔다. 저장하면 이름의 양쪽 공백을 제거해 UTF-8로 기록하고 모달 종료 후 이전 포커스를 복원한다.
 * @param[in,out] profile 초기 사용자 프로필이며 저장을 선택하면 편집 결과로 갱신된다.
 * @return 저장을 선택하면 true, 취소 또는 모달을 열 수 없는 경우 false.
 */
bool WgtUserEdit::askModal(UserProfile& profile)
{
    ExWindow* const window = getWindow();
    if ((window == nullptr) || isFlagVisible()) {
        return false;
    }

    draft_name = userNameToUtf8(userNameFromUtf8(profile.name));
    name_field.preview.clear();
    name_field.preview_cursor = 0;
    hangul.reset();
    cursor = draft_name.size();
    draft_role = profile.role;
    updateRoleLabel();
    save_button.setText(res.s.action_save);
    cancel_button.setText(res.s.action_cancel);
    space_button.setText(res.s.input_space);
    backspace_button.setText(res.s.input_backspace);
    mode_buttons[static_cast<int32>(InputMode::English)].setText(res.s.language_english);
    mode_buttons[static_cast<int32>(InputMode::Dubeolsik)].setText(res.s.input_dubeolsik);
    mode_buttons[static_cast<int32>(InputMode::Cheonjiin)].setText(res.s.input_cheonjiin);
    setMode(InputMode::English);
    updateName();

    drag.reset();
    const bool accepted = exec(gWatchGui, &name_field);
    if (accepted) {
        const std::size_t first = draft_name.find_first_not_of(' ');
        const std::size_t last = draft_name.find_last_not_of(' ');
        const std::size_t length = last - first + 1;
        const std::string bytes = draft_name.substr(first, length);
        std::copy(bytes.begin(), bytes.end(), profile.name);
        profile.name[bytes.size()] = '\0';
        profile.role = draft_role;
    }

    return accepted;
}

} // namespace demo2
