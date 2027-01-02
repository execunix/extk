/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "../demo_gl.h"
#include "../osal/osal.h"
#include "wgtbutton.h"
#include "drawing.h"

namespace demo2 {

/**
 * @brief 버튼의 상태와 현재 라벨을 그린다.
 *
 * 손상 영역으로 DemoGl 클립을 설정하고, 상태 플래그에 따른 테두리와 색상 선택을 공용 그리기 함수에
 * 맡긴다.
 *
 * @param canvas 버튼을 그릴 캔버스.
 * @param wgtres 버튼의 배치와 상태 플래그를 제공하는 리소스.
 * @param damage 다시 그릴 영역.
 */
void WgtButton::onDraw(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage)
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
        drawButton(gl, wgtres, getText().c_str(), 15., caption.get());
    } catch (...) {
        gl.restoreDraw();
        throw;
    }
    gl.restoreDraw();
}

uint32 WgtButton::init(ExWidget* parent, const char* name, const char* text, int32 id)
{
    const uint32 result = ExButton::init(parent, name, text, id);
    if (result == 0U) caption = std::make_unique<AppTextCache>();
    drawFunc = ExDrawFunc(this, &WgtButton::onDraw);
    return result;
}

} // namespace demo2
