// SPDX-License-Identifier: GPL-2.0+

#ifndef _popupdrag_h_
#define _popupdrag_h_

#include <ex.h>

namespace demo2 {

/** @brief 모달 오버레이의 제목 드래그와 패널 위치를 관리한다. */
class PopupDrag {
private:
    ExRect pane{0, 0, 0, 0};
    ExPoint offset{0};
    ExPoint grab{0};

    uint32 onPointer(ExWidget* widget, ExCbInfo* info);
    void movePane(ExWidget& widget, const ExPoint& pointer);

public:
    void init(ExWidget& overlay);
    void reset(ExWindow& window);
    ExRect layout(const ExSize& viewport, int32 max_width, int32 max_height, int32 margin = 0);
    ExRect rect() const { return pane; }
};

} // namespace demo2

#endif // _popupdrag_h_
