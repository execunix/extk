//
// Copyright (C) 2025 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//

#include "../osal/osal.h"
#include <algorithm>
#include "wgtlist.h"
#include "drawing.h"
#include "../env.h"
#include "../message.h"

namespace demo2 {

// Geometry of the list, in pixels.
static constexpr int32 pane_inset = 6;
static constexpr int32 bar_w = 26;      // the right column: buttons and track
static constexpr int32 bar_btn_h = 30;
static constexpr int32 gap = 6;
static constexpr int32 thumb_min_h = 24;

/**
 * @brief 정숫값을 지정한 닫힌 구간 안으로 제한한다.
 *
 * 상한을 넘으면 상한을 사용한 뒤 하한에 다시 맞춘다. 스크롤 오프셋과 행 선택 범위를 동일한 방식으로
 * 처리하는 데 사용한다.
 *
 * @param value 제한할 값.
 * @param low 구간의 하한.
 * @param high 구간의 상한.
 * @return 구간에 맞춘 값.
 */
static int32 clampInt(const int32 value, const int32 low, const int32 high)
{
    int32 ret = value;
    if (ret > high) {
        ret = high;
    }
    if (ret < low) {
        ret = low;
    }
    return ret;
}

/**
 * @brief 목록의 오프셋과 항목 수로 스크롤 손잡이 사각형을 계산한다.
 *
 * 보이는 행의 비율로 높이를 구하고 트랙에 맞춰 최소 높이를 적용한다. 남은 트랙 높이에서 오프셋의
 * 비율에 해당하는 위치를 고른다.
 *
 * @param track 창 좌표로 표현한 트랙 사각형.
 * @param offset 첫 번째로 보이는 항목의 인덱스.
 * @param visible 화면에 보이는 행 수.
 * @param total 전체 항목 수.
 * @return 창 좌표의 손잡이 사각형. 스크롤할 항목 또는 유효한 트랙이 없으면 빈 사각형.
 */
static ExRect scrollThumbRect(const ExRect& track, const int32 offset,
                              const int32 visible, const int32 total)
{
    if ((visible <= 0) || (total <= visible) || (track.h <= 0)) {
        return ExRect(0, 0, 0, 0); // everything fits, no thumb
    }
    const int32 invisible = total - visible;
    const int32 min_h = ((track.h < thumb_min_h) ? track.h : thumb_min_h);
    const int32 th = clampInt(static_cast<int32>((static_cast<int64>(track.h) * visible) / total),
                             min_h, track.h);

    const int32 span = track.h - th;
    const int32 off = clampInt(offset, 0, invisible);
    const int32 ty = static_cast<int32>((static_cast<int64>(span) * off) / invisible);
    return ExRect(track.x, track.y + ty, track.w, th);
}

// Invert scrollThumbRect() using the same thumb height and window coordinates.
/**
 * @brief 손잡이의 세로 위치를 목록 오프셋으로 변환한다.
 *
 * 손잡이가 이동할 수 있는 구간으로 좌표를 제한하고, 구간 내 비율에 해당하는 오프셋을 가장 가까운
 * 정수로 계산한다.
 *
 * @param track 손잡이가 이동하는 트랙 사각형.
 * @param thumb 현재 손잡이 사각형. 높이로 이동 가능 범위를 계산한다.
 * @param thumb_top 창 기준 손잡이 윗변의 목표 좌표.
 * @param max_offset 목록이 허용하는 최대 오프셋.
 * @return 0부터 max_offset까지의 목록 오프셋. 이동 공간이 없으면 0.
 */
static int32 offsetFromThumbY(const ExRect& track, const ExRect& thumb,
                              const int64 thumb_top, const int32 max_offset)
{
    const int32 span = track.h - thumb.h;
    if (span <= 0) {
        return 0;
    }
    const int64 ty = std::clamp<int64>(thumb_top - track.y, 0, span);
    return static_cast<int32>(((ty * max_offset) + (span / 2)) / span);
}

/**
 * @brief 목록 바깥선과 빈 목록 안내를 그린다.
 *
 * 배경을 투명하게 그려 바깥의 모달 패널이 보이도록 한다. 항목 수가 0 이하이면 현재 언어의 안내를
 * 가운데 배치한다.
 *
 * @param canvas 목록이 그려질 캔버스.
 * @param wgtres 목록의 바깥 사각형을 제공하는 위젯 리소스.
 * @param damage 다시 그릴 영역.
 */
void WgtList::onDrawSelf(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage)
{
    ExCairo cr(canvas, damage);
    const ExCairo::Rect rc(wgtres->calcRect());

    // Use the enclosing popup panel as the list background.
    drawPane(cr, rc, 6., res.c.transparent, res.c.line);

    if (item_count <= 0) {
        drawText(cr, res.s.list_empty, rc, 15., res.c.fg_dim,
                 ExCairo::Center | ExCairo::VCenter);
    }
}

/**
 * @brief 목록의 가시 행에 해당하는 항목을 그린다.
 *
 * 가시 행 ID를 현재 오프셋에 더해 데이터 인덱스를 계산한다. 선택 인덱스와 같은 행에는 공용 선택
 * 모양을 적용한다.
 *
 * @param canvas 행이 그려질 캔버스.
 * @param wgtres 행 슬롯의 위치와 ID, 상태를 제공하는 위젯 리소스.
 * @param damage 다시 그릴 영역.
 */
void WgtList::onDrawRow(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage)
{
    ExCairo cr(canvas, damage);
    const int32 index = offset + wgtres->id;

    drawListRow(cr, wgtres, getItemText(index), (index == select));
}

/**
 * @brief 현재 오프셋을 나타내는 스크롤 트랙을 그린다.
 *
 * 목록 크기와 표시 행 수를 기준으로 손잡이를 계산한 뒤 공용 그리기 함수에 전달한다. 드래그 판정도
 * 같은 손잡이 계산을 사용한다.
 *
 * @param canvas 트랙이 그려질 캔버스.
 * @param wgtres 트랙의 위치와 크기를 제공하는 위젯 리소스.
 * @param damage 다시 그릴 영역.
 */
void WgtList::onDrawTrack(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage)
{
    ExCairo cr(canvas, damage);
    const ExRect rc(wgtres->calcRect());
    const ExRect thumb(scrollThumbRect(rc, offset, visible_rows, item_count));

    drawScrollBar(cr, ExCairo::Rect(rc), ExCairo::Rect(thumb));
}

/**
 * @brief 목록 내부의 행과 스크롤 위젯을 배치한다.
 *
 * 오른쪽에 위·아래 버튼과 트랙을 두고, 나머지 공간을 가시 행에 균등 배분한다. 행 높이는 이후 드래그
 * 거리에서 스크롤할 행 수를 계산하는 데 쓴다.
 *
 * @param widget 레이아웃을 요청한 위젯.
 * @param[in,out] cbinfo 레이아웃 콜백 정보. 처리 후 Ex_LayoutDone으로 표시한다.
 * @return 다른 레이아웃 리스너가 계속 처리할 수 있도록 Ex_Continue.
 */
uint32 WgtList::onLayout(ExWidget* widget, ExCbInfo* cbinfo)
{
    if (widget == this) {
        ExRect ar(0, 0, area.w, area.h);
        ar.inset(pane_inset, pane_inset);
        ExRect rc;

        // The right column holds the two buttons and the track between them.
        const int32 bar_x = (ar.x + ar.w) - bar_w;
        (void)btn_up.layout(rc.set(bar_x, ar.y, bar_w, bar_btn_h));
        (void)btn_down.layout(rc.set(bar_x, (ar.y + ar.h) - bar_btn_h,
                                     bar_w, bar_btn_h));
        (void)track.layout(rc.set(bar_x, ar.y + (bar_btn_h + gap), bar_w,
                                  ar.h - ((bar_btn_h + gap) * 2)));

        // The rows share what is left. row_h is kept so that a drag can turn
        // a pixel distance into a number of items.
        const int32 view_w = (ar.w - bar_w) - gap;
        row_h = (ar.h / visible_rows);
        for (int32 i = 0; i < visible_rows; ++i) {
            (void)rows[i].layout(rc.set(ar.x, ar.y + (row_h * i), view_w, row_h));
        }
    }
    cbinfo->subtype = Ex_LayoutDone;
    return Ex_Continue;
}

/**
 * @brief 행 입력을 클릭과 스크롤 제스처로 구분한다.
 *
 * 누르는 순간 포인터를 캡처하고 좌표와 시작 오프셋을 저장한다. 이동 거리가 한 행 이상이면 오프셋을
 * 움직이고, 놓을 때 캡처를 해제한다. 실제로 스크롤한 마우스 제스처와 빈 행은 선택을 건너뛴다.
 *
 * @param widget 입력을 받은 재사용 행 위젯.
 * @param cbinfo 단계별 포인터 이벤트와 창 기준 좌표를 포함한 정보.
 * @return 다른 리스너의 처리를 허용하는 Ex_Continue.
 */
uint32 WgtList::onRow(ExWidget* widget, ExCbInfo* cbinfo)
{
    LogViewCallback("WgtList::onRow", widget, *cbinfo);
    // A press on a row may start either of two gestures: a tap, which selects
    // the item, or a drag, which scrolls the list. The release only selects
    // when the pointer never travelled far enough to scroll, which is what
    // makes the list usable with a finger as well as with a mouse.
    if (cbinfo->type == Ex_CbButPress) {
        ExWindow* const window = getWindow();
        if (window != nullptr) {
            window->setCapture(widget);
        }
        drag_y = cbinfo->exmsg->pt.y;
        drag_offset = offset;
        drag_moved = false;
        return Ex_Continue;
    }
    if ((cbinfo->type == Ex_CbPtrMove) || (cbinfo->type == Ex_CbButRelease)) {
        ExWindow* const window = getWindow();
        if ((window != nullptr) && (window->getCapture() == widget)) {
            if ((row_h > 0) && ((cbinfo->exmsg->flag & PTR_CANCELLED) == 0U)) {
                const int32 steps = (drag_y - cbinfo->exmsg->pt.y) / row_h;
                drag_moved = drag_moved || (steps != 0);
                if (drag_moved) {
                    setOffset(drag_offset + steps);
                }
            }
            if (cbinfo->type == Ex_CbButRelease) {
                window->setCapture(nullptr);
            }
        }
        return Ex_Continue;
    }
    if (cbinfo->type != Ex_CbActivate) {
        return Ex_Continue; // repeat and release are not a click
    }
    if (drag_moved && cbinfo->exmsg != nullptr && cbinfo->exmsg->message == WM_LBUTTONUP) {
        drag_moved = false;
        return Ex_Continue; // the gesture scrolled, it selects nothing
    }
    if (widget->getFlags(Ex_Ghost) != 0U) {
        return Ex_Continue; // an empty row, past the end of the data
    }
    setSelect(offset + widget->id);
    return Ex_Continue;
}

/**
 * @brief 트랙 클릭과 손잡이 드래그를 처리한다.
 *
 * 손잡이를 누르면 처음 잡은 위치를 유지한다. 트랙의 빈 부분을 누르면 손잡이 가운데를 포인터에
 * 맞춘다. 캡처 중 유효한 이동은 스크롤 오프셋으로 변환하고 놓을 때 캡처를 해제한다.
 *
 * @param widget 스크롤 트랙 위젯.
 * @param cbinfo 누름, 이동, 놓기와 취소 상태를 담은 호출 정보.
 * @return 트랙을 처리한 뒤 Ex_Continue.
 */
uint32 WgtList::onTrack(ExWidget* widget, ExCbInfo* cbinfo)
{
    LogViewCallback("WgtList::onTrack", widget, *cbinfo);
    dprint(env.dp_evt, "%s: type=%u subtype=%u\n", _func_,
           cbinfo->type, cbinfo->subtype);
    ExWindow* const window = getWindow();
    if (window == nullptr) {
        return Ex_Continue;
    }
    const bool press = (cbinfo->type == Ex_CbButPress);
    if (!press) {
        if (window->getCapture() != widget) {
            return Ex_Continue;
        }
        if (cbinfo->type == Ex_CbButRelease) {
            window->setCapture(nullptr);
        } else if ((cbinfo->type != Ex_CbPtrMove) || (window->getPressed() != widget)) {
            return Ex_Continue;
        }
        if (((cbinfo->exmsg->flag & PTR_CANCELLED) != 0U) ||
            (cbinfo->exmsg->pt.y == thumb_y)) {
            return Ex_Continue;
        }
    }
    const ExRect rc(widget->calcRect());
    const ExRect thumb(scrollThumbRect(rc, offset, visible_rows, item_count));
    if (thumb.empty()) {
        return Ex_Continue;
    }
    const ExPoint& point = cbinfo->exmsg->pt;
    thumb_y = point.y;
    if (press) {
        window->setCapture(widget);
        if (thumb.contain(point)) {
            thumb_grip = point.y - thumb.y;
            return Ex_Continue;
        }
        thumb_grip = thumb.h / 2;
    }
    setOffset(offsetFromThumbY(rc, thumb, static_cast<int64>(point.y) - thumb_grip, maxOffset()));
    return Ex_Continue;
}

/**
 * @brief 아래 버튼에서 시작한 포인터 이동을 연속 스크롤로 전환한다.
 *
 * 처음 움직인 거리가 4픽셀에 도달하면 반복 타이머를 끄고 드래그를 시작한다. 그전까지 적용된 반복
 * 스크롤을 유지하며 취소 메시지는 무시한다.
 *
 * @param message 창 좌표와 취소 플래그를 제공하는 포인터 메시지.
 */
void WgtList::updateDownDrag(const ExMsg& message)
{
    if ((message.flag & PTR_CANCELLED) != 0U) {
        return;
    }
    const int64 delta = static_cast<int64>(message.pt.y) - down_press_y;
    constexpr int32 threshold = 4;
    if (!down_dragged && (delta > -threshold) && (delta < threshold)) {
        return;
    }

    const ExRect rc(track.calcRect());
    const ExRect thumb(scrollThumbRect(rc, offset, visible_rows, item_count));
    if (thumb.empty()) {
        return;
    }
    if (!down_dragged) {
        down_dragged = true;
        // Any line repeats before the drag stay applied. The drag takes over here.
        thumb_grip = down_press_y - thumb.y;
        ExApp::but_timer.stop();
    }
    setOffset(offsetFromThumbY(rc, thumb, static_cast<int64>(message.pt.y) - thumb_grip, maxOffset()));
}

/**
 * @brief 스크롤 버튼의 한 행 이동, 자동 반복, 아래 버튼 드래그를 처리한다.
 *
 * 위·아래 버튼은 클릭이나 반복에 따라 한 행씩 이동한다. 아래 버튼을 끌면 손잡이 이동으로 전환하며,
 * 드래그나 반복으로 처리된 놓기는 한 행 이동을 다시 실행하지 않는다.
 *
 * @param widget 입력 대상인 위 스크롤 버튼 또는 아래 스크롤 버튼.
 * @param cbinfo 활성화 단계와 반복 횟수, 포인터 메시지를 담은 호출 정보.
 * @return 버튼 처리를 마치고 Ex_Continue.
 */
uint32 WgtList::onButton(ExWidget* widget, ExCbInfo* cbinfo)
{
    LogViewCallback("WgtList::onButton", widget, *cbinfo);
    if (widget == &btn_down) {
        ExWindow* const window = getWindow();
        if (cbinfo->type == Ex_CbButPress) {
            down_dragged = false;
            down_press_y = cbinfo->exmsg->pt.y;
            if ((window != nullptr) && (maxOffset() > 0)) {
                window->setCapture(widget);
            }
        } else if ((cbinfo->type == Ex_CbPtrMove) || (cbinfo->type == Ex_CbButRelease)) {
            if ((window != nullptr) && (window->getCapture() == widget)) {
                if (window->getPressed() == widget) {
                    updateDownDrag(*cbinfo->exmsg);
                }
                if (cbinfo->type == Ex_CbButRelease) {
                    window->setCapture(nullptr);
                }
            }
        } else if (down_dragged &&
                   ((cbinfo->type == Ex_CbButRepeat) ||
                    ((cbinfo->type == Ex_CbActivate) && (cbinfo->exmsg != nullptr) &&
                     (cbinfo->exmsg->message == WM_LBUTTONUP)))) {
            return Ex_Continue;
        }
    }
    // Both the click and the auto repeat scroll by one line. The library
    // starts the repeat for every pressed widget, so holding the button down
    // keeps the list moving without a timer of our own.
    const bool step = (((cbinfo->type == Ex_CbActivate) && (cbinfo->subtype == 0U)) ||
                       (cbinfo->type == Ex_CbButRepeat));
    dprint(env.dp_evt, "%s: %s type=%u subtype=%u step=%d\n", _func_,
           widget->getName(), cbinfo->type, cbinfo->subtype, static_cast<int32>(step));
    if (!step) {
        return Ex_Continue;
    }
    if (widget == &btn_up) {
        scrollBy(-1);
    } else if (widget == &btn_down) {
        scrollBy(+1);
    } else {
        // not one of ours
    }
    return Ex_Continue;
}

/**
 * @brief 현재 오프셋을 기준으로 가시 행과 스크롤 트랙의 표시를 갱신한다.
 *
 * 각 행 슬롯을 현재 데이터 범위에 대응시킨다. 항목이 없는 슬롯은 Ex_Ghost로 표시하고 재사용 슬롯과
 * 트랙을 다시 그리도록 요청한다.
 */
void WgtList::updateRows()
{
    for (int32 i = 0; i < visible_rows; ++i) {
        const int32 index = offset + i;
        const bool has_item = ((index >= 0) && (index < item_count));
        // A row past the end of the data is marked Ex_Ghost: it is drawn
        // empty and its listener drops the activation.
        (void)rows[i].setFlags(Ex_Ghost, (has_item ? Ex_BitFalse : Ex_BitTrue));
        (void)rows[i].damage();
    }
    (void)track.damage();
}

/**
 * @brief 선택 인덱스를 목록의 CbSelect 리스너에 전달한다.
 *
 * 현재 선택값을 ExCbInfo의 subtype에 넣어 등록된 리스너가 목록 선택의 변경을 확인할 수 있게 한다.
 */
void WgtList::notifySelect()
{
    ExCbInfo ci(CbSelect, static_cast<uint32>(select));
    (void)invokeListener(CbSelect, &ci);
}

/**
 * @brief 목록이 표시할 문자열 표를 지정한다.
 *
 * 표의 포인터를 보관하고 첫 행 오프셋과 선택을 초기화한다. 호출자는 목록이 표시되는 동안 표와 각
 * 문자열을 유효하게 유지해야 한다.
 *
 * @param items 호출자가 소유한 문자열 포인터 배열. nullptr이면 빈 목록.
 * @param count 배열이 제공하는 항목 수.
 */
void WgtList::setItems(const char* const* const items, const int32 count)
{
#ifdef WIN32
    wheel_delta = 0;
#endif
    this->items = items;
    this->item_count = ((items != nullptr) ? count : 0);
    this->offset = 0;
    this->select = -1;
    updateRows();
    (void)damage();
}

/**
 * @brief 지정한 데이터 인덱스의 문자열을 읽는다.
 *
 * 배열 포인터와 인덱스 범위를 확인한 뒤 등록된 포인터를 돌려준다.
 *
 * @param index 전체 목록 안의 데이터 인덱스.
 * @return 등록된 항목의 문자열 포인터. 목록을 비웠거나 범위를 벗어나면 nullptr.
 */
const char* WgtList::getItemText(const int32 index) const
{
    if ((items == nullptr) || (index < 0) || (index >= item_count)) {
        return nullptr;
    }
    return items[index];
}

/**
 * @brief 목록에서 첫 번째로 보이는 항목을 바꾼다.
 *
 * 요청값을 0부터 maxOffset()까지 제한한다. 오프셋이 실제로 바뀌면 가시 행과 스크롤 트랙의 갱신을
 * 요청한다.
 *
 * @param off 첫 번째로 보일 항목의 요청 인덱스.
 */
void WgtList::setOffset(const int32 off)
{
    const int32 clamped = clampInt(off, 0, maxOffset());

    dprint(env.dp_evt, "%s: off=%d clamped=%d cur=%d max=%d\n", _func_,
           off, clamped, offset, maxOffset());
    if (clamped == offset) {
        return; // already there, repair nothing
    }
    offset = clamped;
    updateRows();
}

bool WgtList::scrollWheel(const ExMsg& message)
{
    if (!calcRect().contain(message.pt)) {
#ifdef WIN32
        wheel_delta = 0;
#endif
        return false;
    }

    int64 rows = message.lParam;
#ifdef WIN32
    if (message.message == WM_MOUSEWHEEL) {
        // Keep partial detents from high-resolution wheels. A positive delta scrolls up.
        const int32 delta = wheel_delta + GET_WHEEL_DELTA_WPARAM(message.wParam);
        wheel_delta = delta % WHEEL_DELTA;
        rows = -3 * (delta / WHEEL_DELTA);
    }
#endif
    if (rows != 0) {
        const int64 step = std::clamp<int64>(rows, -offset, maxOffset() - offset);
        scrollBy(static_cast<int32>(step));
    }
    return true;
}

/**
 * @brief 항목을 선택하고 선택한 행이 보이도록 스크롤한다.
 *
 * 인덱스를 데이터 범위로 제한하고, 실제 변경에만 CbSelect를 보낸다. 선택 항목이 가시 범위 밖에
 * 있으면 오프셋을 움직이며 범위 안이면 행 표시를 갱신한다.
 *
 * @param index 선택할 데이터 인덱스. 빈 목록은 선택 없음으로 처리한다.
 */
void WgtList::setSelect(const int32 index)
{
    const int32 clamped = ((item_count > 0) ? clampInt(index, 0, item_count - 1) : -1);

    if (clamped != select) {
        select = clamped;
        notifySelect();
    }
    // Scroll until the selected item is on screen. setOffset() repairs the
    // rows when it really moves, so the rows are repaired here when it does
    // not; that way one row leaves the selection and another takes it.
    if (select >= 0) {
        int32 want = offset;
        if (select < want) {
            want = select;
        }
        if (select >= (want + visible_rows)) {
            want = (select - visible_rows) + 1;
        }
        if (want != offset) {
            setOffset(want);
        } else {
            updateRows();
        }
    }
    dprint(env.dp_evt, "%s: select=%d offset=%d of %d\n", _func_,
           select, offset, item_count);
}

/**
 * @brief 현재 선택 위치를 상대적으로 이동한다.
 *
 * 목록이 비어 있으면 기존 상태를 유지한다. 첫 선택은 맨 위의 가시 항목에 두며, 이후 이동에는 지정한
 * 항목 수를 사용한다.
 *
 * @param delta 기존 선택에 더할 항목 수.
 */
void WgtList::moveSelect(const int32 delta)
{
    if (item_count <= 0) {
        return;
    }
    // With nothing selected yet the first step lands on the top visible item.
    setSelect((select < 0) ? offset : (select + delta));
}

/**
 * @brief 목록의 키보드 탐색을 처리한다.
 *
 * 방향키로 한 행, Page Up과 Page Down으로 가시 행 수만큼 이동하며 Home과 End로 첫 항목과 끝 항목을
 * 선택한다.
 *
 * @param vkey 눌린 키의 가상 키 코드.
 * @retval Ex_Break 목록 탐색 키를 처리했다.
 * @retval Ex_Continue 상위 팝업이 처리할 입력이다.
 */
uint32 WgtList::onKeyDown(const uint32 vkey)
{
    LogViewEvent("WgtList::onKeyDown", this, WM_KEYDOWN, vkey);
    uint32 ret = Ex_Break;

    switch (vkey) {
        case VK_UP:
            moveSelect(-1);
            break;
        case VK_DOWN:
            moveSelect(+1);
            break;
        case VK_PRIOR:
            moveSelect(-visible_rows);
            break;
        case VK_NEXT:
            moveSelect(+visible_rows);
            break;
        case VK_HOME:
            setSelect(0);
            break;
        case VK_END:
            setSelect(item_count - 1);
            break;
        default:
            ret = Ex_Continue; // not ours, let the dialog see it
            break;
    }
    return ret;
}

/**
 * @brief 스크롤 목록의 고정 행 슬롯과 조작 위젯을 초기화한다.
 *
 * 가시 행 수만큼 슬롯을 만들고, 트랙 및 두 스크롤 버튼에 그리기와 이벤트 콜백을 연결한다. 각 슬롯의
 * ID는 데이터 위치를 계산하는 데 사용한다.
 *
 * @param parent 목록을 붙일 부모 위젯.
 */
void WgtList::init(ExWidget* const parent)
{
    (void)ExWidget::init(parent, "WgtList", nullptr);

    drawFunc = ExDrawFunc(this, &WgtList::onDrawSelf);
    addListener(this, &WgtList::onLayout, Ex_CbLayout);

    for (int32 i = 0; i < visible_rows; ++i) {
        char name[32];
        (void)snprintf(&name[0], sizeof(name), "row_%d", i);
        (void)rows[i].init(this, &name[0], nullptr);
        rows[i].id = i;
        rows[i].drawFunc = ExDrawFunc(this, &WgtList::onDrawRow);
        rows[i].addListener(this, &WgtList::onRow, Ex_CbActivate);
        // No Ex_FocusRender and no focus: the dialog keeps the focus on its
        // buttons and drives the selection with the arrow keys instead.
        (void)rows[i].setFlags(Ex_Selectable | Ex_AutoHighlight);
    }

    (void)track.init(this, "track", nullptr);
    track.drawFunc = ExDrawFunc(this, &WgtList::onDrawTrack);
    track.addListener(this, &WgtList::onTrack, Ex_CbActivate);
    (void)track.setFlags(Ex_Selectable);

    (void)btn_up.init(this, "list_up", res.s.scroll_up, 0);
    btn_up.addListener(this, &WgtList::onButton, Ex_CbActivate);

    (void)btn_down.init(this, "list_down", res.s.scroll_down, 0);
    btn_down.addListener(this, &WgtList::onButton, Ex_CbActivate);
}

} // namespace demo2
