from core import *
# ---------------------------------------------------------------- 앱
sec('app','앱과 메인 루프')
P('app/init','ExApp::init()','라이브러리와 메인 Watch를 초기화합니다','exapp.h','''
#include "ex.h"

// Linux
static void ExApp::init(ExWatch* self, int argc, char* argv[]);
// Windows
static void ExApp::init(ExWatch* self, HINSTANCE hInstance,
                        HINSTANCE hPrevInstance, LPSTR lpCmdLine, int32 nCmdShow);
''',[('self','메인(GUI) 스레드를 담당할 `ExWatch`입니다. `nullptr`이면 라이브러리의 기본 Watch를 사용합니다.'),
('argc, argv','`main()`의 인자입니다. `ExApp::argc`, `ExApp::argv`에 저장하며, `argv[0]`에서 실행 경로와 파일 이름을 얻습니다.'),
('hInstance, hPrevInstance, lpCmdLine, nCmdShow','`WinMain()`의 인자입니다. 같은 이름의 `ExApp` 정적 변수에 저장합니다.')],'''
libex2의 다른 함수보다 먼저, 메인 스레드에서 한 번 호출합니다. 하는 일은 다음과 같습니다.

- `self`를 `exWatchMain`, `exWatchLast`, `exWatchDisp`에 등록하고 현재 스레드와 연결합니다.
- 실행 파일의 경로와 이름을 `exModulePath`, `exModuleName`에 저장합니다.
- Windows에서는 화면 크기를 `ExApp::smSize`에 넣고 창 클래스를 등록합니다.

이 함수는 이벤트 대기를 준비하지 않습니다. 이어서 `self->init(16UL, 0UL)`과 `self->enter()`를 호출해야 메인 루프를 돌릴 수 있습니다.
''','없습니다.',None,'''
static ExWatch gWatchApp("Gui");

int main(int argc, char* argv[]) {
    ExApp::init(&gWatchApp, argc, argv);
    gWatchApp.init(16UL, 0UL);  // 스택 크기 0: 새 스레드를 만들지 않음
    gWatchApp.enter();          // GUI Watch 잠금

    // ... 창과 위젯을 만듭니다 ...

    int32 ret = ExMainLoop();
    ExApp::fini(ret);           // 내부에서 exit()를 호출
    return ret;
}
''','메인 스레드',['Linux에서는 `ExApp::smSize`가 (0, 0)으로 남습니다. 화면 크기가 필요하면 X11이나 프레임버퍼에서 직접 얻어야 합니다.'],['app/fini','watch/init','watch/enter','app/mainloop'])

P('app/fini','ExApp::fini()','라이브러리를 정리하고 프로세스를 끝냅니다','exapp.h','''
#include "ex.h"

static void ExApp::fini(int32 retCode);
''',[('retCode','프로세스 종료 코드입니다. 0은 성공, 1은 실패입니다.')],'''
라이브러리 전역 자원을 해제한 뒤 `exit(retCode)`를 호출합니다(Windows는 `ExitProcess()`). Windows에서는 `ExApp::mainWnd`가 남아 있으면 먼저 파괴합니다.
''','돌아오지 않습니다.',None,'''
void shutdown(int32 ret) {
    if (ExApp::mainWnd != nullptr) {
        ExApp::mainWnd->destroy();
        ExApp::collect();       // 파괴된 위젯의 메모리 회수
    }
    ExApp::fini(ret);           // 여기서 프로세스가 끝남
}
''','메인 스레드. 다른 스레드에서 호출하면 트랩이 발생합니다.',['호출 뒤의 코드는 실행되지 않습니다. 보조 Watch의 `fini()`와 파일 닫기는 이 함수보다 먼저 끝내세요.','Linux에서는 `mainWnd`를 파괴하지 않으므로 예제처럼 직접 처리합니다.'],['app/init','window/destroy','app/collect'])

P('app/mainloop','ExMainLoop()','애플리케이션 메인 루프를 실행합니다','exapp.h','''
#include "ex.h"

int32 ExMainLoop();
''',[],'''
`exWatchDisp`에서 이벤트 루프를 돌립니다. 한 바퀴의 처리 순서는 다음과 같습니다.

- 쌓인 메시지를 창의 필터, 기본 처리, 핸들러 순서로 전달합니다.
- 만료된 타이머의 콜백을 호출합니다.
- `ExApp::mainWnd`가 있으면 `flush()`로 화면을 갱신하고 `ExApp::collect()`로 파괴된 위젯을 회수합니다.
- 다음 타이머나 I/O 이벤트가 올 때까지 기다립니다. Watch 잠금은 이 대기 구간에서만 풀립니다.

`WM_QUIT` 메시지를 받거나 콜백이 `Ex_Halt`를 반환하면 루프가 끝납니다.
''','`WM_QUIT`의 `wParam` 값입니다. `ExQuitMainLoop()`로 끝내거나 콜백이 `Ex_Halt`를 반환한 경우는 0입니다.',None,'''
static uint32 onQuitTimer(void*, ExTimer*, ExCbInfo*) {
    ExQuitMainLoop();
    return Ex_Continue;
}

int32 runFor3Seconds() {
    static ExTimer timer;
    timer.init(nullptr, onQuitTimer, (void*)nullptr);
    timer.start(3000);
    return ExMainLoop();
}
''','메인 스레드. `exWatchDisp`를 `enter()`로 잠근 상태여야 합니다.',['자동으로 화면을 갱신하는 창은 `ExApp::mainWnd` 하나입니다. 다른 창은 직접 `flush()`를 호출하세요.','한 번 끝난 Watch는 정지 상태로 남습니다. 다시 호출하면 이벤트를 처리하지 않고 바로 돌아옵니다.'],['app/quit','app/modalblock','window/flush','type/retcode'])

P('app/quit','ExQuitMainLoop()','메인 루프를 끝내도록 요청합니다','exapp.h','''
#include "ex.h"

void ExQuitMainLoop();
''',[],'''
메시지 큐 끝에 `WM_QUIT`를 넣습니다. 먼저 쌓인 메시지를 모두 처리한 다음 `ExMainLoop()`가 돌아옵니다. 실행 중인 모달 루프도 함께 끝납니다.
''','없습니다.',None,'''
uint32 onExitButton(void*, ExWidget*, ExCbInfo* cbinfo) {
    if (cbinfo->type == Ex_CbActivate) {
        ExQuitMainLoop();
        return Ex_Break;
    }
    return Ex_Continue;
}
''','Linux: 모든 스레드. Windows: GUI 스레드(`PostQuitMessage()`를 사용합니다).',['Linux에서 메시지 큐(256개)가 가득 차면 요청이 버려지지만 알 수 없습니다. 즉시 끝내야 하면 콜백에서 `Ex_Halt`를 반환하세요.'],['app/mainloop','msg/emit','type/retcode'])

P('app/modalblock','ExModalBlock()','모달 루프를 시작하고 결과를 기다립니다','exapp.h','''
#include "ex.h"

struct ExModalCtrl {
    uint32 flags;
    void*  result;
};

void* ExModalBlock(ExModalCtrl* const ctrl);
''',[('ctrl','모달 루프를 구분하는 구조체입니다. 생성자가 초기화하므로 값을 따로 넣을 필요는 없습니다.')],'''
같은 `ctrl`로 `ExModalUnblock()`이 호출될 때까지 돌아오지 않습니다. 기다리는 동안에도 메시지, 타이머, I/O, 화면 갱신은 계속 처리합니다. 대화 상자처럼 사용자의 응답을 받고 다음 줄로 진행할 때 사용합니다.

모달 루프는 겹쳐 쓸 수 있으며, 나중에 시작한 것부터 끝내야 합니다.
''','`ExModalUnblock()`에 넘긴 `result` 값입니다. 앱이 종료되어 루프가 끝난 경우는 `nullptr`이므로, 정상 결과로는 `nullptr`을 쓰지 않는 편이 좋습니다.',None,'''
struct Confirm {
    ExModalCtrl ctrl;

    uint32 onOk(ExWidget*, ExCbInfo* cbinfo) {
        if (cbinfo->type == Ex_CbActivate) {
            ExModalUnblock(&ctrl, (void*)1);
        }
        return Ex_Continue;
    }
    bool run(ExWidget* okButton) {
        okButton->addListener(this, &Confirm::onOk, Ex_CbActivate);
        return (ExModalBlock(&ctrl) != nullptr);
    }
};
''','GUI 스레드',['`ctrl`은 한 번만 쓸 수 있습니다. 끝난 `ctrl`을 다시 넘기면 기다리지 않고 이전 결과를 반환합니다. 호출할 때마다 새 `ExModalCtrl`을 만드세요.','다른 위젯의 입력은 막지 않습니다. 입력을 제한하려면 창 필터로 걸러야 합니다.'],['app/modalunblock','app/mainloop','window/filter'])

P('app/modalunblock','ExModalUnblock()','모달 루프를 끝냅니다','exapp.h','''
#include "ex.h"

void ExModalUnblock(ExModalCtrl* const ctrl, void* result);
''',[('ctrl','`ExModalBlock()`에 넘긴 것과 같은 포인터입니다.'),('result','`ExModalBlock()`의 반환값으로 전달할 값입니다.')],'''
`ctrl`에 해당하는 모달 루프를 멈추고 `result`를 전달합니다. `ExModalBlock()`은 처리 중인 콜백이 끝난 뒤에 돌아옵니다.
''','없습니다.',None,'''
static ExModalCtrl* gCtrl = nullptr;

void* waitAnswer() {
    ExModalCtrl ctrl;           // 매번 새로 만듦
    gCtrl = &ctrl;
    void* answer = ExModalBlock(&ctrl);
    gCtrl = nullptr;
    return answer;
}

void answer(void* value) {
    if (gCtrl != nullptr) {
        ExModalCtrl* ctrl = gCtrl;
        gCtrl = nullptr;        // 두 번 호출하지 않도록 먼저 비움
        ExModalUnblock(ctrl, value);
    }
}
''','GUI 스레드',['같은 `ctrl`로 두 번 호출하면 안 됩니다. 시험했을 때 프로그램이 비정상 종료했습니다.','겹친 모달 루프에서는 가장 나중에 시작한 `ctrl`부터 끝내야 합니다.'],['app/modalblock'])

P('app/collect','ExApp::collect()','파괴된 창과 위젯의 메모리를 회수합니다','exapp.h','''
#include "ex.h"

static void ExApp::collect();
''',[],'''
`destroy()`는 위젯을 파괴 상태로 표시할 뿐 곧바로 메모리를 해제하지 않습니다. 콜백 안에서 자기 자신을 파괴해도 안전하게 하기 위해서입니다. `create()`로 만든 위젯은 이 함수가 실행될 때 `delete`됩니다.

메인 루프가 매 바퀴마다 호출하므로 보통은 직접 부르지 않습니다. 메인 루프가 끝난 뒤에 남은 위젯을 정리할 때 사용합니다.
''','없습니다.',None,'''
void cleanupAfterLoop() {
    if (ExApp::mainWnd != nullptr) {
        ExApp::mainWnd->destroy();
    }
    ExApp::collect();
}
''','GUI 스레드',['콜백 안에서 호출하지 마세요. 호출 중인 위젯이 해제될 수 있습니다.'],['widget/destroy','window/destroy'])

P('app/x11','ExApp::initX11(), ExApp::finiX11()','X 서버 연결을 열고 닫습니다','exapp.h','''
#include "ex.h"

static bool ExApp::initX11(ExWatch* watch);
static bool ExApp::finiX11(ExWatch* watch);
''',[('watch','현재 구현에서는 사용하지 않습니다. GUI Watch를 넘기세요.')],'''
`initX11()`은 `DISPLAY` 환경 변수의 X 서버(없으면 `:0.0`)에 연결하고 `ExApp::x11`을 채웁니다. 색 깊이 24 또는 32비트와 TrueColor 화면이 필요합니다. `finiX11()`은 연결을 닫습니다.

연결만 하고 이벤트는 감시하지 않습니다. X 이벤트를 받으려면 `ConnectionNumber(ExApp::x11.display)`를 `ExWatch::ioAdd()`로 등록해야 합니다.
''','- `initX11()`: 성공하면 `true`, 연결이나 화면 조건이 맞지 않으면 `false`입니다.\n- `finiX11()`: 항상 `true`입니다.',None,'''
bool openDisplay(ExWatch* gui) {
#ifdef CONF_X11
    if (!ExApp::initX11(gui)) {
        dprint1("X server connection failed\\n");
        return false;
    }
#endif
    return true;
}
''','메인 스레드',['`CONF_X11` 없이 빌드하면 두 함수 모두 아무 일도 하지 않고 `true`를 반환합니다.'],['app/init','watch/ioadd','window/show'],plat='Linux')

# ---------------------------------------------------------------- 창
sec('window','ExWindow 창')
P('window/create','ExWindow::create(), ExWindow::init()','창 객체를 만듭니다','exwindow.h','''
#include "ex.h"

static ExWindow* ExWindow::create(const char* name, int32 w, int32 h);
uint32 ExWindow::init(const char* name, int32 w, int32 h);
''',[('name','창 이름입니다. 내부에 복사하며 운영체제 창의 제목으로도 씁니다.'),('w, h','창 안쪽 영역의 너비와 높이(픽셀)입니다.')],'''
`create()`는 창을 새로 할당하고 초기화합니다. 이렇게 만든 창은 파괴한 뒤 라이브러리가 해제합니다. `init()`은 정적 변수나 멤버, 파생 클래스로 직접 만든 창을 초기화합니다. 이때 메모리는 만든 쪽에서 관리합니다.

두 함수 모두 운영체제 창은 만들지 않습니다. 화면에 띄우려면 다음 순서를 따르세요.

- `canvas`에 `ExCanvas`를 만들어 연결하고 초기화합니다.
- Linux에서는 `flushFunc`에 화면 출력 함수를 지정합니다.
- `showWindow()`를 호출합니다.
''','- `create()`: 새 창의 포인터입니다.\n- `init()`: 항상 0입니다.',None,'''
ExWindow* createMain() {
    ExWindow* wnd = ExWindow::create("Main", 800, 480);
    wnd->canvas = new ExCanvas;     // 소유권은 창으로 넘어감
    wnd->canvas->init(wnd);         // 창 크기에 맞춰 버퍼 생성
    ExApp::mainWnd = wnd;
    return wnd;
}
''',G,['`canvas` 없이 `render()`나 `flush()`를 호출하면 안 됩니다.','640×360보다 작게 만들어도 창이 표시되며 `WM_SIZE`를 처리할 때 640×360으로 커집니다.'],['window/show','window/flush','draw/canvas','window/destroy'])

P('window/show','ExWindow::showWindow(), ExWindow::hideWindow()','운영체제 창을 만들어 표시하거나 숨깁니다','exwindow.h','''
#include "ex.h"

// Linux
bool ExWindow::showWindow(ulong type, int32 x = 0, int32 y = 0);
// Windows
bool ExWindow::showWindow(DWORD dwExStyle, DWORD dwStyle,
                          int32 x = CW_USEDEFAULT, int32 y = CW_USEDEFAULT);
// 공통
bool ExWindow::showWindow();
bool ExWindow::hideWindow();
''',[('type','현재 구현에서는 사용하지 않습니다. `0UL`을 넘기세요.'),('dwExStyle, dwStyle','`CreateWindowEx()`에 넘길 창 스타일입니다.'),('x, y','창의 화면 위치입니다.')],'''
인자가 있는 `showWindow()`는 운영체제 창을 만들고 표시합니다. 창마다 한 번만 호출합니다. 인자가 없는 `showWindow()`는 이미 만든 창을 다시 표시합니다.

Linux에서는 창을 만든 직후 `WM_CREATE`를 필터와 핸들러에 전달하고, 이어서 처리하도록 `WM_SIZE`를 큐에 넣습니다.
''','- `showWindow()`: 성공하면 `true`입니다. Windows에서는 창이 없거나 표시에 실패하면 `false`입니다. Linux에서는 항상 `true`입니다.\n- `hideWindow()`: Windows에서는 `ShowWindow()`의 결과입니다. Linux에서는 항상 `true`입니다.',None,'''
void showMain(ExWindow* wnd) {
#ifdef WIN32
    wnd->showWindow(0, WS_OVERLAPPEDWINDOW | WS_VISIBLE);
#else
    wnd->showWindow(0UL, 0, 0);
#endif
    wnd->flush();
}
''',G,['Linux의 `hideWindow()`는 아직 구현되지 않아 창을 숨기지 않습니다.','프레임버퍼 빌드(`CONF_X11` 없음)에서는 운영체제 창이 없어 핸들이 `None`입니다. 메시지를 전달받으려면 `showWindow()` 전에 `setHwnd()`로 0이 아닌 값을 지정하세요.','화면 크기가 `create()`에 준 크기와 같으면 `Ex_CbLayout`이 호출되지 않습니다. 첫 배치는 직접 `layout()`을 호출하는 편이 확실합니다.'],['window/create','window/filter','widget/layout','app/x11'])

P('window/destroy','ExWindow::destroy()','창과 모든 하위 위젯을 파괴합니다','exwindow.h','''
#include "ex.h"

virtual uint32 ExWindow::destroy();
''',[],'''
하위 위젯을 모두 파괴한 뒤 운영체제 창을 닫습니다. 각 위젯에는 `Ex_CbDestroyed`를, 창의 필터와 핸들러에는 `WM_DESTROY`를 전달합니다.

이 창이 `ExApp::mainWnd`이면 `mainWnd`를 `nullptr`로 바꾸고 메인 루프를 끝냅니다.
''','- 0: 파괴했습니다.\n- 1: 이미 파괴된 창입니다.',None,'''
void closeWindow(ExWindow* wnd) {
    if (wnd->getFlags(Ex_Destroyed) == 0U) {
        wnd->destroy();     // 메모리는 다음 collect()에서 회수
    }
}
''',G,['호출한 뒤에는 창 포인터를 저장해 두지 마세요. 다음 `ExApp::collect()` 이후에는 해제된 메모리입니다.','`showWindow()`로 표시하지 않은 창은 핸들이 없으므로 `mainWnd`가 비워지지 않고 메인 루프도 끝나지 않습니다.'],['widget/destroy','app/collect','app/quit'])

P('window/flush','ExWindow::flush(), ExWindow::paint()','창의 내용을 화면에 출력합니다','exwindow.h','''
#include "ex.h"

uint32 ExWindow::flush();
uint32 ExWindow::paint();

ExFlushFunc flushFunc;   // flush()가 호출하는 함수
ExFlushFunc paintFunc;   // paint()가 호출하는 함수
''',[],'''
`flush()`는 `flushFunc`를, `paint()`는 `paintFunc`를 호출합니다. 두 번째 인자로 캔버스의 갱신 영역(`canvas->update`)을 전달합니다. `flush()`는 메인 루프가 매 바퀴마다, `paint()`는 `WM_PAINT`를 처리할 때 호출합니다.

출력 함수는 먼저 `render()`를 호출해 변경된 위젯을 캔버스에 그리고, 그 결과를 화면으로 복사합니다. Windows용 기본 함수는 이 과정을 모두 처리합니다. Linux용 기본 함수는 비어 있으므로 `flushFunc`를 직접 지정해야 합니다.
''','항상 0입니다.',None,'''
// 캔버스의 변경된 영역을 화면 표면으로 복사합니다.
struct Screen {
    cr_t* out = nullptr;            // 화면에 연결된 cairo 컨텍스트

    void onFlush(ExWindow* wnd, const ExRegion* update) {
        wnd->render();              // 변경된 위젯을 캔버스에 그림
        cr_set_source_surface(out, cr_get_target(wnd->canvas->cr), 0., 0.);
        cr_paint(out);
    }
};

void connect(ExWindow* wnd, Screen* screen) {
    wnd->flushFunc = ExFlushFunc(screen, &Screen::onFlush);
}
''',G,['`render()`가 끝나면 `canvas->update`는 비워집니다. 변경된 부분만 복사하려면 컬링 결과까지 반영되도록 별도로 영역을 모아야 합니다. `render()` 전의 값에는 위젯 이동이나 표시 변경으로 생긴 영역이 아직 없습니다.'],['window/render','widget/damage','type/funcs'])

P('window/render','ExWindow::render()','변경된 위젯을 캔버스에 그립니다','exwindow.h','''
#include "ex.h"

uint32 ExWindow::render();
''',[],'''
표시할 위젯의 `drawFunc`를 뒤에서 앞 순서로 호출해 `canvas`에 그립니다. 화면으로 출력하지는 않습니다.

- 위젯의 위치, 크기, 표시 상태, 불투명 설정이 바뀌었으면 각 위젯의 보이는 영역을 다시 계산합니다.
- 불투명 위젯에 완전히 가려진 위젯은 그리지 않습니다.
- `damage()`로 표시한 위젯과 갱신 영역에 걸친 위젯만 그립니다. 바뀐 것이 없으면 `drawFunc`를 호출하지 않습니다.

`drawFunc`의 네 번째 인자는 이번에 그릴 영역입니다.
''','항상 0입니다.',None,'''
static void drawLabel(void*, ExCanvas* canvas,
                      const ExWgtRes* wgt, const ExRegion* damage) {
    const char* text = static_cast<const char*>(wgt->getData());
    ExCairo cr(canvas, damage);
    ExCairo::Rect rc(wgt->calcRect());
    cr.fill_rect_rgba(rc, ExCairo::Color(.2, .2, .2));
    cr.set_font(cr_get_font_face(cr), 16.);     // 기본 글꼴, 16픽셀
    cr.show_text(text, ExCairo::Color(1., 1., 1.), rc,
                 ExCairo::Center | ExCairo::VCenter);
}

void setLabel(ExWidget* wgt, const char* text) {
    wgt->setData((void*)text);      // 문자열은 복사되지 않음
    wgt->drawFunc = ExDrawFunc(drawLabel, (void*)nullptr);
    wgt->damage();
}
''',G,['`canvas`가 없으면 호출하면 안 됩니다.','`drawFunc` 안에서 위젯을 이동하거나 파괴하지 마세요.'],['window/flush','widget/damage','widget/calcrect','draw/excairo'])

P('window/givefocus','ExWindow::giveFocus()','위젯에 포커스를 줍니다','exwindow.h','''
#include "ex.h"

ExWidget* ExWindow::giveFocus(ExWidget* newFocus);
''',[('newFocus','포커스를 받을 위젯입니다. `nullptr`이면 포커스를 없앱니다.')],'''
포커스는 최상위 창에서 대상 위젯까지의 경로 전체에 적용됩니다. 이전 경로에만 있던 위젯은 `Ex_Focused`가 꺼지고 `Ex_CbLostFocus`를, 새 경로에 추가된 위젯은 `Ex_Focused`가 켜지고 `Ex_CbGotFocus`를 받습니다. 두 경로에 함께 있는 위젯에는 알리지 않습니다.

콜백의 `cbinfo->subtype`이 1이면 포커스를 직접 잃거나 얻은 위젯이고, 0이면 그 상위 위젯입니다. `cbinfo->data`는 `newFocus`입니다. `Ex_FocusRender` 플래그가 있는 위젯은 자동으로 다시 그립니다.
''','호출이 끝난 뒤 포커스를 가진 위젯입니다. 다음 경우에는 포커스를 바꾸지 않고 현재 위젯을 반환합니다.\n\n- `newFocus`에 `Ex_Blocked` 플래그가 있습니다.\n- `newFocus`가 보이지 않습니다.\n- `newFocus`가 다른 창에 속합니다.',None,'''
bool focusTo(ExWidget* wgt) {
    ExWindow* wnd = wgt->getWindow();
    return (wnd != nullptr) && (wnd->giveFocus(wgt) == wgt);
}
''',G,['`Ex_Blocked`는 대상 위젯만 검사합니다. 상위 위젯이 막혀 있어도 하위 위젯은 포커스를 받습니다.','콜백에서 포커스 이동을 거부할 수 없습니다. 헤더 주석의 거부 동작은 구현되어 있지 않습니다.'],['window/movefocus','widget/flags','type/cbtype'])

P('window/movefocus','ExWindow::moveFocus()','방향에 따라 포커스를 옮깁니다','exwindow.h','''
#include "ex.h"

ExWidget* ExWindow::moveFocus(uint32 dir);
''',[('dir','이동 방향입니다.\n\n- `Ex_DirUp`: 이전 형제\n- `Ex_DirDown`: 다음 형제\n- `Ex_DirLeft`: 부모\n- `Ex_DirRight`: 첫 번째 자식')],'''
현재 포커스를 기준으로 위젯 트리를 따라 이동합니다. 화면 위치는 고려하지 않습니다. 형제 사이에서는 마지막 다음이 첫 번째로 이어집니다.

포커스를 가진 위젯이 없을 때는 `Ex_DirUp`과 `Ex_DirLeft`는 창으로, 나머지는 트리의 마지막 위젯으로 이동합니다.
''','이동한 뒤 포커스를 가진 위젯입니다. 이동할 곳이 없으면 현재 위젯입니다.',None,'''
uint32 onKey(void*, ExWindow* wnd, ExCbInfo* cbinfo) {
    if (cbinfo->exmsg->message == WM_KEYDOWN) {
        switch (cbinfo->exmsg->wParam) {
            case VK_UP:   wnd->moveFocus(Ex_DirUp);   return Ex_Break;
            case VK_DOWN: wnd->moveFocus(Ex_DirDown); return Ex_Break;
        }
    }
    return Ex_Continue;
}

void enableArrowKeys(ExWindow* wnd) {
    wnd->addHandler(onKey, (void*)nullptr);
}
''',G,['막혀 있거나 숨은 형제를 만나면 건너뛰지 않고 그 자리에 멈춥니다.','헤더에 예제용(sample)으로 표시된 함수입니다. 화면 배치에 맞는 이동이 필요하면 `giveFocus()`로 직접 구현하세요.'],['window/givefocus','window/handler'])

_mw='''`{k}`의 인자는 사용자 데이터, 창, 콜백 정보입니다. `cbinfo->exmsg`가 원본 메시지를 가리킵니다.'''
P('window/filter','ExWindow::addFilter(), ExWindow::removeFilter()','기본 처리 전에 메시지를 받는 콜백을 관리합니다','exwindow.h','''
#include "ex.h"

void ExWindow::addFilter(uint32 (*f)(A*, W*, C*), A* d, const uint8 prio = 5U);
void ExWindow::addFilter(A* d, uint32 (A::*f)(W*, C*), const uint8 prio = 5U);
void ExWindow::addFilter(const ExCallback& cb, const uint8 prio = 5U);
void ExWindow::removeFilter(const ExCallback& cb);
''',[('f','콜백 함수나 멤버 함수입니다. `W`는 `ExWidget`, `C`는 `ExCbInfo`에서 파생된 타입이어야 합니다.'),('d','콜백에 전달할 데이터 또는 멤버 함수를 호출할 객체입니다.'),('prio','우선순위입니다. 값이 작을수록 먼저 호출합니다. 같은 값이면 나중에 추가한 것이 먼저입니다.'),('cb','미리 만든 콜백입니다. 제거할 때는 함수와 데이터가 같은 첫 번째 항목을 찾습니다.')],'''
메시지는 필터, 라이브러리의 기본 처리, 핸들러 순서로 전달됩니다. 필터가 `Ex_Break`를 반환하면 기본 처리와 핸들러로 넘어가지 않습니다. 특정 입력을 막거나 전역 단축키를 먼저 처리할 때 사용합니다.

콜백의 `cbinfo->type`은 `Ex_CbFilter`이고 `cbinfo->exmsg`가 원본 메시지입니다.
''','없습니다.',None,'''
// 잠금 화면: 모든 포인터 입력을 막습니다.
static uint32 blockPointer(void*, ExWindow*, ExCbInfo* cbinfo) {
    const int32 msg = cbinfo->exmsg->message;
    const bool pointer = (msg >= WM_MOUSEFIRST) && (msg <= WM_MOUSELAST);
    return pointer ? Ex_Break : Ex_Continue;
}
static const ExCallback gBlocker(blockPointer, (void*)nullptr);

void lockInput(ExWindow* wnd)   { wnd->addFilter(gBlocker, 0U); }
void unlockInput(ExWindow* wnd) { wnd->removeFilter(gBlocker); }
''',G,['`cbinfo->exmsg`는 콜백 안에서만 유효합니다. 필요한 값은 복사해 두세요.','같은 콜백을 여러 번 추가하면 추가한 횟수만큼 호출하며, `removeFilter()`는 한 번에 하나만 제거합니다.','콜백 안에서 새 콜백을 추가하면 바로 뒤 순서의 기존 콜백이 이번 한 번은 호출되지 않을 수 있습니다.'],['window/handler','widget/addlistener','type/retcode','type/input'])

P('window/handler','ExWindow::addHandler(), ExWindow::removeHandler()','기본 처리 후에 메시지를 받는 콜백을 관리합니다','exwindow.h','''
#include "ex.h"

void ExWindow::addHandler(uint32 (*f)(A*, W*, C*), A* d, const uint8 prio = 5U);
void ExWindow::addHandler(A* d, uint32 (A::*f)(W*, C*), const uint8 prio = 5U);
void ExWindow::addHandler(const ExCallback& cb, const uint8 prio = 5U);
void ExWindow::removeHandler(const ExCallback& cb);
''',[('f','콜백 함수나 멤버 함수입니다.'),('d','콜백에 전달할 데이터 또는 멤버 함수를 호출할 객체입니다.'),('prio','우선순위입니다. 값이 작을수록 먼저 호출합니다.'),('cb','미리 만든 콜백입니다.')],'''
라이브러리의 기본 처리가 끝난 메시지를 받습니다. 키 입력과 앱이 정의한 메시지를 처리하기에 알맞은 자리입니다. libex2는 키 입력을 위젯 리스너로 보내지 않으므로 키는 창의 필터나 핸들러에서 처리해야 합니다.

콜백의 `cbinfo->type`은 `Ex_CbHandler`입니다.
''','없습니다.',None,'''
constexpr int32 WM_APP_REFRESH = WM_APP + 1;

struct MainView {
    uint32 onMessage(ExWindow* wnd, ExCbInfo* cbinfo) {
        const ExMsg* em = cbinfo->exmsg;
        if (em->message == WM_APP_REFRESH) {
            wnd->damage();
            return Ex_Break;
        }
        if ((em->message == WM_KEYDOWN) && (em->wParam == VK_ESCAPE)) {
            ExQuitMainLoop();
            return Ex_Break;
        }
        return Ex_Continue;
    }
    void attach(ExWindow* wnd) {
        wnd->addHandler(this, &MainView::onMessage);
    }
};
''',G,['`WM_PAINT`와 `WM_ERASEBKGND`는 기본 처리에서 끝나므로 핸들러로 오지 않습니다. 이 메시지가 필요하면 필터를 사용하세요.','객체를 해제하기 전에 `removeHandler()`로 등록을 지우세요.'],['window/filter','msg/emit','type/input'])
