from core import *
sec('widget','ExWidget 위젯')
P('widget/create','ExWidget::create(), ExWidget::init()','위젯을 만들어 부모에 붙입니다','exwidget.h','''
#include "ex.h"

static ExWidget* ExWidget::create(ExWidget* parent, const char* name = nullptr,
                                  const ExRect* area = nullptr);
uint32 ExWidget::init(ExWidget* parent, const char* name = nullptr,
                      const ExRect* area = nullptr);
''',[('parent','부모 위젯입니다. `nullptr`이면 어디에도 붙이지 않습니다.'),('name','디버그용 이름입니다. 내부에 복사합니다. `nullptr`이면 객체 주소를 이름으로 씁니다.'),('area','부모 기준의 위치와 크기입니다. `nullptr`이면 (0, 0, 0, 0)입니다.')],'''
`create()`는 위젯을 새로 할당하고 부모의 맨 앞(마지막 자식)에 붙입니다. 이렇게 만든 위젯은 파괴한 뒤 라이브러리가 해제합니다. `init()`은 정적 변수나 파생 클래스로 직접 만든 위젯을 초기화하며, 메모리는 만든 쪽에서 관리합니다.

새 위젯은 표시 상태이고 다음 `render()`에서 그려집니다. 모양은 `drawFunc`, 동작은 `addListener()`로 정합니다.
''','- `create()`: 새 위젯의 포인터입니다.\n- `init()`: 항상 0입니다.',None,'''
static void drawBox(void*, ExCanvas* canvas, const ExWgtRes* wgt,
                    const ExRegion* damage) {
    ExCairo cr(canvas, damage);
    const bool hot = (wgt->getFlags(Ex_PtrEntered) != 0U);
    cr.fill_rect_rgba(ExCairo::Rect(wgt->calcRect()),
                      hot ? ExCairo::Color(.9, .5, .1) : ExCairo::Color(.4, .4, .4));
}

ExWidget* createButton(ExWidget* parent, const ExRect& area) {
    ExWidget* btn = ExWidget::create(parent, "button", &area);
    btn->setFlags(Ex_Selectable | Ex_AutoHighlight);
    btn->drawFunc = ExDrawFunc(drawBox, (void*)nullptr);
    return btn;
}
''',G,['`drawFunc`를 지정하지 않으면 릴리스 빌드에서는 아무것도 그리지 않습니다. 디버그 빌드의 라이브러리는 확인용 테두리를 그립니다.'],['widget/destroy','widget/addlistener','widget/flags','widget/attach'])

P('widget/destroy','ExWidget::destroy()','위젯과 하위 위젯을 파괴합니다','exwidget.h','''
#include "ex.h"

virtual uint32 ExWidget::destroy();
''',[],'''
위젯을 트리에서 떼어 내고 `Ex_Destroyed`로 표시합니다. 하위 위젯도 함께 파괴하며, 가장 깊고 앞에 있는 위젯부터 처리합니다. 각 위젯의 `Ex_CbDestroyed` 리스너를 호출하므로 사용자 데이터는 여기서 정리합니다.

포커스를 가지고 있었다면 포커스는 부모로 넘어갑니다. `detachParent()`로 떼어 낸 위젯에도 호출할 수 있습니다. `create()`로 만든 위젯의 메모리는 메인 루프가 다음에 `ExApp::collect()`를 실행할 때 해제합니다.
''','- 0: 파괴했습니다.\n- 1: 이미 파괴된 위젯입니다.',None,'''
struct ItemData { int32 count; };

static uint32 onDestroyed(void* data, ExWidget*, ExCbInfo*) {
    delete static_cast<ItemData*>(data);
    return Ex_Continue;
}

ExWidget* createItem(ExWidget* parent, const ExRect& area) {
    ExWidget* item = ExWidget::create(parent, "item", &area);
    item->addListener(onDestroyed, (void*)new ItemData(), Ex_CbDestroyed);
    return item;
}
''',G,['`Ex_CbDestroyed`를 받을 때는 이미 부모와 분리된 상태라 `getParent()`와 `getWindow()`가 `nullptr`입니다.','위젯을 가리키는 포인터나 타이머가 남지 않도록 함께 정리하세요.'],['app/collect','window/destroy','widget/detach','timer/stop'])

P('widget/attach','ExWidget::attachTail(), ExWidget::attachHead()','위젯을 자식으로 붙입니다','exwidget.h','''
#include "ex.h"

void ExWidget::attachTail(ExWidget* child);
void ExWidget::attachHead(ExWidget* child);
''',[('child','붙일 위젯입니다. `nullptr`이면 아무 일도 하지 않습니다.')],'''
`attachTail()`은 자식 중 맨 앞에, `attachHead()`는 맨 뒤에 놓습니다. 맨 앞의 위젯이 가장 나중에 그려지고 입력을 먼저 받습니다. `child`가 다른 부모에 붙어 있으면 먼저 떼어 냅니다. 하위 위젯은 함께 이동합니다.

`create()`는 내부에서 `attachTail()`을 사용합니다.
''','없습니다.',None,'''
void moveToPanel(ExWidget* panel, ExWidget* wgt) {
    panel->attachTail(wgt);
    wgt->setArea(ExRect(0, 0, wgt->area.w, wgt->area.h)); // 다시 그리도록 표시
}
''',G,['떼어 냈던 위젯을 다시 붙이는 것만으로는 화면에 나타나지 않습니다. 예제처럼 `setArea()`를 호출해 영역을 다시 계산하게 하세요.','자기 자신이나 자신의 상위 위젯을 자식으로 붙이면 안 됩니다.'],['widget/detach','widget/order','widget/geometry'])

P('widget/detach','ExWidget::detachParent(), ExWidget::detachAll()','위젯을 부모에서 떼어 냅니다','exwidget.h','''
#include "ex.h"

void ExWidget::detachParent();
void ExWidget::detachAll();
''',[],'''
`detachParent()`는 위젯을 부모에서 떼어 냅니다. 하위 위젯과의 연결은 유지하므로 묶음 전체를 다른 곳에 옮길 때 사용합니다.

`detachAll()`은 자신과 모든 하위 위젯을 하나씩 분리합니다. 이후에는 각 위젯이 서로 연결되지 않습니다.

두 함수 모두 있던 자리를 다시 그리도록 표시하며 위젯을 파괴하지는 않습니다.
''','없습니다.',None,'''
// 페이지를 떼어 두었다가 나중에 다시 붙입니다.
struct PageSwitcher {
    ExWidget* frame;
    ExWidget* current;

    void show(ExWidget* page) {
        if (current != nullptr) {
            current->detachParent();
        }
        frame->attachTail(page);
        page->setArea(page->area);      // 다시 그리도록 표시
        current = page;
    }
};
''',G,['떼어 낸 위젯은 창을 파괴해도 함께 파괴되지 않습니다. 더 쓰지 않으면 직접 `destroy()`를 호출하세요.','잠시 숨기는 목적이라면 `setVisible(false)`가 더 간단합니다.'],['widget/attach','widget/visible','widget/destroy'])

P('widget/next','ExWidget::next(), prev(), last()','위젯 트리를 차례로 순회합니다','exwidget.h','''
#include "ex.h"

ExWidget* ExWidget::next();
ExWidget* ExWidget::prev();
ExWidget* ExWidget::last();

static ExWidget* ExWidget::seekNext(ExWidget* seek);
static ExWidget* ExWidget::seekPrev(ExWidget* seek);
static ExWidget* ExWidget::seekLast(ExWidget* seek);
''',[('seek','기준 위젯입니다. 멤버 함수는 자기 자신을 기준으로 합니다.')],'''
트리 전체를 뒤에서 앞으로 훑는 순서를 제공합니다.

- `next()`: 첫 번째 자식, 없으면 다음 형제, 그것도 없으면 상위 위젯의 다음 형제입니다.
- `prev()`: `next()`의 반대 순서입니다.
- `last()`: 자신의 하위 트리에서 맨 앞에 있는 위젯입니다. 자식이 없으면 자신입니다.
''','해당 위젯의 포인터입니다. `next()`와 `prev()`는 더 이상 없으면 `nullptr`을 반환합니다.',None,'''
int32 countWidgets(ExWidget* top) {
    int32 count = 0;
    ExWidget* const end = top->last();
    for (ExWidget* w = top; w != nullptr; w = w->next()) {
        ++count;
        if (w == end) {     // top의 하위 트리에서 멈춤
            break;
        }
    }
    return count;
}
''',G,['`next()`는 시작 위젯의 하위 트리를 벗어나 계속 진행합니다. 일부만 순회하려면 `last()`를 끝으로 잡으세요.','순회하는 동안 위젯을 파괴하거나 옮기지 마세요.'],['widget/family','widget/enum'])

P('widget/family','ExWidget::getParent(), getWindow(), getChildHead(), getBroNext()','부모, 자식, 형제 위젯을 구합니다','exwidget.h','''
#include "ex.h"

ExWindow* ExWidget::getWindow() const;
ExWidget* ExWidget::getParent() const;
ExWidget* ExWidget::getChildHead();
ExWidget* ExWidget::getChildTail();
ExWidget* ExWidget::getBroPrev();
ExWidget* ExWidget::getBroNext();
''',[],'''
- `getWindow()`: 위젯이 속한 창입니다. 창에서 호출하면 자기 자신입니다.
- `getParent()`: 부모입니다.
- `getChildHead()`, `getChildTail()`: 맨 뒤와 맨 앞의 자식입니다.
- `getBroPrev()`, `getBroNext()`: 바로 뒤와 바로 앞의 형제입니다.

여기서 '앞'은 사용자 쪽, 즉 나중에 그려지는 쪽입니다.
''','해당 위젯의 포인터입니다. 없으면 `nullptr`입니다.',None,'''
void hideChildren(ExWidget* panel) {
    for (ExWidget* w = panel->getChildHead(); w != nullptr; w = w->getBroNext()) {
        w->setVisible(false);
    }
}

void redrawWindowOf(ExWidget* wgt) {
    ExWindow* wnd = wgt->getWindow();
    if (wnd != nullptr) {
        wnd->damage();
    }
}
''',G,['`getBroPrev()`와 `getBroNext()`는 부모가 없는 위젯(창 포함)에서 호출하면 안 됩니다. 부모를 검사하지 않아 프로그램이 종료됩니다.'],['widget/next','widget/order'])

P('widget/order','ExWidget::toFront(), ExWidget::toBack()','형제 사이의 앞뒤 순서를 바꿉니다','exwidget.h','''
#include "ex.h"

void ExWidget::toFront();
void ExWidget::toBack();
''',[],'''
`toFront()`는 형제 중 맨 앞으로, `toBack()`은 맨 뒤로 옮깁니다. 하위 위젯도 함께 움직이며 바뀐 영역은 다음 `render()`에서 다시 그립니다. 부모가 없거나 이미 그 위치에 있으면 아무 일도 하지 않습니다.
''','없습니다. 헤더 주석에는 0과 -1을 반환한다고 적혀 있지만 실제 반환형은 `void`입니다.',None,'''
void popup(ExWidget* wgt) {
    wgt->setVisible(true);
    wgt->toFront();
}
''',G,['순서를 바꾸는 과정에서 위젯을 잠시 떼었다가 붙이므로, 포커스를 가진 위젯을 옮기면 포커스가 부모로 넘어갑니다. 필요하면 `giveFocus()`로 되돌리세요.'],['widget/attach','widget/visible','window/givefocus'])

P('widget/addlistener','ExWidget::addListener()','위젯에 콜백을 추가합니다','exwidget.h','''
#include "ex.h"

void ExWidget::addListener(uint32 (*f)(A*, W*, C*), A* d,
                           const uint32 type, const uint8 prio = 5U);
void ExWidget::addListener(A* d, uint32 (A::*f)(W*, C*),
                           const uint32 type, const uint8 prio = 5U);
''',[('f','콜백 함수나 멤버 함수입니다. 캡처가 없는 람다도 쓸 수 있습니다. `W`는 `ExWidget`, `C`는 `ExCbInfo`에서 파생된 타입이어야 합니다.'),('d','콜백에 전달할 데이터 또는 멤버 함수를 호출할 객체입니다.'),('type','받을 콜백 타입입니다. 예: `Ex_CbActivate`, `Ex_CbLayout`, `Ex_CbDestroyed`'),('prio','우선순위입니다. 값이 작을수록 먼저 호출합니다.')],'''
위젯에서 `type`에 해당하는 일이 생기면 `f`를 호출합니다. 같은 타입에 여러 콜백을 추가할 수 있으며, 우선순위가 같으면 나중에 추가한 것을 먼저 호출합니다.

**포인터와 버튼 이벤트는 모두 `Ex_CbActivate`로 받습니다.** 콜백 안에서 `cbinfo->type`으로 구체적인 종류를 구분합니다. 이 이벤트를 받으려면 위젯에 `Ex_Selectable` 또는 `Ex_AutoHighlight` 플래그가 있어야 합니다.

콜백의 반환값에 따라 다음 처리가 달라집니다. [[type/retcode]]를 참고하세요.
''','없습니다.',None,'''
struct Counter {
    int32 value = 0;

    uint32 onActivate(ExWidget* wgt, ExCbInfo* cbinfo) {
        switch (cbinfo->type) {
            case Ex_CbPtrEnter:
            case Ex_CbPtrLeave:
            case Ex_CbButPress:
            case Ex_CbButRelease:
                wgt->damage();      // 상태에 맞게 다시 그림
                break;
            case Ex_CbActivate:     // 누른 위젯 위에서 버튼을 뗌
                ++value;
                wgt->damage();
                break;
        }
        return Ex_Continue;
    }
    void attach(ExWidget* wgt) {
        wgt->setFlags(Ex_Selectable);
        wgt->addListener(this, &Counter::onActivate, Ex_CbActivate);
    }
};
''',G,['`Ex_CbButPress`나 `Ex_CbPtrEnter`로 직접 등록하면 라이브러리가 호출하지 않습니다.','키 입력은 위젯 리스너로 오지 않습니다. `ExWindow::addHandler()`를 사용하세요.','데이터 객체를 위젯보다 먼저 해제하지 마세요.','콜백 안에서 리스너를 추가하면 새 리스너 바로 뒤의 기존 리스너가 이번 한 번은 호출되지 않을 수 있습니다.'],['widget/removelistener','widget/invokelistener','type/cbtype','type/input','window/handler'])

P('widget/removelistener','ExWidget::removeListener()','위젯에서 콜백을 제거합니다','exwidget.h','''
#include "ex.h"

void ExWidget::removeListener(const uint32 type, const uint8 prio = 5U);
''',[('type','제거할 콜백의 타입입니다.'),('prio','제거할 콜백의 우선순위입니다.')],'''
`type`과 `prio`가 모두 같은 첫 번째 콜백을 제거합니다. 같은 조건의 콜백이 여러 개면 가장 나중에 추가한 하나만 제거합니다.

콜백 안에서 호출해도 안전합니다. 이 경우 실제 제거는 목록 실행이 끝난 뒤에 이루어집니다.
''','없습니다.',None,'''
constexpr uint8 PRIO_MY_VIEW = 20U;     // 앱에서 겹치지 않게 정한 값

static uint32 onLayout(void*, ExWidget*, ExCbInfo*) { return Ex_Continue; }

void attachView(ExWidget* wgt) {
    wgt->addListener(onLayout, (void*)nullptr, Ex_CbLayout, PRIO_MY_VIEW);
}
void detachView(ExWidget* wgt) {
    wgt->removeListener(Ex_CbLayout, PRIO_MY_VIEW);
}
''',G,['함수나 데이터로 찾지 않으므로 다른 모듈이 같은 우선순위로 등록한 콜백을 지울 수 있습니다. 제거할 콜백에는 고유한 `prio`를 쓰세요.','한 번만 실행할 콜백이라면 콜백에서 `Ex_Remove`를 반환하는 편이 확실합니다.'],['widget/addlistener','type/retcode'])

P('widget/invokelistener','ExWidget::invokeListener()','위젯의 콜백을 직접 호출합니다','exwidget.h','''
#include "ex.h"

uint32 ExWidget::invokeListener(const uint32 type);
uint32 ExWidget::invokeListener(const uint32 type, const ExCbInfo* cbinfo);
''',[('type','호출할 콜백 타입입니다.'),('cbinfo','콜백에 전달할 정보입니다. 생략하면 `type`만 채운 `ExCbInfo`를 전달합니다.')],'''
`type`으로 등록된 콜백을 우선순위 순서로 호출합니다. 직접 만든 위젯이 값 변경 같은 사건을 알릴 때 사용합니다. 앱이 정의하는 타입은 `Ex_CbUser` 이상의 값을 쓰세요.
''','마지막으로 호출한 콜백의 반환값입니다. 호출할 콜백이 없으면 `Ex_Continue`입니다. 콜백이 `Ex_Halt`를 반환하면 `Ex_Halt` 비트가 포함된 값을 반환하며 메인 루프도 끝납니다.',None,'''
constexpr uint32 Ex_CbValueChanged = Ex_CbUser + 1U;

void setValue(ExWidget* wgt, int32 value) {
    if (wgt->value == value) {
        return;
    }
    wgt->value = value;
    wgt->damage();

    ExCbInfo cbinfo(Ex_CbValueChanged, 0U, nullptr, &wgt->value);
    (void)wgt->invokeListener(Ex_CbValueChanged, &cbinfo);
}
''',G,['반환값은 마지막 콜백 하나의 값입니다. 모든 콜백의 결과를 합친 값이 아닙니다.','원본 메시지 없이 호출하면 `cbinfo->exmsg`는 `nullptr`입니다.'],['widget/addlistener','type/cbinfo','type/cbtype'])

P('widget/flags','ExWidget::setFlags(), ExWidget::getFlags()','위젯 플래그를 바꾸거나 읽습니다','exwidget.h','''
#include "ex.h"

uint32 ExWidget::setFlags(uint32 masks, uint32 value = Ex_BitTrue);
uint32 ExWidget::getFlags(uint32 masks) const;
''',[('masks','대상 플래그를 `|`로 묶은 값입니다.'),('value','`masks`에 해당하는 비트에 넣을 값입니다. 기본값은 모두 켜기이며, `0U`를 넘기면 모두 끕니다.')],'''
앱에서 주로 바꾸는 플래그는 다음과 같습니다.

|플래그|의미
|`Ex_Selectable`|포인터와 버튼 이벤트를 받습니다.
|`Ex_AutoHighlight`|포인터 이벤트를 받고, 포인터가 드나들거나 버튼 상태가 바뀔 때 자동으로 다시 그립니다.
|`Ex_FocusRender`|포커스가 바뀔 때 자동으로 다시 그립니다.
|`Ex_Blocked`|자신과 하위 위젯의 포인터 입력을 막습니다.
|`Ex_Ghost`, `Ex_Set`, `Ex_Toggle`|라이브러리는 값만 보관합니다. 의미는 `drawFunc`와 콜백에서 구현합니다.

다음 플래그는 라이브러리가 관리하므로 읽기만 하세요: `Ex_PtrEntered`(포인터가 위에 있음), `Ex_ButPressed`(버튼이 눌림), `Ex_Focused`(포커스 경로에 있음), `Ex_Destroyed`(파괴됨).
''','- `setFlags()`: 변경한 뒤의 전체 플래그입니다.\n- `getFlags()`: `masks`에 해당하는 비트만 남긴 값입니다. 하나라도 켜져 있으면 0이 아닙니다.',None,'''
void enableButton(ExWidget* btn, bool enable) {
    btn->setFlags(Ex_Blocked | Ex_Ghost, enable ? 0U : Ex_BitTrue);
    btn->damage();      // 플래그만 바꾸면 화면은 그대로임
}

bool isPressed(const ExWidget* btn) {
    return (btn->getFlags(Ex_ButPressed) != 0U);
}
''',G,['화면을 다시 그리지 않습니다. 모양이 달라지면 `damage()`를 호출하세요.','`Ex_Visible`과 `Ex_Opaque`는 이 함수로 바꾸지 마세요. 화면 영역이 다시 계산되지 않습니다. `setVisible()`과 `setOpaque()`를 사용하세요.'],['widget/visible','widget/opaque','widget/damage'])

P('widget/visible','ExWidget::setVisible(), ExWidget::isVisible()','위젯을 표시하거나 숨깁니다','exwidget.h','''
#include "ex.h"

virtual void ExWidget::setVisible(bool show);
bool ExWidget::isVisible() const;
bool ExWidget::isFlagVisible() const;
''',[('show','`true`면 표시하고 `false`면 숨깁니다.')],'''
부모를 숨기면 하위 위젯도 화면에서 사라지지만 하위 위젯의 플래그는 그대로입니다. 숨긴 위젯은 포인터 입력을 받지 않습니다. 포커스를 가진 위젯을 숨기면 포커스는 부모로 넘어갑니다.

- `isFlagVisible()`: 자기 자신의 표시 플래그만 확인합니다.
- `isVisible()`: 자신부터 창까지 모두 표시 상태인지 확인합니다. 창에 붙어 있지 않으면 `false`입니다.
''','- `setVisible()`: 없습니다.\n- `isVisible()`, `isFlagVisible()`: 표시 상태면 `true`입니다.',None,'''
void selectTab(ExWidget* const pages[], int32 count, int32 index) {
    for (int32 i = 0; i < count; i++) {
        pages[i]->setVisible(i == index);
    }
}
''',G,['화면은 다음 `render()`에서 바뀝니다. 메인 창에서는 루프가 자동으로 처리합니다.'],['widget/flags','widget/detach','window/givefocus'])

P('widget/opaque','ExWidget::setOpaque(), ExWidget::setOpaqueRegion()','위젯의 불투명 영역을 지정합니다','exwidget.h','''
#include "ex.h"

void ExWidget::setOpaque(bool set);
void ExWidget::setOpaqueRegion(const ExRegion& op);
''',[('set','`true`면 위젯 전체를 불투명으로 지정합니다.'),('op','불투명한 부분입니다. 위젯의 왼쪽 위를 (0, 0)으로 하는 좌표입니다.')],'''
불투명 영역 아래에 있는 위젯은 그리지 않습니다. 넓은 배경이나 겹치는 패널에 지정하면 그리는 양이 줄고 깜빡임도 막을 수 있습니다.

모서리가 둥근 위젯처럼 일부만 불투명하면 `setOpaqueRegion()`으로 확실히 채우는 부분만 지정합니다. `setOpaque(true)`가 `setOpaqueRegion()`보다 우선합니다.
''','없습니다.',None,'''
// 위아래 모서리가 둥근 패널: 가운데 띠만 불투명으로 지정합니다.
void setRoundPanel(ExWidget* panel, int32 radius) {
    const ExSize sz = panel->area.u.sz;
    panel->setOpaqueRegion(ExRegion(ExBox(0, radius, sz.w, sz.h - radius)));
}
''',G,['불투명으로 지정한 부분은 `drawFunc`에서 빈틈없이 채워야 합니다. 채우지 않으면 이전 화면이 남습니다.','`drawFunc`가 없는 위젯에는 효과가 없습니다.','`setOpaqueRegion()`의 영역은 위젯 크기가 바뀌어도 따라 바뀌지 않습니다.'],['window/render','region/ops','widget/flags'])

P('widget/geometry','ExWidget::setArea(), setPos(), setSize()','위젯의 위치와 크기를 바꿉니다','exwidget.h','''
#include "ex.h"

void ExWidget::setArea(const ExRect& area);
void ExWidget::setPos(const ExPoint& pos);
void ExWidget::setSize(const ExSize& size);
''',[('area','부모 기준의 위치와 크기입니다.'),('pos','부모 기준의 왼쪽 위 좌표입니다.'),('size','너비와 높이입니다.')],'''
값을 바꾸고 이전 자리와 새 자리를 모두 다시 그리도록 표시합니다. 하위 위젯은 부모를 기준으로 배치되므로 함께 움직입니다. 현재 값은 공개 멤버 `area`에서 읽습니다.

`layout()`과 달리 `Ex_CbLayout` 리스너를 호출하지 않습니다.
''','없습니다.',None,'''
void centerIn(ExWidget* wgt) {
    const ExWidget* parent = wgt->getParent();
    if (parent != nullptr) {
        wgt->setPos(ExPoint((parent->area.w - wgt->area.w) / 2,
                            (parent->area.h - wgt->area.h) / 2));
    }
}
''',G,['`area` 멤버를 직접 바꾸면 화면이 갱신되지 않습니다. 표시한 뒤에는 이 함수들을 사용하세요.','바뀐 좌표는 다음 `render()`가 끝나야 `calcRect()`와 입력 판정에 반영됩니다.'],['widget/layout','widget/calcrect'])

P('widget/layout','ExWidget::layout()','영역을 정하고 배치 콜백을 호출합니다','exwidget.h','''
#include "ex.h"

uint32 ExWidget::layout(ExRect& ar);
''',[('ar','위젯의 새 영역입니다. 부모 기준 좌표이며 `cbinfo->data`로 콜백에 전달합니다.')],'''
`area`를 `ar`로 바꾼 다음 자신의 `Ex_CbLayout` 리스너를 호출합니다. 리스너에서 자식마다 `layout()`을 호출하면 트리 전체를 다시 배치할 수 있습니다. 창 크기가 바뀌면 라이브러리가 창의 `layout()`을 호출합니다.

콜백 정보는 다음과 같습니다.

- `cbinfo->type`: `Ex_CbLayout`
- `cbinfo->subtype`: `Ex_LayoutInit`
- `cbinfo->data`: `ar`의 주소(`ExRect*`)
''','항상 0입니다.',None,'''
// 자식을 세로로 나란히 배치합니다.
static uint32 onColumnLayout(void*, ExWidget* wgt, ExCbInfo* cbinfo) {
    const ExRect* ar = static_cast<const ExRect*>(cbinfo->data);
    const int32 rowH = 40;
    int32 y = 0;
    for (ExWidget* c = wgt->getChildHead(); c != nullptr; c = c->getBroNext()) {
        ExRect rc(0, y, ar->w, rowH);
        c->layout(rc);
        y += rowH;
    }
    return Ex_Continue;
}

void useColumnLayout(ExWidget* panel) {
    panel->addListener(onColumnLayout, (void*)nullptr, Ex_CbLayout);
    ExRect ar(panel->area);
    panel->layout(ar);      // 첫 배치
}
''',G,['자식에게 자동으로 전파하지 않습니다.','`Ex_LayoutDone`은 정의만 있고 현재 호출되지 않습니다.','창의 `layout()`은 캔버스 크기를 바꾸지 않습니다. 크기를 바꿀 수 있는 창이라면 `canvas->resize()`를 함께 호출하세요.'],['widget/geometry','draw/canvas','type/cbinfo'])

P('widget/damage','ExWidget::damage()','위젯을 다시 그리도록 표시합니다','exwidget.h','''
#include "ex.h"

uint32 ExWidget::damage();
uint32 ExWidget::damage(const ExBox& clip);
''',[('clip','다시 그릴 영역입니다. 창의 왼쪽 위를 (0, 0)으로 하는 좌표입니다.')],'''
인자가 없는 함수는 위젯의 보이는 영역 전체를, 인자가 있는 함수는 `clip` 영역만 갱신 대상에 추가합니다. 실제로 그리는 것은 다음 `render()`입니다. 여러 번 호출해도 한 번만 그립니다.

같은 영역에 걸친 뒤쪽 위젯도 필요하면 함께 다시 그립니다.
''','`damage()`의 반환값은 다음과 같습니다.\n\n- 0: 표시했습니다.\n- 1: 이미 표시되어 있거나 보이는 영역이 없습니다. 아직 한 번도 그리지 않은 위젯도 여기에 해당합니다.\n- `(uint32)-1`: 위젯이 숨겨져 있습니다.\n\n`damage(clip)`은 항상 0입니다.',None,'''
// 그래프의 오른쪽 끝부분만 다시 그립니다.
void updateGraphTail(ExWidget* graph, int32 width) {
    ExBox bx(graph->calcBox());
    bx.l = bx.r - width;
    graph->damage(bx);
}
''',G,['창의 첫 `render()`는 새 위젯을 모두 그리므로, 만든 직후에는 `damage()`를 호출할 필요가 없습니다.','다른 스레드에서 호출하려면 GUI Watch를 `enter()`로 잠그고, 끝난 뒤 `leave()`와 `wakeup()`을 호출하세요.'],['window/render','window/flush','widget/calcrect','watch/enter'])

P('widget/calcrect','ExWidget::calcRect(), ExWidget::calcBox()','창 기준으로 위젯의 영역을 구합니다','exwidget.h','''
#include "ex.h"

ExRect  ExWgtRes::calcRect() const;
ExRect& ExWgtRes::calcRect(ExRect& rc) const;
ExBox   ExWgtRes::calcBox() const;
ExBox&  ExWgtRes::calcBox(ExBox& bx) const;
''',[('rc, bx','결과를 받을 변수입니다.')],'''
창의 왼쪽 위를 (0, 0)으로 하는 위젯의 영역을 구합니다. `drawFunc`에서 그릴 위치를 정하거나 포인터 좌표와 비교할 때 사용합니다. `calcRect()`는 위치와 크기(x, y, w, h), `calcBox()`는 네 변(l, t, r, b)으로 나타냅니다.

부모 밖으로 벗어난 부분도 잘라 내지 않고 전체 크기를 반환합니다.
''','구한 영역입니다. 인자를 넘긴 함수는 그 인자의 참조를 반환합니다.',None,'''
static void drawFrame(void*, ExCanvas* canvas, const ExWgtRes* wgt,
                      const ExRegion* damage) {
    ExCairo cr(canvas, damage);
    ExCairo::Rect rc(wgt->calcRect());
    cr_rectangle(cr, rc.x + .5, rc.y + .5, rc.w - 1., rc.h - 1.);
    cr_set_source_rgb(cr, 1., 1., 1.);
    cr_set_line_width(cr, 1.);
    cr_stroke(cr);
}
''',G,['위치는 `render()`가 계산해 둔 값입니다. 위젯을 만들거나 옮긴 직후에는 아직 이전 위치가 나옵니다.','별도 캔버스를 가진 위젯(`Ex_HasOwnGC`)의 하위도 같은 창 기준 좌표를 씁니다.'],['widget/getrect','widget/geometry','draw/excairo'])

P('widget/getrect','ExWidget::getRect(), ExWidget::getBox()','부모의 좌표를 더해 위젯의 영역을 구합니다','exwidget.h','''
#include "ex.h"

ExRect  ExWidget::getRect() const;
ExRect& ExWidget::getRect(ExRect& rc) const;
ExBox   ExWidget::getBox() const;
ExBox&  ExWidget::getBox(ExBox& bx) const;
''',[('rc, bx','결과를 받을 변수입니다.')],'''
창의 왼쪽 위를 (0, 0)으로 하는 위젯의 영역을 구합니다. `area`에 상위 위젯의 위치를 차례로 더해 계산하므로, 위젯을 만들거나 옮긴 직후에도 새 위치를 바로 얻을 수 있습니다. 이 점이 `render()`가 계산해 둔 값을 쓰는 `calcRect()`와 다릅니다.

부모 밖으로 벗어난 부분도 잘라 내지 않습니다. 창에서 호출하면 창의 `area`를 그대로 반환합니다.
''','구한 영역입니다. 인자를 넘긴 함수는 그 인자의 참조를 반환합니다.',None,'''
// 버튼 바로 아래에 팝업을 놓습니다. popup의 부모는 창입니다.
void showBelow(ExWidget* popup, const ExWidget* button) {
    const ExRect rc(button->getRect());
    popup->setPos(ExPoint(rc.x, rc.bottom()));
    popup->setVisible(true);
    popup->toFront();
}
''',G,['호출할 때마다 상위 위젯을 따라 올라가며 계산합니다. `drawFunc`에서는 `calcRect()`를 사용하세요.'],['widget/calcrect','widget/geometry'])

P('widget/hit','ExWidget::getSelectable(), ExWidget::getPointOwner()','좌표에 있는 위젯을 찾습니다','exwidget.h','''
#include "ex.h"

ExWidget* ExWidget::getSelectable(const ExPoint& pt);
ExWidget* ExWidget::getPointOwner(const ExPoint& pt);
''',[('pt','창의 왼쪽 위를 (0, 0)으로 하는 좌표입니다.')],'''
자신과 하위 위젯 중 `pt`에 있는 가장 앞의 위젯을 찾습니다. 숨긴 위젯은 제외합니다.

- `getPointOwner()`: 플래그와 관계없이 찾습니다.
- `getSelectable()`: `Ex_Selectable`이나 `Ex_AutoHighlight`가 있는 위젯만 찾습니다. 찾은 위젯이나 그 상위에 `Ex_Blocked`가 있으면 `nullptr`을 반환합니다. 라이브러리가 포인터 입력을 전달할 위젯을 정할 때 이 함수를 사용합니다.

`setSelect()`로 판정 영역을 바깥으로 넓힐 수 있습니다. 작은 버튼을 터치하기 쉽게 만들 때 유용합니다.
''','찾은 위젯입니다. 없으면 `nullptr`입니다.',None,'''
void easyTouch(ExWidget* btn) {
    btn->setSelect(ExBox(8, 8, 8, 8));  // 왼쪽, 위, 오른쪽, 아래로 8픽셀씩
}

const char* nameAt(ExWindow* wnd, int32 x, int32 y) {
    ExWidget* wgt = wnd->getPointOwner(ExPoint(x, y));
    return (wgt != nullptr) ? wgt->getName() : "";
}
''',G,['`render()`가 계산한 영역을 사용합니다. 첫 `render()` 전에는 찾지 못합니다.'],['widget/flags','type/input','window/render'])

P('widget/enum','ExWidget::enumBackToFront(), ExWidget::enumFrontToBack()','하위 트리의 위젯마다 콜백을 호출합니다','exwidget.h','''
#include "ex.h"

static ExWidget* ExWidget::enumBackToFront(ExWidget* begin, ExWidget* end,
                                           const ExCallback& cb, ExCbInfo* cbinfo);
static ExWidget* ExWidget::enumFrontToBack(ExWidget* begin, ExWidget* end,
                                           const ExCallback& cb, ExCbInfo* cbinfo);
''',[('begin','시작 위젯입니다.'),('end','이 위젯까지 올라오면 순회를 끝냅니다. 보통 `begin`과 같은 위젯을 넘깁니다.'),('cb','위젯마다 호출할 콜백입니다.'),('cbinfo','콜백에 전달할 정보입니다. `nullptr`이면 내부에서 만듭니다.')],'''
자식을 방문하기 전에 `Ex_CbEnumEnter`, 자식을 모두 방문한 뒤에 `Ex_CbEnumLeave`로 콜백을 호출합니다. 구분은 `cbinfo->type`으로 합니다. `enumBackToFront()`는 뒤쪽 형제부터, `enumFrontToBack()`은 앞쪽 형제부터 방문합니다.

콜백의 반환값으로 순회를 조절합니다.

- `Ex_Continue`: 계속합니다.
- `Ex_Discard`: 그 위젯의 자식과 `Ex_CbEnumLeave` 호출을 건너뜁니다. `Ex_CbEnumEnter`에서만 의미가 있습니다.
- `Ex_Break`: 순회를 멈춥니다.
''','`Ex_Break`로 멈췄으면 그때의 위젯, 끝까지 순회했으면 마지막으로 도달한 위젯(보통 `end`)입니다.',None,'''
static uint32 findById(int32* id, ExWidget* wgt, ExCbInfo* cbinfo) {
    if (cbinfo->type != Ex_CbEnumEnter) {
        return Ex_Continue;
    }
    if (!wgt->isFlagVisible()) {
        return Ex_Discard;      // 숨긴 위젯의 하위는 건너뜀
    }
    return (wgt->id == *id) ? Ex_Break : Ex_Continue;
}

ExWidget* findVisible(ExWidget* top, int32 id) {
    ExWidget* w = ExWidget::enumBackToFront(top, top, ExCallback(findById, &id), nullptr);
    return (w->id == id) ? w : nullptr;
}
''',G,['찾지 못한 경우에도 `nullptr`이 아닌 위젯을 반환합니다. 예제처럼 조건을 한 번 더 확인하세요.','순회하는 동안 위젯을 파괴하거나 옮기지 마세요.'],['widget/next','type/retcode'])

P('widget/realize','ExWidget::realize(), ExWidget::unrealize()','위젯을 실체화 상태로 표시합니다 (사용 중단)','exwidget.h','''
#include "ex.h"

virtual uint32 ExWidget::realize();
virtual uint32 ExWidget::unrealize();
''',[],'''
QNX Photon과의 호환을 위해 남아 있는 함수이며 헤더에 사용 중단(deprecated)으로 표시되어 있습니다. libex2의 그리기와 입력은 `Ex_Realized` 상태를 확인하지 않으므로 호출하지 않아도 위젯이 정상으로 동작합니다.

- `realize()`: 자신과 하위 위젯 중 보이는 위젯의 `Ex_Realized`를 켜고 `Ex_CbRealized` 리스너를 호출합니다. 상위 위젯부터 처리합니다.
- `unrealize()`: 자신과 하위 위젯의 `Ex_Realized`를 끄고 `Ex_CbUnrealized` 리스너를 호출합니다. 하위 위젯부터 처리합니다.

새 코드에서는 사용하지 마세요. 표시 여부는 `setVisible()`로 바꿉니다.
''','- 0: 처리했습니다.\n- 1: 자신이 이미 해당 상태라 아무 일도 하지 않았습니다.',None,'''
// realize()와 unrealize() 대신 setVisible()을 사용합니다.
void openPanel(ExWidget* panel)  { panel->setVisible(true); }
void closePanel(ExWidget* panel) { panel->setVisible(false); }
''',G,['리스너 안에서 위젯을 파괴하거나 옮기지 마세요. 트리를 순회하는 중에 호출됩니다.'],['widget/visible'])
