/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "../../../appcommon/appgl.h"
#include "../osal/osal.h"
#include "drawing.h"
#include <extextlayout.h>

#include <algorithm>
#include <cmath>
#ifndef EXTK_USE_HARFBUZZ
#ifdef _MSC_VER
#define EXTK_USE_HARFBUZZ 0
#else
#define EXTK_USE_HARFBUZZ 1
#endif
#endif
#if EXTK_USE_HARFBUZZ
#include <cairo-ft.h>
#if __has_include(<hb-ft.h>)
#include <hb-ft.h>
#else
#include <harfbuzz/hb-ft.h>
#endif
#include <unicode/utf8.h>
#endif

namespace demo2 {
#if EXTK_USE_HARFBUZZ
// Keep combining sequences together, including when switching between
// Latin and Hangul. HarfBuzz guesses one script per buffer.
size_t runEnd(std::string_view text, const std::vector<size_t>& offsets, size_t start) noexcept {
    hb_script_t script = HB_SCRIPT_UNKNOWN;
    size_t end = start;
    while (end + 1 < offsets.size() && text[offsets[end]] != '\t') {
        size_t pos = offsets[end];
        UChar32 cp;
        U8_NEXT_UNSAFE(text.data(), pos, cp); // validated before segmentation
        const auto next = hb_unicode_script(hb_unicode_funcs_get_default(), cp);
        if (next != HB_SCRIPT_COMMON && next != HB_SCRIPT_INHERITED && next != HB_SCRIPT_UNKNOWN) {
            if (script != HB_SCRIPT_UNKNOWN && script != next) break;
            script = next;
        }
        ++end;
    }
    return end;
}
#endif


// Cairo handles non-FreeType fonts and all fonts without HarfBuzz.
// Compose for display only, keeping offsets in the original string.
bool AppTextLayout::shapeNative(cairo_scaled_font_t* font, std::string_view text, float64 tabWidth, float64 cellWidth) {
    AppGl::TextExtents ext{};
    if (tabWidth <= 0.) {
        cairo_scaled_font_text_extents(font, " ", &ext);
        tabWidth = std::max(1., 4. * ext.x_advance);
    }
    float64 x = 0.;
    positions.push_back(x);
    for (size_t i = 1; i < offsets.size(); ++i) {
        const auto cluster = text.substr(offsets[i - 1], offsets[i] - offsets[i - 1]);
        if (cluster == "\t") {
            x = (std::floor(x / tabWidth) + 1.) * tabWidth;
        } else {
            std::string nfc;
            if (cluster.size() == 1) nfc.assign(cluster);
            else if (!exNormalizeNfc(cluster, nfc)) return false;
            cairo_glyph_t single;
            cairo_glyph_t* data = &single;
            int32 count = 1;
            const auto status = cairo_scaled_font_text_to_glyphs(font, x, 0., nfc.c_str(), -1, &data, &count, nullptr, nullptr, nullptr);
            std::unique_ptr<cairo_glyph_t, decltype(&cairo_glyph_free)> owner(data == &single ? nullptr : data, cairo_glyph_free);
            if (status != CAIRO_STATUS_SUCCESS) return false;
            if (count) glyphs.insert(glyphs.end(), data, data + count);
            if (cellWidth <= 0.) cairo_scaled_font_glyph_extents(font, data, count, &ext);
            x += cellWidth > 0. ? cellWidth * exGraphemeCells(cluster) : ext.x_advance;
        }
        positions.push_back(x);
    }
    return true;
}

bool AppTextLayout::shape(AppGl::Context* cr, std::string_view text, float64 tabWidth, float64 cellWidth) {
    glyphs.clear();
    positions.clear();
    offsets = exGraphemeBoundaries(text);
    if (offsets.empty() || !cr || cairo_status(cr) != CAIRO_STATUS_SUCCESS) return false;
    if (text.empty()) return true;

    auto* scaled = cairo_get_scaled_font(cr);
    if (tabWidth <= 0. && cellWidth > 0.) tabWidth = 4. * cellWidth;
    const auto native = [&]() {
        if (shapeNative(scaled, text, tabWidth, cellWidth)) return true;
        positions.clear();
        glyphs.clear();
        return false;
    };
#if EXTK_USE_HARFBUZZ
    if (cairo_scaled_font_get_type(scaled) != CAIRO_FONT_TYPE_FT) return native();
    cairo_matrix_t matrix;
    cairo_get_font_matrix(cr, &matrix);

    // Cairo owns the FT_Face. Finish all HarfBuzz operations and release
    // the font before unlocking it or making any further Cairo calls.
    const auto unlock = [scaled](FT_Face) { cairo_ft_scaled_font_unlock_face(scaled); };
    std::unique_ptr<FT_FaceRec_, decltype(unlock)> face(cairo_ft_scaled_font_lock_face(scaled), unlock);
    if (!face) return false;
    std::unique_ptr<hb_font_t, decltype(&hb_font_destroy)> font(
        hb_ft_font_create_referenced(face.get()), hb_font_destroy);
    std::unique_ptr<hb_buffer_t, decltype(&hb_buffer_destroy)> buffer(hb_buffer_create(), hb_buffer_destroy);
    int sx, sy;
    hb_font_get_scale(font.get(), &sx, &sy);
    if (!sx || !sy) return false;
    const float64 dx = matrix.xx / sx;
    const float64 dy = matrix.yy / sy;
    if (tabWidth <= 0. && text.find('\t') != std::string_view::npos) {
        hb_codepoint_t space;
        tabWidth = hb_font_get_nominal_glyph(font.get(), ' ', &space) ?
                   4. * dx * hb_font_get_glyph_h_advance(font.get(), space) : 2. * matrix.xx;
        tabWidth = std::max(1., tabWidth);
    }

    positions.resize(offsets.size());
    float64 x = 0.;
    size_t placed = 0;
    // A ligature may cover several graphemes. Keep an editable position
    // for each one, but never introduce a stop inside a grapheme.
    const auto place = [&](size_t byte) {
        size_t end = placed;
        while (end + 1 < offsets.size() && offsets[end + 1] <= byte) ++end;
        if (end == placed) return;
        if (cellWidth > 0. && text[offsets[placed]] != '\t') {
            x = positions[placed];
            for (size_t i = placed; i < end; ++i) {
                x += cellWidth * exGraphemeCells(text.substr(offsets[i], offsets[i + 1] - offsets[i]));
                positions[i + 1] = x;
            }
        } else {
            const float64 step = (x - positions[placed]) / (end - placed);
            for (size_t i = placed + 1; i < end; ++i) positions[i] = positions[placed] + step * (i - placed);
        }
        positions[end] = x;
        placed = end;
    };

    for (size_t start = 0; start + 1 < offsets.size();) {
        if (text[offsets[start]] == '\t') {
            x = (std::floor(x / tabWidth) + 1.) * tabWidth;
            place(offsets[++start]);
            continue;
        }
        const size_t end = runEnd(text, offsets, start);
        hb_buffer_reset(buffer.get());
        hb_buffer_add_utf8(buffer.get(), text.data(), static_cast<int>(text.size()),
                           static_cast<unsigned>(offsets[start]), static_cast<int>(offsets[end] - offsets[start]));
        hb_buffer_set_direction(buffer.get(), HB_DIRECTION_LTR);
        hb_buffer_guess_segment_properties(buffer.get());
        static const hb_feature_t grid[] = {
            {HB_TAG('k','e','r','n'), 0, 0, UINT_MAX},
            {HB_TAG('l','i','g','a'), 0, 0, UINT_MAX},
            {HB_TAG('c','l','i','g'), 0, 0, UINT_MAX},
        };
        hb_shape(font.get(), buffer.get(), grid, cellWidth > 0. ? 3U : 0U);
        if (!hb_buffer_allocation_successful(buffer.get())) {
            positions.clear();
            glyphs.clear();
            return false;
        }
        unsigned count;
        const auto* info = hb_buffer_get_glyph_infos(buffer.get(), &count);
        const auto* pos = hb_buffer_get_glyph_positions(buffer.get(), nullptr);
        for (unsigned i = 0; i < count; ++i) {
            place(info[i].cluster);
            glyphs.push_back({info[i].codepoint, x + pos[i].x_offset * dx, -pos[i].y_offset * dy});
            x += pos[i].x_advance * dx;
        }
        place(offsets[end]);
        start = end;
    }
    return true;
#else
    return native();
#endif
}


float64 AppTextLayout::xAt(size_t byte) const noexcept {
    if (positions.empty()) return 0.;
    const auto next = std::upper_bound(offsets.begin(), offsets.end(), byte);
    return positions[static_cast<size_t>(next - offsets.begin() - 1)];
}

size_t AppTextLayout::byteAt(float64 x) const noexcept {
    if (positions.empty() || x <= 0.) return 0;
    const auto next = std::lower_bound(positions.begin(), positions.end(), x);
    if (next == positions.end()) return offsets.back();
    const size_t i = static_cast<size_t>(next - positions.begin());
    return offsets[i && x - positions[i - 1] < positions[i] - x ? i - 1 : i];
}

Exgl::Point AppTextLayout::align(AppGl::Context* cr, const Exgl::Rect& rc, uint32 flags) const {
    AppGl::FontExtents fe{};
    AppGl::TextExtents te{};
    cairo_font_extents(cr, &fe);
    if (!glyphs.empty()) cairo_glyph_extents(cr, glyphs.data(), static_cast<int32>(glyphs.size()), &te);
    return AppGl::text_align(fe, te, rc, flags);
}

void AppTextLayout::draw(AppGl::Context* cr, float64 x, float64 baseline) const {
    if (glyphs.empty()) return;
    cairo_save(cr);
    cairo_translate(cr, x, baseline);
    cairo_show_glyphs(cr, glyphs.data(), static_cast<int32>(glyphs.size()));
    cairo_restore(cr);
}


/**
 * @brief 위젯의 플래그를 공용 그리기 상태로 변환한다.
 *
 * 여러 플래그가 설정된 경우 비활성, 누름, 포인터 진입 또는 강조 순으로 선택한다. 해당 플래그가
 * 없으면 기본 상태를 반환한다.
 *
 * @param wgtres 상태 플래그를 읽을 위젯 리소스.
 * @return WgtNormal, WgtHighlight, WgtPressed, WgtGhost 중 하나.
 */
int32 wgtStateOf(const ExWgtRes* const wgtres) noexcept
{
    if (wgtres->getFlags(Ex_Ghost) != 0U) {
        return WgtGhost;
    }
    if (wgtres->getFlags(Ex_ButPressed) != 0U) {
        return WgtPressed;
    }
    return wgtres->getFlags(Ex_PtrEntered | Ex_Highlighted) ? WgtHighlight : WgtNormal;
}

/**
 * @brief RGBA 색상을 Cairo의 현재 소스로 지정한다.
 *
 * 알파를 포함한 네 성분을 그대로 전달하므로 이후 채우기와 선 그리기에 투명도가 적용된다.
 *
 * @param cr 소스 색상을 변경할 Cairo 문맥.
 * @param color 적용할 색상과 알파.
 */
void setSourceColor(cairo_t* const cr, const AppGl::Color& color)
{
    cairo_set_source_rgba(cr, color.r, color.g, color.b, color.a);
}

/**
 * @brief 둥근 사각형의 닫힌 경로를 구성한다.
 *
 * 기존 경로를 비우고 네 모서리에 호를 추가한다. 반지름이 높이의 절반을 넘으면 높이에 맞춰 줄인다.
 *
 * @param cr 경로를 만들 Cairo 문맥.
 * @param rc 사각형의 위치와 크기.
 * @param radius 모서리 반지름.
 */
void pathRoundRect(cairo_t* const cr, const AppGl::Rect& rc, const float64 radius)
{
    const float64 r = ((radius * 2.) > rc.h) ? (rc.h / 2.) : radius;
    const float64 x2 = rc.x + rc.w;
    const float64 y2 = rc.y + rc.h;
    const float64 pi_h = pi / 2.;

    cairo_new_path(cr);
    cairo_arc(cr, rc.x + r, rc.y + r, r, pi, pi + pi_h);
    cairo_arc(cr, x2 - r, rc.y + r, r, pi + pi_h, 0.);
    cairo_arc(cr, x2 - r, y2 - r, r, 0., pi_h);
    cairo_arc(cr, rc.x + r, y2 - r, r, pi_h, pi);
    cairo_close_path(cr);
}

/**
 * @brief 둥근 패널의 바탕과 테두리를 그린다.
 *
 * 경로를 채운 뒤 유지해 같은 경계를 1픽셀 선으로 그린다. 채우기와 테두리는 각각 전달받은 RGBA 값을
 * 사용한다.
 *
 * @param cr 현재 손상 영역으로 클립된 Cairo 문맥.
 * @param rc 패널의 위치와 크기.
 * @param radius 모서리 반지름.
 * @param fill 패널의 내부 색상과 알파.
 * @param line 테두리 색상과 알파.
 */
void drawPane(AppGl& cr, const AppGl::Rect& rc, const float64 radius,
              const AppGl::Color& fill, const AppGl::Color& line)
{
    cairo_t* const crp = cr.cr();

    pathRoundRect(crp, rc, radius);
    setSourceColor(crp, fill);
    cairo_fill_preserve(crp);

    cairo_set_line_width(crp, 1.);
    cairo_set_antialias(crp, CAIRO_ANTIALIAS_GRAY);
    setSourceColor(crp, line);
    cairo_stroke(crp);
}

/**
 * @brief 패널이 배경을 완전히 덮는 부분만 위젯의 로컬 좌표로 등록한다.
 *
 * 둥근 모서리는 안티앨리어싱으로 배경이 비칠 수 있다. 작은 패널이나
 * 반투명 스킨에서는 빈 영역을 지정해 이전 배치의 불투명 영역을 지운다.
 */
void setPaneOpaque(ExWidget& widget, const int32 radius, const AppGl::Color& fill)
{
    const int32 w = widget.area.w;
    const int32 h = widget.area.h;
    ExRegion opaque;
    if (fill.a == 1. && radius >= 0 && w > 0 && h > 0 && radius <= w / 2 && radius <= h / 2) {
        opaque.combine(ExBox(0, radius, w, h - radius));
        if (radius > 0) {
            opaque.combine(ExBox(radius, 0, w - radius, h));
        }
    }
    widget.setOpaqueRegion(opaque);
}

/**
 * @brief 투명한 모달 패널과 패널 바깥을 어둡게 하는 막을 그린다.
 *
 * 짝홀 채우기 규칙으로 오버레이에서 둥근 패널을 제외한다. 패널은 현재 스킨의 알파를 사용해 밑에
 * 있던 화면 위에 직접 합성한다.
 *
 * @param cr 현재 손상 영역으로 클립된 Cairo 문맥.
 * @param bounds 어두운 막이 덮는 오버레이 전체 사각형.
 * @param dialog Panel in window coordinates.
 * @param damage Original clip for this draw callback.
 */
void drawModalPane(AppGl& cr, const AppGl::Rect& bounds, const ExRect& dialog, const ExRegion* damage)
{
    constexpr float64 radius = 8.;
    cairo_t* const crp = cr.cr();
    const AppGl::Rect pane(dialog);

    // Cut the rounded panel out of the scrim so the panel tints the scene directly.
    cairo_save(crp);
    pathRoundRect(crp, pane, radius);
    cairo_rectangle(crp, bounds.x, bounds.y, bounds.w, bounds.h);
    cairo_set_fill_rule(crp, CAIRO_FILL_RULE_EVEN_ODD);
    setSourceColor(crp, res.c.modal_scrim);
    cairo_fill(crp);
    cairo_restore(crp);

    drawPane(cr, pane, radius, res.c.modal_pane, res.c.line);

    // Multiple moves before a paint can split the title across clip bands.
    // Use one clip for the text only if it lies entirely inside the damage.
    if (damage && damage->n_boxes > 1 && damage->contain(ExBox(dialog)) == Ex_OverlapIn) {
        cairo_reset_clip(crp);
        cairo_rectangle(crp, pane.x, pane.y, pane.w, pane.h);
        cairo_clip(crp);
    }
}

/**
 * @brief 버튼의 바탕, 테두리, 가운데 라벨을 그린다.
 *
 * 버튼 상태의 두 색으로 세로 그라디언트를 만들고, Ex_Set 상태에는 강조색을 합성한다. 포커스를 얻은
 * 버튼에는 더 굵은 강조 테두리를 사용한다.
 *
 * @param cr 현재 손상 영역으로 클립된 Cairo 문맥.
 * @param wgtres 버튼의 위치, 크기, 선택 상태를 제공하는 리소스.
 * @param text 라벨 문자열. nullptr이면 위젯 이름을 사용한다.
 * @param font_size 라벨의 글자 크기.
 */
void drawButton(AppGl& cr, const ExWgtRes* const wgtres,
                const char* const text, const float64 font_size)
{
    cairo_t* const crp = cr.cr();
    const AppGl::Rect rc(wgtres->calcRect());
    const int32 state = wgtStateOf(wgtres);

    const AppGl::Color* face = &res.c.btn_N[0];
    switch (state) {
        case WgtHighlight: face = &res.c.btn_H[0]; break;
        case WgtPressed:   face = &res.c.btn_P[0]; break;
        case WgtGhost:     face = &res.c.btn_G[0]; break;
        default:           face = &res.c.btn_N[0]; break;
    }

    pathRoundRect(crp, rc, 6.);

    cairo_pattern_t* const pat = cairo_pattern_create_linear(rc.x, rc.y, rc.x, rc.y + rc.h);
    cairo_pattern_add_color_stop_rgba(pat, 0., face[0].r, face[0].g, face[0].b, face[0].a);
    cairo_pattern_add_color_stop_rgba(pat, 1., face[1].r, face[1].g, face[1].b, face[1].a);
    cairo_set_source(crp, pat);
    cairo_fill_preserve(crp);
    cairo_pattern_destroy(pat);

    // Ex_Set marks a latched button: the selected page in the navigation bar
    // or a toggle that is on. Tint the face instead of changing its shape.
    if (wgtres->getFlags(Ex_Set) != 0U) {
        setSourceColor(crp, res.c.accent_tint);
        cairo_fill_preserve(crp);
    }

    // The focus ring is drawn with the accent color and a thicker line, so
    // that it stays visible for a user who navigates with the keypad only.
    const bool focused = (wgtres->getFlags(Ex_Focused) != 0U);
    const AppGl::Color& line = (focused ? res.c.accent : res.c.line);
    cairo_set_line_width(crp, (focused ? 2.4 : 1.));
    cairo_set_line_join(crp, CAIRO_LINE_JOIN_ROUND);
    cairo_set_antialias(crp, CAIRO_ANTIALIAS_GRAY);
    setSourceColor(crp, line);
    cairo_stroke(crp);

    const char* const label = ((text != nullptr) ? text : wgtres->getName());
    const AppGl::Color& fg = ((state == WgtGhost) ? res.c.fg_dim : res.c.fg);
    drawText(cr, label, rc, font_size, fg, AppGl::Center | AppGl::VCenter, false);
}

/**
 * @brief 메뉴 행을 들여쓰기와 펼침 상태에 맞춰 그린다.
 *
 * 위젯 상태에 맞는 그라디언트와 포커스 테두리를 그리고 라벨을 왼쪽에 정렬한다. 그룹은 오른쪽에 펼침
 * 상태를 표시한다.
 *
 * @param cr 현재 손상 영역으로 클립된 Cairo 문맥.
 * @param wgtres 행의 위치와 상태를 제공하는 위젯 리소스.
 * @param text 표시할 라벨.
 * @param font_size 라벨의 글자 크기.
 * @param indent 라벨의 추가 들여쓰기 픽셀 수.
 * @param caret 그룹 삼각형 표시를 결정하는 CaretNone, CaretCollapsed, CaretExpanded 중 하나.
 */
void drawMenuItem(AppGl& cr, const ExWgtRes* const wgtres, const char* const text,
                  const float64 font_size, const int32 indent, const int32 caret)
{
    cairo_t* const crp = cr.cr();
    const AppGl::Rect rc(wgtres->calcRect());
    const int32 state = wgtStateOf(wgtres);

    const AppGl::Color* face = &res.c.btn_N[0];
    switch (state) {
        case WgtHighlight: face = &res.c.btn_H[0]; break;
        case WgtPressed:   face = &res.c.btn_P[0]; break;
        case WgtGhost:     face = &res.c.btn_G[0]; break;
        default:           face = &res.c.btn_N[0]; break;
    }

    // A child item is drawn flatter than a top level one, so that the depth
    // is visible even without reading the indent.
    const float64 radius = ((indent > 0) ? 3. : 6.);
    pathRoundRect(crp, rc, radius);

    cairo_pattern_t* const pat = cairo_pattern_create_linear(rc.x, rc.y, rc.x, rc.y + rc.h);
    cairo_pattern_add_color_stop_rgba(pat, 0., face[0].r, face[0].g, face[0].b, face[0].a);
    cairo_pattern_add_color_stop_rgba(pat, 1., face[1].r, face[1].g, face[1].b, face[1].a);
    cairo_set_source(crp, pat);
    cairo_fill_preserve(crp);
    cairo_pattern_destroy(pat);

    if (wgtres->getFlags(Ex_Set) != 0U) {
        setSourceColor(crp, res.c.accent_tint);
        cairo_fill_preserve(crp);
    }

    const bool focused = (wgtres->getFlags(Ex_Focused) != 0U);
    const AppGl::Color& line = (focused ? res.c.accent : res.c.line);
    cairo_set_line_width(crp, (focused ? 2.4 : 1.));
    cairo_set_line_join(crp, CAIRO_LINE_JOIN_ROUND);
    cairo_set_antialias(crp, CAIRO_ANTIALIAS_GRAY);
    setSourceColor(crp, line);
    cairo_stroke(crp);

    AppGl::Rect tr(rc);
    tr.x += (10. + static_cast<float64>(indent));
    tr.w -= (10. + static_cast<float64>(indent) + 24.);
    drawText(cr, text, tr, font_size, res.c.fg,
             AppGl::Left | AppGl::VCenter, (indent == 0));

    if (caret != CaretNone) {
        // A small triangle at the right edge: pointing right while the group
        // is collapsed, pointing down once it is open.
        const float64 cx = (rc.x + rc.w) - 15.;
        const float64 cy = rc.y + (rc.h / 2.);
        const float64 r = 4.5;
        cairo_new_path(crp);
        if (caret == CaretExpanded) {
            cairo_move_to(crp, cx - r, cy - (r * .7));
            cairo_line_to(crp, cx + r, cy - (r * .7));
            cairo_line_to(crp, cx, cy + (r * .9));
        } else {
            cairo_move_to(crp, cx - (r * .7), cy - r);
            cairo_line_to(crp, cx + (r * .9), cy);
            cairo_line_to(crp, cx - (r * .7), cy + r);
        }
        cairo_close_path(crp);
        setSourceColor(crp, res.c.accent);
        cairo_fill(crp);
    }
}

/**
 * @brief 목록의 한 행을 선택과 포인터 상태에 맞춰 그린다.
 *
 * 선택 행은 배경색과 왼쪽 강조 막대를 사용하고, 포인터가 들어간 행은 별도 배경색으로 칠한다.
 * Ex_Ghost 행은 빈 자리로 취급해 그리기를 생략한다.
 *
 * @param cr 현재 손상 영역으로 클립된 Cairo 문맥.
 * @param wgtres 행의 위치와 상태를 제공하는 위젯 리소스.
 * @param text 행에 표시할 문자열.
 * @param selected 현재 선택된 항목을 표시하는 행이면 true.
 */
void drawListRow(AppGl& cr, const ExWgtRes* const wgtres,
                 const char* const text, const bool selected)
{
    cairo_t* const crp = cr.cr();
    const AppGl::Rect rc(wgtres->calcRect());

    if (wgtres->getFlags(Ex_Ghost) != 0U) {
        return; // past the end of the data, leave the row empty
    }

    if (selected) {
        pathRoundRect(crp, rc, 3.);
        setSourceColor(crp, res.c.row_selected);
        cairo_fill(crp);
    } else if (wgtres->getFlags(Ex_PtrEntered | Ex_ButPressed) != 0U) {
        pathRoundRect(crp, rc, 3.);
        setSourceColor(crp, res.c.row_hover);
        cairo_fill(crp);
    } else {
        // a plain row, the pane below shows through
    }

    if (selected) {
        // The accent bar makes the selection readable on a dim panel.
        cairo_rectangle(crp, rc.x + 1., rc.y + 3., 3., rc.h - 6.);
        setSourceColor(crp, res.c.accent);
        cairo_fill(crp);
    }

    // The separator line, drawn under every row but the last visible one.
    cairo_set_line_width(crp, 1.);
    setSourceColor(crp, res.c.row_line);
    cairo_move_to(crp, rc.x + 2., (rc.y + rc.h) - .5);
    cairo_line_to(crp, (rc.x + rc.w) - 2., (rc.y + rc.h) - .5);
    cairo_stroke(crp);

    AppGl::Rect tr(rc);
    tr.x += 14.;
    tr.w -= 22.;
    drawText(cr, text, tr, 15.,
             (selected ? res.c.fg : res.c.fg_dim),
             AppGl::Left | AppGl::VCenter, selected);
}

/**
 * @brief 세로 스크롤 트랙과 손잡이를 그린다.
 *
 * 트랙은 항상 그리고 손잡이는 너비와 높이가 모두 양수일 때 채운다. 손잡이 사각형은 호출자가 드래그
 * 판정과 같은 방식으로 계산한다.
 *
 * @param cr 현재 손상 영역으로 클립된 Cairo 문맥.
 * @param track 트랙 전체의 위치와 크기.
 * @param thumb 손잡이의 위치와 크기. 빈 사각형이면 트랙만 그린다.
 */
void drawScrollBar(AppGl& cr, const AppGl::Rect& track,
                   const AppGl::Rect& thumb)
{
    cairo_t* const crp = cr.cr();

    drawPane(cr, track, 4., res.c.btn_N[1], res.c.line);

    if ((thumb.w > 0.) && (thumb.h > 0.)) {
        pathRoundRect(crp, thumb, 4.);
        setSourceColor(crp, res.c.scroll_thumb);
        cairo_fill(crp);
    }
}

/**
 * @brief 현재 언어의 문자열을 지정한 영역에 정렬해 그린다.
 *
 * 요청한 굵기의 글꼴을 선택한다. 해당 글꼴 리소스에서 폰트 페이스를 얻을 수 없으면 Cairo의 기본
 * 글꼴을 사용한다.
 *
 * @param cr 텍스트를 그릴 Cairo 문맥.
 * @param text 표시할 널 종료 문자열.
 * @param rc 정렬의 기준이 되는 사각형.
 * @param font_size 글자 크기.
 * @param color 글자 색상과 알파.
 * @param align AppGl의 가로·세로 정렬 플래그.
 * @param bold 굵은 글꼴을 선택하면 true.
 */
void drawText(AppGl& cr, const char* const text, const AppGl::Rect& rc,
              const float64 font_size, const AppGl::Color& color,
              const uint32 align, const bool bold)
{
    // A null face resets cairo to its own default face, which is what we
    // want when the font files are missing.
    cr.set_font((bold ? res.f.gothic_B.crf : res.f.gothic.crf), font_size);
    AppTextLayout layout;
    if (text && layout.shape(cr.cr(), text)) {
        const auto at = layout.align(cr.cr(), rc, align);
        setSourceColor(cr.cr(), color);
        layout.draw(cr.cr(), at.x, at.y);
    }
}

/**
 * @brief 가로 게이지에 현재 값의 비율을 표시한다.
 *
 * 범위가 양수가 아니면 1을 사용한다. 값을 0부터 유효 범위까지 제한하고, 0보다 크면 패널 안쪽에서
 * 왼쪽부터 그 비율만큼 채운다.
 *
 * @param cr 현재 손상 영역으로 클립된 Cairo 문맥.
 * @param rc 게이지의 사각형.
 * @param value 표시할 현재 값.
 * @param range 게이지가 가득 찼을 때의 값.
 */
void drawGauge(AppGl& cr, const AppGl::Rect& rc,
               const int32 value, const int32 range)
{
    cairo_t* const crp = cr.cr();
    const int32 span = ((range > 0) ? range : 1);
    const int32 val = ((value < 0) ? 0 : ((value > span) ? span : value));

    drawPane(cr, rc, 4., res.c.btn_N[1], res.c.line);

    if (val > 0) {
        AppGl::Rect bar(rc);
        bar.x += 2.;
        bar.y += 2.;
        bar.h -= 4.;
        bar.w = ((rc.w - 4.) * static_cast<float64>(val)) / static_cast<float64>(span);
        pathRoundRect(crp, bar, 3.);
        setSourceColor(crp, res.c.accent);
        cairo_fill(crp);
    }
}

} // namespace demo2
