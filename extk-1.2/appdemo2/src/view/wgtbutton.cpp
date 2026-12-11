//
// Copyright (C) 2025 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//

#include "../osal/osal.h"
#include "wgtbutton.h"
#include "drawing.h"

namespace demo2 {

/**
 * @brief 버튼의 상태와 현재 라벨을 그린다.
 *
 * 손상 영역으로 Cairo 클립을 설정하고, 상태 플래그에 따른 테두리와 색상 선택을 공용 그리기 함수에
 * 맡긴다.
 *
 * @param canvas 버튼을 그릴 캔버스.
 * @param wgtres 버튼의 배치와 상태 플래그를 제공하는 리소스.
 * @param damage 다시 그릴 영역.
 */
void WgtButton::onDraw(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage)
{
    ExCairo cr(canvas, damage);
    drawButton(cr, wgtres, &text[0], 15.);
}

/**
 * @brief 버튼에 표시할 문자열을 복사한다.
 *
 * 고정 크기 버퍼의 한 바이트를 문자열 종료 문자에 남기고 라벨을 저장한 뒤 버튼 갱신을 요청한다.
 *
 * @param str 복사할 널 종료 문자열.
 */
void WgtButton::setText(const char* const str)
{
    (void)exstrncpy(&text[0], str, sizeof(text) - 1UL);
    text[sizeof(text) - 1UL] = '\0';
    (void)damage();
}

/**
 * @brief 표시와 포커스 판정에 쓰는 비활성 상태를 바꾼다.
 *
 * Ex_Ghost 플래그를 조정하고 다시 그리도록 표시한다. 활성화 리스너는 비활성 버튼에서 원하는 동작을
 * 거르도록 isEnabled()를 확인할 수 있다.
 *
 * @param enable 활성 상태이면 true.
 */
void WgtButton::setEnabled(const bool enable)
{
    (void)setFlags(Ex_Ghost, (enable ? Ex_BitFalse : Ex_BitTrue));
    (void)damage();
}

/**
 * @brief 버튼 위젯을 초기화하고 공용 그리기 함수를 연결한다.
 *
 * 이름과 초기 라벨, 콜백에서 사용할 ID를 저장한다. 포인터 선택과 강조, 포커스 갱신에 필요한
 * 플래그를 설정하고 위치 지정은 부모 레이아웃에 맡긴다.
 *
 * @param parent 버튼을 붙일 부모 위젯.
 * @param name 위젯 트리에 등록할 이름.
 * @param text 처음 표시할 널 종료 문자열.
 * @param id 호출자가 동작을 식별하는 데 사용할 값.
 * @return ExWidget::init()이 돌려준 상태 코드.
 */
uint32 WgtButton::init(ExWidget* const parent, const char* const name,
                       const char* const text, const int32 id)
{
    const uint32 ret = ExWidget::init(parent, name, nullptr);

    (void)exstrncpy(&this->text[0], text, sizeof(this->text) - 1UL);
    this->text[sizeof(this->text) - 1UL] = '\0';
    this->id = id;

    // Ex_Selectable    - take the pointer and the key events
    // Ex_AutoHighlight - set Ex_PtrEntered and repair on enter and leave
    // Ex_FocusRender   - repair when the focus comes and goes
    (void)setFlags(Ex_Selectable | Ex_AutoHighlight | Ex_FocusRender);

    drawFunc = ExDrawFunc(this, &WgtButton::onDraw);
    return ret;
}

} // namespace demo2
