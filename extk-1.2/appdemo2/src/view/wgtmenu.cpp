/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "../demo_gl.h"
#include "../osal/osal.h"
#include <algorithm>
#include "../watch.h"
#include "wgtmenu.h"
#include "drawing.h"
#include "../message.h"
#include "../widgetcommand.h"

namespace demo2 {

// The menu, top to bottom. A depth of 1 makes the line a child of the group
// above it; the group is the only line with NavGroup.
const WgtMenu::Entry WgtMenu::entries[WgtMenu::entry_count] = {
    { 0, WgtMenu::NavPage, 0, &Res::Strings::menu_widgets },
    { 0, WgtMenu::NavPage, 1, &Res::Strings::menu_animation },
    { 0, WgtMenu::NavPage, 2, &Res::Strings::menu_about },
    { 0, WgtMenu::NavGroup, 0, &Res::Strings::menu_demo },
    { 1, WgtMenu::NavPopup, POPUP_LIST, &Res::Strings::menu_list },
    { 0, WgtMenu::NavPopup, POPUP_USER_EDIT, &Res::Strings::menu_users },
    { 0, WgtMenu::NavPopup, POPUP_SETTINGS, &Res::Strings::menu_settings },
    { 0, WgtMenu::NavPopup, POPUP_QUIT_ASK, &Res::Strings::quit },
};

// Geometry of the menu, in pixels.
static constexpr int32 pane_inset = 8;
static constexpr int32 item_h = 39;         // a top level line
static constexpr int32 child_h = 34;        // a line one level deeper
static constexpr int32 child_indent = 18;
static constexpr int32 gap = 4;

/**
 * @brief 메뉴를 둘러싼 패널을 그린다.
 *
 * 현재 스킨의 패널과 테두리 색상을 사용하며, 전달받은 손상 영역으로 그리기를 제한한다.
 *
 * @param canvas 패널이 그려질 캔버스.
 * @param wgtres 메뉴의 배치 사각형을 제공하는 위젯 리소스.
 * @param damage 다시 그릴 영역.
 */
void WgtMenu::onDrawSelf(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage)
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
        const ExglRect rc(wgtres->calcRect());

        drawPane(gl, rc, 8., res.c.pane, res.c.line);
    } catch (...) {
        gl.restoreDraw();
        throw;
    }
    gl.restoreDraw();
}

/**
 * @brief 항목 표와 스킨을 참조해 메뉴 행을 그린다.
 *
 * 위젯 ID를 항목 표의 인덱스로 사용한다. 항목 깊이에 따라 글자 크기와 들여쓰기를 적용하고, 그룹이면
 * 펼침 상태도 표시한다.
 *
 * @param canvas 메뉴 행을 그릴 캔버스.
 * @param wgtres 해당 항목의 ID, 배치와 상태를 제공하는 위젯 리소스.
 * @param damage 다시 그릴 영역.
 */
void WgtMenu::onDrawItem(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage)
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
        const Entry& e = entries[wgtres->id];
        const int32 caret = ((e.act != NavGroup) ? CaretNone :
                             (expanded ? CaretExpanded : CaretCollapsed));

        const auto* const text = res.s.*e.label;
        const double font_size = e.depth > 0 ? 14. : 15.;
        const int32 indent = e.depth > 0 ? child_indent : 0;
        const ExglRect rc(wgtres->calcRect());
        const int32 state = wgtStateOf(wgtres);

        const ExglColor* face = &res.c.btn_N[0];
        switch (state) {
            case WgtHighlight: face = &res.c.btn_H[0]; break;
            case WgtPressed:   face = &res.c.btn_P[0]; break;
            case WgtGhost:     face = &res.c.btn_G[0]; break;
            default:           face = &res.c.btn_N[0]; break;
        }

        // A child item is drawn flatter than a top level one, so that the depth
        // is visible even without reading the indent.
        const float64 radius = ((indent > 0) ? 3. : 6.);
        pathRoundRect(gl, rc, radius);

        fillGradient(gl, rc, face);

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

        ExglRect tr(rc);
        tr.x += (10. + static_cast<float64>(indent));
        tr.w -= (10. + static_cast<float64>(indent) + 24.);
        drawText(gl, text, tr, font_size, res.c.fg,
                 ExglText::Left | ExglText::VCenter, (indent == 0));

        if (caret != CaretNone) {
            // A small triangle at the right edge: pointing right while the group
            // is collapsed, pointing down once it is open.
            const float64 cx = (rc.x + rc.w) - 15.;
            const float64 cy = rc.y + (rc.h / 2.);
            const float64 r = 4.5;
#if CONF_CAIRO
            cairo_new_path(gl);
            if (caret == CaretExpanded) {
                cairo_move_to(gl, cx - r, cy - (r * .7));
                cairo_line_to(gl, cx + r, cy - (r * .7));
                cairo_line_to(gl, cx, cy + (r * .9));
            } else {
                cairo_move_to(gl, cx - (r * .7), cy - r);
                cairo_line_to(gl, cx + (r * .9), cy);
                cairo_line_to(gl, cx - (r * .7), cy + r);
            }
            cairo_close_path(gl);
            cairo_set_source_rgba(gl, res.c.accent.r, res.c.accent.g, res.c.accent.b, res.c.accent.a);
            cairo_fill(gl);
#else
            gl.newPath();
            if (caret == CaretExpanded) {
                gl.moveTo(cx - r, cy - (r * .7));
                gl.lineTo(cx + r, cy - (r * .7));
                gl.lineTo(cx, cy + (r * .9));
            } else {
                gl.moveTo(cx - (r * .7), cy - r);
                gl.lineTo(cx + (r * .9), cy);
                gl.lineTo(cx - (r * .7), cy + r);
            }
            gl.closePath();
            gl.setSourceRgba(res.c.accent.r, res.c.accent.g, res.c.accent.b, res.c.accent.a);
            gl.fill();
#endif
        }
    } catch (...) {
        gl.restoreDraw();
        throw;
    }
    gl.restoreDraw();
}

/**
 * @brief 메뉴에서 보이는 최상위 행과 하위 행을 배치한다.
 *
 * 하위 행의 높이와 행 간격을 먼저 확보하고 남은 높이로 최상위 행을 배분한다. 숨긴 하위 행은 공간을
 * 점유하지 않으며 표의 순서대로 위부터 배치한다.
 *
 * @param widget 레이아웃을 요청한 위젯.
 * @param[in,out] cbinfo 레이아웃 콜백 정보. 처리 후 Ex_LayoutDone으로 표시한다.
 * @return 다른 레이아웃 리스너가 계속 처리할 수 있도록 Ex_Continue.
 */
uint32 WgtMenu::onLayout(ExWidget* widget, ExCbInfo* cbinfo)
{
    if (widget == this) {
        layoutItems();
    }
    cbinfo->subtype = Ex_LayoutDone;
    return Ex_Continue;
}

void WgtMenu::layoutItems()
{
    ExRect ar(0, 0, area.w, area.h);
    ar.inset(pane_inset, pane_inset);

    int32 top_count = 0;
    int32 child_count = 0;
    for (int32 i = 0; i < entry_count; ++i) {
        if (items[i].isFlagVisible()) {
            if (entries[i].depth == 0) {
                ++top_count;
            } else {
                ++child_count;
            }
        }
    }
    const int32 available = ar.h - (top_count + child_count - 1) * gap - child_count * child_h;
    const int32 top_height = std::clamp(available / std::max(1, top_count), 1, item_h);

    // One pass top to bottom. A hidden child takes no room, so the lines
    // below a collapsed group move up by themselves.
    int32 y = ar.y;
    for (int32 i = 0; i < entry_count; ++i) {
        if (!items[i].isFlagVisible()) {
            continue;
        }
        const Entry& e = entries[i];
        const int32 h = ((e.depth > 0) ? child_h : top_height);
        const int32 x = ar.x + ((e.depth > 0) ? child_indent : 0);
        ExRect rc(x, y, ar.w - (x - ar.x), h);
        if (items[i].area != rc) {
            (void)items[i].layout(rc);
        }
        y += h + gap;
    }
}

/**
 * @brief 활성화된 메뉴 행의 동작을 실행한다.
 *
 * Ex_CbActivate 단계에서만 항목 표를 참조한다. 페이지·팝업 항목은 윈도우 메시지로 전달하고, 그룹은 하위
 * 메뉴의 표시를 전환한다.
 *
 * @param widget 활성화한 메뉴 행. ID로 항목 표를 찾는다.
 * @param cbinfo 활성화 단계와 입력 출처를 담은 호출 정보.
 * @return 메뉴 처리 후 Ex_Continue.
 */
uint32 WgtMenu::onActivate(ExWidget* widget, ExCbInfo* cbinfo)
{
    LogViewCallback("WgtMenu::onActivate", widget, *cbinfo);
    if (cbinfo->type != Ex_CbActivate) {
        return Ex_Continue; // press, move, release and repeat are not a click
    }
    const Entry& e = entries[widget->id];
    switch (e.act) {
        case NavPage:
            SendWidgetAction(widget, cbinfo, WM_COMMAND, CMD_PAGE_SHOW, e.param);
            break;
        case NavGroup:
            setExpanded(!expanded);
            break;
        case NavPopup:
            SendWidgetAction(widget, cbinfo, WM_APP_SHOW, static_cast<uint32>(e.param));
            break;
        default:
            break;
    }
    return Ex_Continue;
}

/**
 * @brief 펼침 상태에 맞춰 하위 행의 표시와 메뉴 배치를 갱신한다.
 *
 * 하위 행의 가시성을 바꾸고 펼침 표시와 위치나 크기가 바뀐 행을 갱신한다.
 */
void WgtMenu::applyExpand()
{
    for (int32 i = 0; i < entry_count; ++i) {
        if (entries[i].depth > 0) {
            items[i].setVisible(expanded);
        } else if (entries[i].act == NavGroup) {
            (void)items[i].damage();
        }
    }
    layoutItems();
}

/**
 * @brief 하위 메뉴의 펼침 상태를 변경한다.
 *
 * 기존 상태와 다른 요청을 받으면 값을 저장한 뒤 하위 행의 표시와 배치를 갱신한다.
 *
 * @param open 하위 메뉴를 펼치면 true.
 */
void WgtMenu::setExpanded(const bool open)
{
    if (expanded == open) {
        return;
    }
    expanded = open;
    applyExpand();
}

/**
 * @brief 현재 본문 페이지를 맞춰 메뉴의 선택 표시를 갱신한다.
 *
 * 주어진 페이지를 여는 항목에만 Ex_Set을 지정하고 선택 표시가 바뀐 행만 갱신한다. 페이지를 여는 방법과
 * 관계없이 같은 표시가 적용된다.
 *
 * @param page 현재 표시하는 본문 페이지 번호.
 */
void WgtMenu::setCurrentPage(const int32 page)
{
    for (int32 i = 0; i < entry_count; ++i) {
        const bool set = ((entries[i].act == NavPage) && (entries[i].param == page));
        if ((items[i].getFlags(Ex_Set) != 0U) != set) {
            (void)items[i].setFlags(Ex_Set, set ? Ex_BitTrue : Ex_BitFalse);
            (void)items[i].damage();
        }
    }
}

/**
 * @brief 주어진 페이지를 여는 메뉴 행을 찾는다.
 *
 * 항목 표에서 페이지 전환 동작과 페이지 번호가 일치하는 첫 행을 선택한다. 윈도우가 해당 메뉴 행으로
 * 키보드 포커스를 이동할 때 사용한다.
 *
 * @param page 찾을 본문 페이지 번호.
 * @return 해당 페이지 메뉴 행의 포인터. 일치하는 항목이 없으면 nullptr.
 */
ExWidget* WgtMenu::getPageItem(const int32 page) noexcept
{
    for (int32 i = 0; i < entry_count; ++i) {
        if ((entries[i].act == NavPage) && (entries[i].param == page)) {
            return &items[i];
        }
    }
    return nullptr;
}

/**
 * @brief 메뉴 항목 표를 위젯과 콜백에 연결한다.
 *
 * 각 행에 표 인덱스를 ID로 부여하고 그리기, 활성화, 포커스 플래그를 설정한다. 하위 행은 숨긴 상태로
 * 시작하며 첫 페이지를 현재 페이지로 표시한다.
 *
 * @param parent 메뉴를 붙일 부모 위젯.
 */
bool WgtMenu::init(ExWidget* const parent)
{
    (void)ExWidget::init(parent, "menu", nullptr);

    drawFunc = ExDrawFunc(this, &WgtMenu::onDrawSelf);
    if (!tryAddListenerCopy(gWatchGui.cbpool,
            ExCallback(this, &WgtMenu::onLayout), Ex_CbLayout)) return false;

    const ExCallback activate(this, &WgtMenu::onActivate);
    for (int32 i = 0; i < entry_count; ++i) {
        char name[32];
        (void)snprintf(&name[0], sizeof(name), "menu_%d", i);
        (void)items[i].init(this, &name[0], nullptr);
        items[i].id = i;
        items[i].drawFunc = ExDrawFunc(this, &WgtMenu::onDrawItem);
        if (!items[i].tryAddListenerCopy(gWatchGui.cbpool, activate, Ex_CbActivate)) return false;
        (void)items[i].setFlags(Ex_Selectable | Ex_AutoHighlight | Ex_FocusRender);
        if (entries[i].depth > 0) {
            // A child starts hidden, the group opens it. A hidden widget is
            // skipped by the focus walk as well, so it stays out of the tab
            // order until it is on screen.
            (void)items[i].setFlags(Ex_Visible, Ex_BitFalse);
        }
    }
    setCurrentPage(0);
    return true;
}

} // namespace demo2
