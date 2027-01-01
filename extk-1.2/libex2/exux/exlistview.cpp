/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exlistview.h"
#include "extextdraw_p.h"
#include "exlist_p.h"
#include <exapp.h>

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
static int32 exClampInt(const int32 value, const int32 low, const int32 high) noexcept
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
 * @param track 윈도우 좌표로 표현한 트랙 사각형.
 * @param offset 첫 번째로 보이는 항목의 인덱스.
 * @param visible 화면에 보이는 행 수.
 * @param total 전체 항목 수.
 * @return 윈도우 좌표의 손잡이 사각형. 스크롤할 항목 또는 유효한 트랙이 없으면 빈 사각형.
 */
static ExRect exScrollThumbRect(const ExRect& track, const int32 offset,
                                const int32 visible, const int32 total) noexcept
{
    if ((visible <= 0) || (total <= visible) || (track.h <= 0)) {
        return ExRect(0, 0, 0, 0); // everything fits, no thumb
    }
    const int32 invisible = total - visible;
    const int32 min_h = ((track.h < thumb_min_h) ? track.h : thumb_min_h);
    const int32 th = exClampInt(static_cast<int32>((static_cast<int64>(track.h) * visible) / total),
                               min_h, track.h);

    const int32 span = track.h - th;
    const int32 off = exClampInt(offset, 0, invisible);
    const int32 ty = static_cast<int32>((static_cast<int64>(span) * off) / invisible);
    return ExRect(track.x, track.y + ty, track.w, th);
}

// Invert exScrollThumbRect() using the same thumb height and window coordinates.
/**
 * @brief 손잡이의 세로 위치를 목록 오프셋으로 변환한다.
 *
 * 손잡이가 이동할 수 있는 구간으로 좌표를 제한하고, 구간 내 비율에 해당하는 오프셋을 가장 가까운
 * 정수로 계산한다.
 *
 * @param track 손잡이가 이동하는 트랙 사각형.
 * @param thumb 현재 손잡이 사각형. 높이로 이동 가능 범위를 계산한다.
 * @param thumb_top 윈도우 기준 손잡이 윗변의 목표 좌표.
 * @param max_offset 목록이 허용하는 최대 오프셋.
 * @return 0부터 max_offset까지의 목록 오프셋. 이동 공간이 없으면 0.
 */
static int32 exOffsetFromThumbY(const ExRect& track, const ExRect& thumb,
                                const int64 thumb_top, const int32 max_offset) noexcept
{
    const int32 span = track.h - thumb.h;
    if (span <= 0) {
        return 0;
    }
    const int64 ty = std::clamp<int64>(thumb_top - track.y, 0, span);
    return static_cast<int32>(((ty * max_offset) + (span / 2)) / span);
}

ExRect ExListView::thumbRect() const noexcept
{
    return exScrollThumbRect(track.calcRect(), offset, visible_rows, item_count);
}

struct ExListView::RowCache : ExTextRowCache<ExTextLayout> {};

void ExListView::clearRowCache() noexcept
{
    rowCache.reset();
}

void ExListView::drawRow(ExCanvas* canvas, const ExWgtRes* row, const ExRegion* damage)
{
    const int32 index = offset + row->id;
    const ExRect rc = row->calcRect();
    const bool active = index == select;
    const char* const text = getItemText(index);
    ExglCtx& gl = canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
    gl.clip(damage);
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
    try {
#endif
        gl.fill_rect_rgba(rc, ExglCtx::Color(.12, active ? .34 : .14, active ? .63 : .17));
        if (!text || !*text) return gl.restoreDraw();
        const ExRes& resources = resourceScope ? *resourceScope : ExRes::get();
        auto* const gff = resources.font(rowStyle.font);
        if (!gff) return gl.restoreDraw();
        const double size = rowStyle.size > 0 ? rowStyle.size : 14.;
        gl.set_font(gff, size);
        if (!rowCache) rowCache = std::make_shared<RowCache>();
        const std::string_view value(text);
        auto* const slot = rowCache->slot(index, std::min(visible_rows, item_count), value);
        exWithTextLine(&gl, value, slot, gff, size, [&](const ExTextLayout& line) {
            // Preserve the native baseline unless an explicit size needs font metrics.
            const double baseline = rowStyle.size > 0
                ? line.align(&gl, ExglCtx::Rect(rc), ExglText::Left | ExglText::VCenter).y
                : rc.y + rc.h * .5 + 5.;
            const auto color = ExBasic::toColor(rowStyle.color ? rowStyle.color : 0xffffffffU);
            gl.set_source_rgba(color.r, color.g, color.b, color.a);
            line.draw(&gl, rc.x + 4., baseline);
        });
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
    } catch (...) {
        gl.restoreDraw();
        throw;
    }
#endif
    gl.restoreDraw();
}

void ExListView::drawTrack(ExCanvas* canvas, const ExWgtRes* widget, const ExRegion* damage)
{
    ExglCtx& gl = canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
    gl.clip(damage);
    const ExRect rc = widget->calcRect();
    gl.fill_rect_rgba(rc, ExglCtx::Color(.17, .19, .21));
    gl.fill_rect_rgba(thumbRect(), ExglCtx::Color(.6, .65, .7));
    gl.restoreDraw();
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
uint32 ExListView::onLayout(ExWidget* widget, ExCbInfo* cbinfo)
{
    if (widget == this) {
        ExRect ar(0, 0, area.w, area.h);
        ar.inset(std::min(pane_inset, ar.w / 2), std::min(pane_inset, ar.h / 2));
        ExRect rc;

        // The right column holds the two buttons and the track between them.
        const int32 bar_x = ar.x + std::max(0, ar.w - bar_w);
        const int32 buttonH = std::min(bar_btn_h, std::max(0, ar.h / 2));
        const int32 trackY = std::min(buttonH + gap, ar.h / 2);
        (void)btn_up.layout(rc.set(bar_x, ar.y, bar_w, buttonH));
        (void)btn_down.layout(rc.set(bar_x, (ar.y + ar.h) - buttonH,
                                     bar_w, buttonH));
        (void)track.layout(rc.set(bar_x, ar.y + trackY, bar_w,
                                  ar.h - 2 * trackY));

        // The rows share what is left. row_h is kept so that a drag can turn
        // a pixel distance into a number of items.
        const int32 view_w = std::max(0, ar.w - bar_w - gap);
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
 * @param cbinfo 단계별 포인터 이벤트와 윈도우 기준 좌표를 포함한 정보.
 * @return 다른 리스너의 처리를 허용하는 Ex_Continue.
 */
uint32 ExListView::onRow(ExWidget* widget, ExCbInfo* cbinfo)
{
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
            if ((row_h > 0) && ((cbinfo->exmsg->flag & Ex_PtrCancelled) == 0U)) {
                const int64 steps = (static_cast<int64>(drag_y) - cbinfo->exmsg->pt.y) / row_h;
                drag_moved = drag_moved || (steps != 0);
                if (drag_moved) {
                    setOffset(static_cast<int32>(std::clamp<int64>(static_cast<int64>(drag_offset) + steps, 0, maxOffset())));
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
uint32 ExListView::onTrack(ExWidget* widget, ExCbInfo* cbinfo)
{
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
        if (((cbinfo->exmsg->flag & Ex_PtrCancelled) != 0U) ||
            (cbinfo->exmsg->pt.y == thumb_y)) {
            return Ex_Continue;
        }
    }
    const ExRect rc(widget->calcRect());
    const ExRect thumb(exScrollThumbRect(rc, offset, visible_rows, item_count));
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
    setOffset(exOffsetFromThumbY(rc, thumb, static_cast<int64>(point.y) - thumb_grip, maxOffset()));
    return Ex_Continue;
}

/**
 * @brief 아래 버튼에서 시작한 포인터 이동을 연속 스크롤로 전환한다.
 *
 * 처음 움직인 거리가 4픽셀에 도달하면 반복 타이머를 끄고 드래그를 시작한다. 그전까지 적용된 반복
 * 스크롤을 유지하며 취소 메시지는 무시한다.
 *
 * @param message 윈도우 좌표와 취소 플래그를 제공하는 포인터 메시지.
 */
void ExListView::updateDownDrag(const ExMsg& message)
{
    if ((message.flag & Ex_PtrCancelled) != 0U) {
        return;
    }
    const int64 delta = static_cast<int64>(message.pt.y) - down_press_y;
    constexpr int32 threshold = 4;
    if (!down_dragged && (delta > -threshold) && (delta < threshold)) {
        return;
    }

    const ExRect rc(track.calcRect());
    const ExRect thumb(exScrollThumbRect(rc, offset, visible_rows, item_count));
    if (thumb.empty()) {
        return;
    }
    if (!down_dragged) {
        down_dragged = true;
        // Any line repeats before the drag stay applied. The drag takes over here.
        thumb_grip = down_press_y - thumb.y;
        ExApp::but_timer.stop();
    }
    setOffset(exOffsetFromThumbY(rc, thumb, static_cast<int64>(message.pt.y) - thumb_grip, maxOffset()));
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
uint32 ExListView::onButton(ExWidget* widget, ExCbInfo* cbinfo)
{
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
void ExListView::updateRows()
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
void ExListView::notifySelect()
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
void ExListView::setItems(const char* const* const items, const int32 count)
{
    clearRowCache();
    model = nullptr;
    this->items = items;
    this->item_count = (items ? std::max(0, count) : 0);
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
const char* ExListView::getItemText(const int32 index) const
{
    if (index < 0 || index >= item_count) {
        return nullptr;
    }
    return model ? model->text(index) : items[index];
}

/**
 * @brief 목록에서 첫 번째로 보이는 항목을 바꾼다.
 *
 * 요청값을 0부터 maxOffset()까지 제한한다. 오프셋이 실제로 바뀌면 가시 행과 스크롤 트랙의 갱신을
 * 요청한다.
 *
 * @param off 첫 번째로 보일 항목의 요청 인덱스.
 */
void ExListView::setOffset(const int32 off)
{
    const int32 clamped = exClampInt(off, 0, maxOffset());

    if (clamped == offset) {
        return; // already there, repair nothing
    }
    offset = clamped;
    updateRows();
}

/**
 * @brief 항목을 선택하고 선택한 행이 보이도록 스크롤한다.
 *
 * 인덱스를 데이터 범위로 제한하고, 실제 변경에만 CbSelect를 보낸다. 선택 항목이 가시 범위 밖에
 * 있으면 오프셋을 움직이며 범위 안이면 행 표시를 갱신한다.
 *
 * @param index 선택할 데이터 인덱스. 빈 목록은 선택 없음으로 처리한다.
 */
void ExListView::setSelect(const int32 index)
{
    const int32 clamped = ((item_count > 0) ? exClampInt(index, 0, item_count - 1) : -1);

    const int32 previous = select;
    select = clamped;
    // A scroll exposes different data in every slot. Otherwise only the
    // previous and new selection can have changed appearance.
    if (select >= 0) {
        const int32 want = static_cast<int32>(exListVisibleOffset(offset, select, visible_rows));
        if (want != offset) {
            setOffset(want);
        } else if (previous != select && visible_rows > 0) {
            if (previous >= offset && previous - offset < visible_rows) (void)rows[previous - offset].damage();
            (void)rows[select - offset].damage();
        }
    }
    if (previous != select) {
        notifySelect(); // listeners see the final offset and may close the view
    }
}

/**
 * @brief 현재 선택 위치를 상대적으로 이동한다.
 *
 * 목록이 비어 있으면 기존 상태를 유지한다. 첫 선택은 맨 위의 가시 항목에 두며, 이후 이동에는 지정한
 * 항목 수를 사용한다.
 *
 * @param delta 기존 선택에 더할 항목 수.
 */
void ExListView::moveSelect(const int32 delta)
{
    setSelect(exListStep(select, offset, item_count, delta));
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
uint32 ExListView::onKeyDown(const uint32 vkey)
{
    const auto next = exListNavigate(vkey, select, offset, item_count, visible_rows);
    if (!next) {
        return Ex_Continue;
    }
    setSelect(*next);
    return Ex_Break;
}

void ExListView::scrollBy(int32 delta)
{
    setOffset(static_cast<int32>(std::clamp<int64>(static_cast<int64>(offset) + delta, 0, maxOffset())));
}

void ExListView::setModel(const ExListModel* source)
{
    model = source;
    items = nullptr;
    item_count = 0;
    offset = 0;
    select = -1;
    refresh();
}

void ExListView::refresh()
{
    clearRowCache();
    if (model) {
        item_count = std::max(0, model->rowCount());
    }
    const int32 previous = select;
    select = exListSelection(select, item_count);
    offset = std::min(offset, maxOffset());
    updateRows();
    damage();
    if (select != previous) {
        notifySelect();
    }
}

uint32 ExListView::init(ExWidget* parent, const char* name, int32 visibleRows)
{
    if (!getFlags(Ex_Destroyed)) return 1U;
    const uint32 status = ExWidget::init(parent, name, nullptr);
    if (status != 0U) return status;
    // Detach partially initialized children on a rejected name or failed link.
    struct Rollback {
        ExListView* view;
        ~Rollback() { if (view) (void)view->destroy(); }
    } rollback{this};
    clearRowCache();
    resourceScope = ExBasic::inheritedResources(parent);
    visible_rows = std::max(1, visibleRows);
    rows = std::make_unique<ExWidget[]>(visible_rows);
    for (int32 i = 0; i < visible_rows; ++i) {
        char label[32];
        std::snprintf(label, sizeof(label), "row_%d", i);
        if (rows[i].init(this, label, nullptr) != 0U) return 1U;
        rows[i].id = i;
        rows[i].drawFunc = ExDrawFunc(this, &ExListView::drawRow);
        if (!rows[i].link(this, &ExListView::onRow, Ex_CbActivate).linked()) return 1U;
        rows[i].setFlags(Ex_Selectable | Ex_AutoHighlight);
    }
    if (track.init(this, "track", nullptr) != 0U) return 1U;
    track.drawFunc = ExDrawFunc(this, &ExListView::drawTrack);
    if (!track.link(this, &ExListView::onTrack, Ex_CbActivate).linked()) return 1U;
    track.setFlags(Ex_Selectable);
    if (btn_up.init(this, "list_up", "^") != 0U) return 1U;
    if (btn_down.init(this, "list_down", "v") != 0U) return 1U;
    if (!btn_up.link(this, &ExListView::onButton, Ex_CbActivate).linked()) return 1U;
    if (!btn_down.link(this, &ExListView::onButton, Ex_CbActivate).linked()) return 1U;
    // An owner-supplied callback stays registered across destroy() and init().
    if (!layoutListener.registered() && !addListener(layoutListener, Ex_CbLayout)) return 1U;
    updateRows();
    rollback.view = nullptr;
    return 0U;
}
