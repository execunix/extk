/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __popupdrag_h__
#define __popupdrag_h__

#include <ex2.h>

namespace demo2 {

/** @brief 모달 오버레이의 제목 드래그와 패널 위치를 관리한다. */
class PopupDrag {
private:
    ExRect pane{0, 0, 0, 0};
    ExPoint offset{0};
    ExPoint grab{0};

    uint32 onPointer(ExWidget* widget, ExCbInfo* info);
    ExCallback pointerListener{this, &PopupDrag::onPointer};
    void movePane(ExWidget& widget, const ExPoint& pointer);

public:
    [[nodiscard]] bool init(ExWidget& overlay);
    void reset() noexcept { offset.set(0, 0); }
    ExRect layout(const ExSize& viewport, int32 max_width, int32 max_height, int32 margin = 0) noexcept;
    ExRect rect() const noexcept { return pane; }
};

} // namespace demo2

#endif//__popupdrag_h__
