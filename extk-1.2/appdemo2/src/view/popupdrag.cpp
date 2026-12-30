/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "../osal/osal.h"
#include "popupdrag.h"
#include <algorithm>
#include "../message.h"

namespace demo2 {

static constexpr int32 title_height = 48;

/**
 * @brief 모달 오버레이에 제목 드래그 콜백을 연결한다.
 *
 * 활성화 리스너를 통해 누름, 이동, 놓기 이벤트를 받아 같은 오버레이의 표시 위치를 갱신한다.
 *
 * @param overlay 제목 영역을 포함하는 모달 오버레이.
 */
bool PopupDrag::init(ExWidget& overlay)
{
    return overlay.addListener(pointerListener, Ex_CbActivate);
}

/**
 * @brief 현재 뷰포트 안에 모달 패널을 배치한다.
 *
 * 안쪽 여백과 패널 최대 크기를 적용한다. 중앙 위치에 드래그 오프셋을 더하고, 크기가 달라져도 패널이
 * 뷰포트 안에 들어오도록 오프셋을 조정한다.
 *
 * @param viewport 오버레이의 내부 크기.
 * @param max_width 패널 최대 너비.
 * @param max_height 패널 최대 높이.
 * @param margin 패널 크기를 계산할 때 사용하는 최소 여백.
 * @return 오버레이 좌표계에서 계산한 패널 사각형.
 */
ExRect PopupDrag::layout(const ExSize& viewport, const int32 max_width,
                        const int32 max_height, const int32 margin) noexcept
{
    const int32 width = std::clamp(viewport.w - 2 * margin, 0, max_width);
    const int32 height = std::clamp(viewport.h - 2 * margin, 0, max_height);
    const int32 span_x = viewport.w - width;
    const int32 span_y = viewport.h - height;
    const int32 center_x = span_x / 2;
    const int32 center_y = span_y / 2;
    offset.x = std::clamp(offset.x, -center_x, span_x - center_x);
    offset.y = std::clamp(offset.y, -center_y, span_y - center_y);
    return pane.set(center_x + offset.x, center_y + offset.y, width, height);
}

/**
 * @brief 잡은 위치를 유지하면서 패널을 포인터 방향으로 움직인다.
 *
 * 윈도우 좌표에서 오버레이 원점과 잡은 지점의 오프셋을 뺀 뒤 패널의 이동 범위로 제한한다. 위치가 바뀌면
 * 패널과 자식 위젯을 함께 옮기고 이동 전후의 영역을 갱신한다.
 *
 * @param widget 패널을 보유한 오버레이 위젯.
 * @param pointer 윈도우 기준 포인터 좌표.
 */
void PopupDrag::movePane(ExWidget& widget, const ExPoint& pointer)
{
    const ExRect bounds(widget.calcRect());
    const int32 span_x = widget.area.w - pane.w;
    const int32 span_y = widget.area.h - pane.h;
    const int64 x = static_cast<int64>(pointer.x) - bounds.x - grab.x;
    const int64 y = static_cast<int64>(pointer.y) - bounds.y - grab.y;
    const ExPoint next(static_cast<int32>(std::clamp<int64>(x, 0, span_x)),
                       static_cast<int32>(std::clamp<int64>(y, 0, span_y)));
    if (next != pane.u.pt) {
        const ExPoint delta = next - pane.u.pt;
        ExBox previous(pane);
        previous.move(bounds.u.pt);
        previous.inset(-1, -1); // Include the outer half of the panel stroke.
        ExBox repair(previous);
        repair.move(delta);
        // A diagonal overlap can split the title glyphs across clip bands.
        // Keep one clip for overlapping panels and skip the gap on long moves.
        if (ExBox::isIntersect(previous, repair)) {
            repair.join(previous);
        } else {
            (void)widget.damage(previous);
        }
        (void)widget.damage(repair);

        offset.set(next.x - span_x / 2, next.y - span_y / 2);
        pane.u.pt = next;
        // The scrim stays fixed. Each direct child moves with the panel.
        for (auto* child = widget.getChildHead(); child; child = child->getBroNext()) {
            if (child->isFlagVisible()) {
                child->setPos(child->area.u.pt + delta);
            }
        }
    }
}

/**
 * @brief 제목에서 시작한 드래그의 포인터 캡처를 관리한다.
 *
 * 제목 영역을 누르면 잡은 위치를 저장한다. 캡처 중 이동과 놓기는 패널 위치에 반영하며, 취소된
 * 입력은 위치를 유지한 채 놓기에서 캡처를 해제한다.
 *
 * @param widget 이벤트를 받은 모달 오버레이.
 * @param info 포인터 이벤트 종류와 윈도우 좌표를 포함한 호출 정보.
 * @return 다른 리스너가 이벤트를 계속 처리할 수 있도록 Ex_Continue.
 */
uint32 PopupDrag::onPointer(ExWidget* widget, ExCbInfo* info)
{
    LogViewCallback("PopupDrag::onPointer", widget, *info);
    ExWindow* const window = widget->getWindow();
    if (window == nullptr) {
        return Ex_Continue;
    }
    if (info->type == Ex_CbButPress) {
        const ExRect bounds(widget->calcRect());
        const ExRect title(bounds.x + pane.x, bounds.y + pane.y, pane.w,
                           std::min(title_height, pane.h));
        if (title.contain(info->exmsg->pt)) {
            grab = info->exmsg->pt - title.u.pt;
            window->setCapture(widget);
        }
    } else if ((window->getCapture() == widget) &&
               ((info->type == Ex_CbPtrMove) || (info->type == Ex_CbButRelease))) {
        if ((info->exmsg->flag & PTR_CANCELLED) == 0U) {
            movePane(*widget, info->exmsg->pt);
        }
        if (info->type == Ex_CbButRelease) {
            window->setCapture(nullptr);
        }
    }
    return Ex_Continue;
}

} // namespace demo2
