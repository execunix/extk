/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "../demo_gl.h"
#include "../osal/osal.h"
#include "drawing.h"

#include <algorithm>
#include <cmath>
#if CONF_CAIRO
#include <cairo-ft.h>
#include <exhanshape.h>
#include <memory>
#include <mutex>
#if defined(_MSC_VER) && !EXTK_USE_EXTERNAL_ICU
#include <icu.h>
#else
#include <unicode/uchar.h>
#endif
#endif

namespace demo2 {
#if CONF_CAIRO
namespace {

FT_Face lockFace(void* context) {
    return cairo_ft_scaled_font_lock_face(static_cast<cairo_scaled_font_t*>(context));
}

void unlockFace(void* context) {
    cairo_ft_scaled_font_unlock_face(static_cast<cairo_scaled_font_t*>(context));
}

// The table cache belongs to the face, across sizes and drawing contexts.
// Cache an unsupported format too, so the native path need not retry it.
const ExHanShape* shapeFont(cairo_scaled_font_t* scaled) {
    if (cairo_scaled_font_get_type(scaled) != CAIRO_FONT_TYPE_FT) return nullptr;
    struct Cache {
        std::unique_ptr<ExHanShape> shape;
    };
    static cairo_user_data_key_t key{};
    static std::mutex mutex;
    auto* const owner = cairo_scaled_font_get_font_face(scaled);
    std::lock_guard<std::mutex> guard(mutex);
    if (const auto* cached = static_cast<const Cache*>(cairo_font_face_get_user_data(owner, &key))) {
        return cached->shape.get();
    }
    auto parsed = std::make_unique<Cache>();
    {
        const auto release = [scaled](FT_Face) { unlockFace(scaled); };
        std::unique_ptr<FT_FaceRec_, decltype(release)> face(lockFace(scaled), release);
        if (!face) return nullptr;
        parsed->shape = ExHanShape::load(face.get());
    }
    const auto destroy = [](void* data) { delete static_cast<Cache*>(data); };
    if (cairo_font_face_set_user_data(owner, &key, parsed.get(), destroy) != CAIRO_STATUS_SUCCESS) {
        return nullptr;
    }
    return parsed.release()->shape.get();
}

} // namespace

// Use Cairo for non-FreeType or unsupported faces.
// Compose for display only, keeping offsets in the original string.
bool AppTextLayout::shapeNative(cairo_scaled_font_t* font, std::string_view text, float64 tabWidth, float64 cellWidth, bool rtl) {
    cairo_text_extents_t ext{};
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
            if (rtl && nfc.size() == 1)
                nfc.front() = static_cast<char>(u_charMirror(nfc.front()));
            cairo_glyph_t single;
            cairo_glyph_t* data = &single;
            int32 count = 1;
            const auto status = cairo_scaled_font_text_to_glyphs(font, x, 0., nfc.c_str(), -1, &data, &count, nullptr, nullptr, nullptr);
            std::unique_ptr<cairo_glyph_t, decltype(&cairo_glyph_free)> owner(data == &single ? nullptr : data, cairo_glyph_free);
            if (status != CAIRO_STATUS_SUCCESS) return false;
            if (cellWidth <= 0.) cairo_scaled_font_glyph_extents(font, data, count, &ext);
            const double start = x;
            x += cellWidth > 0. ? cellWidth * exGraphemeCells(cluster) : ext.x_advance;
            if (rtl) {
                for (int32 j = 0; j < count; ++j) data[j].x -= start + x;
            }
            if (count) glyphs.insert(glyphs.end(), data, data + count);
        }
        if (!std::isfinite(x)) return false;
        positions.push_back(x);
    }
    if (rtl) {
        for (auto& glyph : glyphs) glyph.x += x;
    }
    return true;
}

bool AppTextLayout::shape(cairo_t* cr, std::string_view text, float64 tabWidth, float64 cellWidth) {
    offsets = exGraphemeBoundaries(text);
    return shapeRun(cr, text, tabWidth, cellWidth, false);
}

bool AppTextLayout::shapeRun(cairo_t* cr, std::string_view text, float64 tabWidth, float64 cellWidth, bool rtl) {
    glyphs.clear();
    runs.clear();
    fallbackFont.reset();
    positions.clear();
    if (offsets.empty() || !cr || cairo_status(cr) != CAIRO_STATUS_SUCCESS ||
        !std::isfinite(tabWidth) || !std::isfinite(cellWidth)) return false;
    cairo_matrix_t matrix;
    cairo_get_font_matrix(cr, &matrix);
    if (!(matrix.xx > 0. && matrix.xx <= 4096. && matrix.yy > 0. && matrix.yy <= 4096.)) return false;
    useInk = false;
    if (text.empty()) return true;

    // Spacing outside the visible glyphs can shift the origin by a full cell.
    const auto edgeSpace = [](std::string_view cluster) {
        return static_cast<unsigned char>(cluster.front()) <= ' ' ||
               cluster == "\xc2\xa0" || cluster == "\xe3\x80\x80"; // U+00A0 and U+3000 in UTF-8.
    };
    useInk = cellWidth > 0. || tabWidth > 0. || edgeSpace(text.substr(0, offsets[1])) ||
             edgeSpace(text.substr(offsets[offsets.size() - 2])) || text.find('\t') != text.npos;

    auto* const scaled = cairo_get_scaled_font(cr);
    if (tabWidth <= 0. && cellWidth > 0.) tabWidth = 4. * cellWidth;
    const ExHanShape::Font primary{shapeFont(scaled), scaled, lockFace, unlockFace};
    if (primary.shape) {
        ExHanShape::Font fallback{};
        auto* const gothic = res.f.gothic.crf;
        if (gothic && gothic != cairo_scaled_font_get_font_face(scaled)) {
            cairo_save(cr);
            cairo_set_font_face(cr, gothic);
            fallbackFont.reset(cairo_scaled_font_reference(cairo_get_scaled_font(cr)));
            cairo_restore(cr);
            if (const auto* shape = shapeFont(fallbackFont.get())) {
                fallback = {shape, fallbackFont.get(), lockFace, unlockFace};
            }
        }
        std::vector<ExHanShape::Glyph> result;
        if (ExHanShape::layout(primary, fallback, text, offsets, matrix.xx, matrix.yy,
                               tabWidth, cellWidth, result, positions, rtl) &&
            !positions.empty() && std::isfinite(positions.back())) {
            glyphs.reserve(result.size());
            for (const auto& g : result) {
                const bool alternate = g.fallback != 0;
                if (runs.empty() || runs.back().fallback != alternate) {
                    runs.push_back({glyphs.size(), 0, alternate});
                }
                glyphs.push_back({g.id, g.x, g.y});
                ++runs.back().count;
            }
            return true;
        }
        positions.clear();
        fallbackFont.reset();
        return false;
    }
    if (shapeNative(scaled, text, tabWidth, cellWidth, rtl)) {
        if (!glyphs.empty()) runs.push_back({0, static_cast<int32>(glyphs.size()), false});
        return true;
    }
    positions.clear();
    glyphs.clear();
    return false;
}

float64 AppTextLayout::xAt(size_t byte) const noexcept {
    return exTextBoundaryX(offsets, positions, byte, false);
}

float64 AppTextLayout::xAfter(size_t byte) const noexcept {
    return exTextBoundaryX(offsets, positions, byte, true);
}

size_t AppTextLayout::byteAt(float64 x) const noexcept {
    return exTextNearestByte(offsets, positions, x);
}

ExglPoint AppTextLayout::align(cairo_t* cr, const ExglRect& rc, uint32 flags) const {
    cairo_font_extents_t fe{};
    // Adjacent runs always use different faces. Query each face at most once.
    if (runs.size() <= 1) {
        if (!runs.empty() && runs.front().fallback)
            cairo_scaled_font_extents(fallbackFont.get(), &fe);
        else cairo_font_extents(cr, &fe);
        if (!useInk) return ExglText::align({0., width(), fe.height, fe.descent}, rc, flags);
    } else {
        cairo_font_extents_t other{};
        cairo_font_extents(cr, &fe);
        cairo_scaled_font_extents(fallbackFont.get(), &other);
        fe.height = std::max(fe.height, other.height);
        fe.descent = std::max(fe.descent, other.descent);
    }

    // Preserve the visible bounds for mixed faces and explicitly spaced text.
    cairo_text_extents_t te{};
    auto* const primary = cairo_get_scaled_font(cr);
    for (const auto& run : runs) {
        auto* const font = run.fallback ? fallbackFont.get() : primary;
        // Cairo reports bearings from the first glyph in each call.
        const auto* const first = glyphs.data() + run.first;
        cairo_text_extents_t ink{};
        cairo_scaled_font_glyph_extents(font, first, run.count, &ink);
        if (ink.width <= 0.) continue;
        const double left = first->x + ink.x_bearing;
        const double right = left + ink.width;
        const double previousRight = te.x_bearing + te.width;
        te.x_bearing = te.width ? std::min(te.x_bearing, left) : left;
        te.width = (te.width ? std::max(previousRight, right) : right) - te.x_bearing;
    }
    return ExglText::align(ExglTextMetrics::from(fe, te), rc, flags);
}

void AppTextLayout::draw(cairo_t* cr, float64 x, float64 baseline) const {
    if (glyphs.empty()) return;
    cairo_save(cr);
    cairo_translate(cr, x, baseline);
    auto* const primary = cairo_get_font_face(cr);
    for (const auto& run : runs) {
        if (run.fallback || run.first) {
            cairo_set_font_face(cr, run.fallback ? cairo_scaled_font_get_font_face(fallbackFont.get()) : primary);
        }
        cairo_show_glyphs(cr, glyphs.data() + run.first, run.count);
    }
    cairo_restore(cr);
}

bool AppTextBlock::layout(cairo_t* cr, std::string_view text, const ExglRect& box,
                          const ExTextLayout::Block::Options& options) {
    blockHeight = 0.;
    runs.clear();
    if (!cr || cairo_status(cr) != CAIRO_STATUS_SUCCESS) return false;
    cairo_font_extents_t fe{};
    cairo_font_extents(cr, &fe);
    ExTextPlan plan;
    std::vector<Run> shaped;
    const auto shape = [&](ExTextPlan::Run& run, std::string_view part, bool keep) {
        AppTextLayout line;
        line.offsets.swap(run.offsets);
        const bool ok = line.shapeRun(cr, part, run.tabWidth, options.cellWidth, run.rtl);
        line.offsets.swap(run.offsets);
        if (!ok) return false;
        run.width = line.width();
        run.positions = std::move(line.positions);
        if (line.fallbackFont && std::any_of(line.runs.begin(), line.runs.end(),
                [](const auto& span) { return span.fallback; })) {
            cairo_font_extents_t fallback{};
            cairo_scaled_font_extents(line.fallbackFont.get(), &fallback);
            run.descent = std::max(fe.descent, fallback.descent);
            run.height = std::max(fe.height - fe.descent, fallback.height - fallback.descent) + run.descent;
        }
        if (keep) {
            shaped.resize(run.slot);
            shaped.push_back({std::move(line), ExglPoint(0., 0.)});
        }
        return true;
    };
    if (!plan.layout(text, box, options, fe.height, fe.descent, shape)) return false;
    shaped.resize(plan.runs.size());
    for (size_t i = 0; i < shaped.size(); ++i)
        shaped[i].origin = ExglPoint(plan.runs[i].x, plan.runs[i].baseline);
    blockHeight = plan.height;
    runs.swap(shaped);
    return true;
}

void AppTextBlock::draw(cairo_t* cr, float64 dx, float64 dy) const {
    for (const auto& run : runs)
        run.layout.draw(cr, run.origin.x + dx, run.origin.y + dy);
}
#endif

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
 * @brief 둥근 사각형의 닫힌 경로를 구성한다.
 *
 * 기존 경로를 비우고 네 모서리에 호를 추가한다. 반지름이 높이의 절반을 넘으면 높이에 맞춰 줄인다.
 *
 * @param gl 경로를 만들 DemoGl 문맥.
 * @param rc 사각형의 위치와 크기.
 * @param radius 모서리 반지름.
 */
void pathRoundRect(DemoGl& gl, const ExglRect& rc, const float64 radius)
{
    const float64 r = ((radius * 2.) > rc.h) ? (rc.h / 2.) : radius;
    const float64 x2 = rc.x + rc.w;
    const float64 y2 = rc.y + rc.h;
    const float64 pi_h = pi / 2.;

#if CONF_CAIRO
    cairo_new_path(gl);
    if (!(r > 0.)) {
        cairo_rectangle(gl, rc.x, rc.y, rc.w, rc.h);
        return;
    }
    cairo_arc(gl, rc.x + r, rc.y + r, r, pi, pi + pi_h);
    cairo_arc(gl, x2 - r, rc.y + r, r, pi + pi_h, 0.);
    cairo_arc(gl, x2 - r, y2 - r, r, 0., pi_h);
    cairo_arc(gl, rc.x + r, y2 - r, r, pi_h, pi);
    cairo_close_path(gl);
#else
    gl.newPath();
    if (!(r > 0.)) {
        gl.rectangle(rc.x, rc.y, rc.w, rc.h);
        return;
    }
    gl.arc(rc.x + r, rc.y + r, r, pi, pi + pi_h);
    gl.arc(x2 - r, rc.y + r, r, pi + pi_h, 0.);
    gl.arc(x2 - r, y2 - r, r, 0., pi_h);
    gl.arc(rc.x + r, y2 - r, r, pi_h, pi);
    gl.closePath();
#endif
}

/**
 * @brief 둥근 패널의 바탕과 테두리를 그린다.
 *
 * 경로를 채운 뒤 유지해 같은 경계를 1픽셀 선으로 그린다. 채우기와 테두리는 각각 전달받은 RGBA 값을
 * 사용한다.
 *
 * @param gl 현재 손상 영역으로 클립된 DemoGl 문맥.
 * @param rc 패널의 위치와 크기.
 * @param radius 모서리 반지름.
 * @param fill 패널의 내부 색상과 알파.
 * @param line 테두리 색상과 알파.
 */
void drawPane(DemoGl& gl, const ExglRect& rc, const float64 radius,
              const ExglColor& fill, const ExglColor& line)
{
    pathRoundRect(gl, rc, radius);
#if CONF_CAIRO
    cairo_set_source_rgba(gl, fill.r, fill.g, fill.b, fill.a);
    cairo_fill_preserve(gl);

    cairo_set_line_width(gl, 1.);
    cairo_set_antialias(gl, CAIRO_ANTIALIAS_GRAY);
    cairo_set_source_rgba(gl, line.r, line.g, line.b, line.a);
    cairo_stroke(gl);
#else
    gl.setSourceRgba(fill.r, fill.g, fill.b, fill.a);
    gl.fillPreserve();

    gl.setLineWidth(1.);
    gl.setAntialias(ExglAntialias::Gray);
    gl.setSourceRgba(line.r, line.g, line.b, line.a);
    gl.stroke();
#endif
}

/**
 * @brief 패널이 배경을 완전히 덮는 부분만 위젯의 로컬 좌표로 등록한다.
 *
 * 둥근 모서리는 안티앨리어싱으로 배경이 비칠 수 있다. 작은 패널이나
 * 반투명 스킨에서는 빈 영역을 지정해 이전 배치의 불투명 영역을 지운다.
 */
void setPaneOpaque(ExWidget& widget, const int32 radius, const ExglColor& fill)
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
 * @param gl 현재 손상 영역으로 클립된 DemoGl 문맥.
 * @param bounds 어두운 막이 덮는 오버레이 전체 사각형.
 * @param dialog Panel in window coordinates.
 * @param damage Original clip for this draw callback.
 */
void drawModalPane(DemoGl& gl, const ExglRect& bounds, const ExRect& dialog, const ExRegion* damage)
{
    constexpr float64 radius = 8.;
    const ExglRect pane(dialog);

    const auto& scrim = res.c.modal_scrim;
    // Cut the rounded panel out of the scrim so the panel tints the scene directly.
#if CONF_CAIRO
    cairo_save(gl);
    pathRoundRect(gl, pane, radius);
    cairo_rectangle(gl, bounds.x, bounds.y, bounds.w, bounds.h);
    cairo_set_fill_rule(gl, CAIRO_FILL_RULE_EVEN_ODD);
    cairo_set_source_rgba(gl, scrim.r, scrim.g, scrim.b, scrim.a);
    cairo_fill(gl);
    cairo_restore(gl);
#else
    gl.save();
    pathRoundRect(gl, pane, radius);
    gl.rectangle(bounds.x, bounds.y, bounds.w, bounds.h);
    gl.setFillRule(ExglFillRule::EvenOdd);
    gl.setSourceRgba(scrim.r, scrim.g, scrim.b, scrim.a);
    gl.fill();
    gl.restore();
#endif

    drawPane(gl, pane, radius, res.c.modal_pane, res.c.line);

    // Multiple moves before a paint can split the title across clip bands.
    // Use one clip for the text only if it lies entirely inside the damage.
    if (damage->n_boxes > 1 && damage->contain(ExBox(dialog)) == Ex_OverlapIn) {
#if CONF_CAIRO
        cairo_reset_clip(gl);
        cairo_rectangle(gl, pane.x, pane.y, pane.w, pane.h);
        cairo_clip(gl);
#else
        gl.resetClip();
        gl.rectangle(pane.x, pane.y, pane.w, pane.h);
        gl.clip();
#endif
    }
}

void fillGradient(DemoGl& gl, const ExglRect& rc, const ExglColor* face)
{
#if CONF_CAIRO
    auto* const pattern = cairo_pattern_create_linear(rc.x, rc.y, rc.x, rc.y + rc.h);
    cairo_pattern_add_color_stop_rgba(pattern, 0., face[0].r, face[0].g, face[0].b, face[0].a);
    cairo_pattern_add_color_stop_rgba(pattern, 1., face[1].r, face[1].g, face[1].b, face[1].a);
    cairo_set_source(gl, pattern);
    cairo_pattern_destroy(pattern);
    cairo_fill_preserve(gl);
#else
    ExglPattern pattern(rc.x, rc.y, rc.x, rc.y + rc.h);
    pattern.addColorStop(0., face[0].r, face[0].g, face[0].b, face[0].a);
    pattern.addColorStop(1., face[1].r, face[1].g, face[1].b, face[1].a);
    gl.setSource(pattern);
    gl.fillPreserve();
#endif
}

/**
 * @brief 버튼의 바탕, 테두리, 가운데 라벨을 그린다.
 *
 * 버튼 상태의 두 색으로 세로 그라디언트를 만들고, Ex_Set 상태에는 강조색을 합성한다. 포커스를 얻은
 * 버튼에는 더 굵은 강조 테두리를 사용한다.
 *
 * @param gl 현재 손상 영역으로 클립된 DemoGl 문맥.
 * @param wgtres 버튼의 위치, 크기, 선택 상태를 제공하는 리소스.
 * @param text 라벨 문자열. nullptr이면 위젯 이름을 사용한다.
 * @param font_size 라벨의 글자 크기.
 */
void drawButton(DemoGl& gl, const ExWgtRes* const wgtres,
                const char* const text, const float64 font_size, AppTextCache* cache)
{
    const ExglRect rc(wgtres->calcRect());
    const int32 state = wgtStateOf(wgtres);

    const ExglColor* face = &res.c.btn_N[0];
    switch (state) {
        case WgtHighlight: face = &res.c.btn_H[0]; break;
        case WgtPressed:   face = &res.c.btn_P[0]; break;
        case WgtGhost:     face = &res.c.btn_G[0]; break;
        default:           face = &res.c.btn_N[0]; break;
    }

    pathRoundRect(gl, rc, 6.);

    fillGradient(gl, rc, face);

    // Ex_Set marks a latched button: the selected page in the navigation bar
    // or a toggle that is on. Tint the face instead of changing its shape.
    if (wgtres->getFlags(Ex_Set) != 0U) {
        const auto& tint = res.c.accent_tint;
#if CONF_CAIRO
        cairo_set_source_rgba(gl, tint.r, tint.g, tint.b, tint.a);
        cairo_fill_preserve(gl);
#else
        gl.setSourceRgba(tint.r, tint.g, tint.b, tint.a);
        gl.fillPreserve();
#endif
    }

    // The focus ring is drawn with the accent color and a thicker line, so
    // that it stays visible for a user who navigates with the keypad only.
    const bool focused = (wgtres->getFlags(Ex_Focused) != 0U);
    const ExglColor& line = (focused ? res.c.accent : res.c.line);
#if CONF_CAIRO
    cairo_set_line_width(gl, (focused ? 2.4 : 1.));
    cairo_set_line_join(gl, CAIRO_LINE_JOIN_ROUND);
    cairo_set_antialias(gl, CAIRO_ANTIALIAS_GRAY);
    cairo_set_source_rgba(gl, line.r, line.g, line.b, line.a);
    cairo_stroke(gl);
#else
    gl.setLineWidth((focused ? 2.4 : 1.));
    gl.setLineJoin(ExglLineJoin::Round);
    gl.setAntialias(ExglAntialias::Gray);
    gl.setSourceRgba(line.r, line.g, line.b, line.a);
    gl.stroke();
#endif

    const char* const label = ((text != nullptr) ? text : wgtres->getName());
    const ExglColor& fg = ((state == WgtGhost) ? res.c.fg_dim : res.c.fg);
    drawText(gl, label, rc, font_size, fg, ExglText::Center | ExglText::VCenter, false, cache);
}

/**
 * @brief 현재 언어의 문자열을 지정한 영역에 정렬해 그린다.
 *
 * 요청한 굵기의 글꼴을 선택한다. 글꼴 리소스가 없으면 기본 글꼴을 사용한다.
 *
 * @param gl 텍스트를 그릴 DemoGl 문맥.
 * @param text 표시할 널 종료 문자열.
 * @param rc 정렬의 기준이 되는 사각형.
 * @param font_size 글자 크기.
 * @param color 글자 색상과 알파.
 * @param align ExglText의 가로·세로 정렬 플래그.
 * @param bold 굵은 글꼴을 선택하면 true.
 */
void drawText(DemoGl& gl, const char* const text, const ExglRect& rc,
              const float64 font_size, const ExglColor& color,
              const uint32 align, const bool bold, AppTextCache* cache)
{
    auto* const face = bold ? res.f.gothic_B.crf : res.f.gothic.crf;
#if CONF_CAIRO
    cairo_set_font_face(gl, face);
    cairo_set_font_size(gl, font_size);
#else
    gl.set_font(face, font_size);
#endif
    if (text) {
        exDrawText<AppTextLayout>(gl.gc(), text, rc, align, [&] {
#if CONF_CAIRO
            cairo_set_source_rgba(gl, color.r, color.g, color.b, color.a);
#else
            gl.setSourceRgba(color.r, color.g, color.b, color.a);
#endif
        }, cache, face, font_size);
    }
}

} // namespace demo2
