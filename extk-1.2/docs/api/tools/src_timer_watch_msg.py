from core import *
sec('timer','ExTimer 타이머')
P('timer/init','ExTimer::init()','타이머에 콜백을 연결합니다','extimer.h','''
#include "ex.h"

void ExTimer::init(ExWatch* watch, uint32 (*f)(A*, B*, C*), A* d, B* obj = nullptr);
void ExTimer::init(ExWatch* watch, A* d, uint32 (A::*f)(B*, C*), B* obj = nullptr);
void ExTimer::setup(ExWatch* watch, const ExCallback& callback,
                    const void* object = nullptr);
''',[('watch','타이머를 실행할 Watch입니다. `nullptr`이면 `exWatchLast`(보통 GUI Watch)를 사용합니다.'),('f, callback','만료될 때 호출할 함수입니다.'),('d','콜백에 전달할 데이터 또는 멤버 함수를 호출할 객체입니다.'),('obj, object','콜백의 두 번째 인자로 전달할 객체입니다. `nullptr`이면 타이머 자신을 전달합니다.')],'''
타이머를 시작하기 전에 한 번 호출합니다. 콜백은 `watch`의 스레드에서 실행됩니다. GUI Watch의 타이머라면 콜백에서 위젯을 바로 다룰 수 있습니다.

콜백이 받는 `cbinfo->type`은 `Ex_CbTimer`, `cbinfo->data`는 만료된 타이머의 주소입니다. 타이머마다 32바이트의 사용자 공간(`u64`, `u32`, `ptr`)이 있습니다.
''','없습니다.',None,'''
struct Blinker {
    ExTimer timer;
    ExWidget* target;

    uint32 onTimer(ExTimer*, ExCbInfo*) {
        target->setVisible(!target->isFlagVisible());
        return Ex_Continue;
    }
    void start(ExWidget* wgt) {
        target = wgt;
        timer.init(nullptr, this, &Blinker::onTimer);
        timer.start(500, 500);
    }
};
''','타이머가 멈춘 상태라면 모든 스레드',['타이머 객체는 동작하는 동안 살아 있어야 합니다. 함수의 지역 변수로 만들지 마세요.','동작 중인 타이머를 다른 `watch`로 바꾸려면 먼저 `stop()`을 호출하세요.'],['timer/start','timer/stop','watch/init'])

P('timer/start','ExTimer::start()','타이머를 시작합니다','extimer.h','''
#include "ex.h"

void ExTimer::start(uint32 initial, uint32 repeat = 0U);
''',[('initial','첫 만료까지의 시간(밀리초)입니다. 0이면 다음 루프에서 바로 만료됩니다.'),('repeat','이후 반복 간격(밀리초)입니다. 0이면 한 번만 실행합니다.')],'''
이미 동작 중이면 멈추고 새 값으로 다시 시작합니다. 콜백 안에서 자기 자신을 다시 시작할 수도 있습니다.

콜백의 반환값에 따라 반복 여부가 달라집니다.

- `Ex_Continue`: `repeat` 간격으로 계속합니다.
- `Ex_Remove` 또는 `Ex_Break`: 반복하지 않고 멈춥니다.
- `Ex_Halt`: 타이머를 실행하는 Watch의 루프를 끝냅니다.

처리가 늦어져 만료 시각을 놓치면 밀린 횟수만큼 몰아서 호출하지 않고 한 번만 호출합니다.
''','없습니다.',None,'''
static uint32 onTick(int32* remain, ExTimer*, ExCbInfo*) {
    if (--(*remain) <= 0) {
        return Ex_Remove;       // 마지막 호출: 반복을 멈춤
    }
    return Ex_Continue;
}

void countdown() {
    static ExTimer timer;
    static int32 remain;
    remain = 10;
    timer.init(nullptr, onTick, &remain);
    timer.start(1000, 1000);    // 1초 간격으로 10번
}
''','모든 스레드. 다른 스레드에서 호출하면 Watch가 대기 상태로 들어갈 때까지 기다립니다.',['`init()`을 먼저 호출해야 합니다. 그러지 않으면 프로그램이 종료됩니다.','만료 시각은 현재 시각이 아니라 Watch가 마지막으로 깨어난 시각(`getTick()`)을 기준으로 계산합니다. 타이머와 메시지 콜백에서는 차이가 거의 없습니다. 그러나 `ioAdd()` 콜백이나 다른 스레드에서 시작하면 그동안 대기한 시간만큼 일찍 만료됩니다. 300ms 대기한 뒤 I/O 콜백에서 `start(200)`을 호출하자 곧바로 만료되었습니다.','정확한 간격이 필요하면 I/O 콜백에서는 `ExEmitMessage()`로 메시지를 보내고, 그 메시지를 받는 창 핸들러에서 타이머를 시작하세요.'],['timer/init','timer/stop','watch/tick','type/retcode'])

P('timer/stop','ExTimer::stop(), ExTimer::fini()','타이머를 멈춥니다','extimer.h','''
#include "ex.h"

void ExTimer::stop();
void ExTimer::fini();
''',[],'''
`stop()`은 타이머를 멈춥니다. `init()`에서 정한 콜백은 남아 있으므로 `start()`로 다시 시작할 수 있습니다. 멈춘 타이머에 호출해도 안전합니다.

`fini()`는 타이머를 멈추고 Watch와의 연결도 끊습니다. 소멸자가 자동으로 호출합니다.
''','없습니다.',None,'''
struct Poller {
    ExTimer timer;

    void pause()  { timer.stop(); }
    void resume() { timer.start(0U, 200U); }
};
''','- `stop()`: 모든 스레드\n- `fini()`: Watch를 잠그지 않으므로 해당 Watch의 스레드에서 호출하거나 먼저 `enter()`로 잠그세요.',['콜백이 사용하는 객체를 해제하기 전에 타이머를 먼저 멈추세요.'],['timer/start','widget/destroy'])

sec('watch','ExWatch와 스레드')
P('watch/init','ExWatch::init()','Watch를 초기화하고 필요하면 스레드를 만듭니다','exwatch.h','''
#include "ex.h"

explicit ExWatch::ExWatch(const char* name);
bool ExWatch::init(size_t max_iomux = 256UL, size_t stacksize = 1048576UL);

ExHookProc hookStartup;     // 루프 시작 전에 호출
ExHookProc hookProcess;     // 루프 본체 (기본값: ExWatch::process)
ExHookProc hookCleanup;     // 루프가 끝난 뒤 호출
''',[('name','Watch 이름입니다. 문자열을 복사하지 않으므로 상수를 넘기세요.'),('max_iomux','감시할 수 있는 파일 디스크립터 수입니다. 라이브러리가 쓰는 타이머와 깨우기용 2개를 포함합니다.'),('stacksize','새 스레드의 스택 크기(바이트)입니다. 0이면 스레드를 만들지 않고 현재 스레드에서 사용합니다.')],'''
Watch는 파일 디스크립터와 타이머를 감시하고 콜백을 호출하는 이벤트 루프입니다. Linux에서는 epoll을 사용합니다.

- **GUI 스레드**: `ExApp::init()`을 먼저 호출한 뒤 `init(16UL, 0UL)`로 초기화하고 `ExMainLoop()`를 실행합니다.
- **보조 스레드**: 기본 인자로 초기화하면 새 스레드에서 루프가 시작됩니다. 통신이나 장치 입력처럼 GUI와 나눌 작업에 사용합니다.

`hookStartup`과 `hookCleanup`은 새 스레드에서 실행됩니다. `init()`을 호출하기 전에 지정하세요.
''','성공하면 `true`, 준비나 스레드 생성에 실패하면 `false`입니다.',None,'''
class DeviceWatch : public ExWatch {
public:
    DeviceWatch() noexcept : ExWatch("Device") {
        hookStartup = ExHookProc(this, &DeviceWatch::onStartup);
        hookCleanup = ExHookProc(this, &DeviceWatch::onCleanup);
    }
protected:
    uint32 onStartup(uint32) { /* 장치 열기, ioAdd() */ return Ex_Continue; }
    uint32 onCleanup(uint32) { /* 장치 닫기 */ return Ex_Continue; }
};

static DeviceWatch gDevice;

bool startDevice() { return gDevice.init(); }
void stopDevice()  { gDevice.fini(); }
''','Watch를 만든 스레드',['같은 Watch를 두 번 초기화하지 마세요. 다시 시작하려면 새 객체를 만드세요.'],['watch/fini','watch/ioadd','watch/enter','app/mainloop'])

P('watch/fini','ExWatch::fini()','Watch를 멈추고 자원을 정리합니다','exwatch.h','''
#include "ex.h"

bool ExWatch::fini();
''',[],'''
루프에 정지를 요청하고 스레드가 끝날 때까지 기다린 다음 감시 목록과 타이머를 정리합니다. 스레드는 처리 중인 콜백을 마치고 `hookCleanup`을 실행한 뒤 끝납니다. 소멸자도 이 함수를 호출합니다.
''','스레드가 정상으로 끝났거나 실행 중인 스레드가 없으면 `true`, 그렇지 않으면 `false`입니다.',None,'''
void stopWorker(ExWatch& worker) {
    if (!worker.fini()) {
        dprint1("worker join failed\\n");
    }
}
''','해당 Watch가 아닌 다른 스레드',['보조 Watch의 콜백 안이나 그 Watch를 `enter()`로 잠근 상태에서 호출하면 서로를 기다리며 멈춥니다.','보조 스레드가 GUI Watch의 잠금을 기다리고 있을 수 있습니다. 그런 구조라면 GUI Watch를 `leave()`로 풀고 호출한 뒤 다시 잠그세요.','GUI Watch는 대기할 스레드가 없어 `false`를 반환하고 assert 메시지를 남깁니다. GUI 루프는 `ExQuitMainLoop()`로 끝내세요.'],['watch/init','watch/halt'])

P('watch/ioadd','ExWatch::ioAdd()','파일 디스크립터 감시를 시작합니다','exwatch.h','''
#include "ex.h"

bool ExWatch::ioAdd(uint32 (*f)(void*, const epoll_event*), void* d,
                    const ExOsFd mux_fd, const uint32 events = EPOLLIN | EPOLLERR);
bool ExWatch::ioAdd(A* d, uint32 (A::*f)(T*),
                    const ExOsFd mux_fd, const uint32 events = EPOLLIN | EPOLLERR);
''',[('f','이벤트가 생기면 호출할 함수입니다.'),('d','콜백에 전달할 데이터 또는 멤버 함수를 호출할 객체입니다.'),('mux_fd','감시할 파일 디스크립터입니다. Windows에서는 대기할 수 있는 핸들입니다.'),('events','감시할 이벤트입니다. `EPOLLIN`, `EPOLLOUT` 등을 `|`로 묶습니다.')],'''
소켓, 시리얼 포트, 파이프 등의 입출력을 Watch의 루프에서 처리합니다. 콜백은 Watch의 스레드에서 실행되며, `ev->data.fd`와 `ev->events`로 어떤 이벤트인지 확인합니다.
''','성공하면 `true`입니다. 감시 개수가 `max_iomux`를 넘거나, 이미 등록되어 있거나, 감시할 수 없는 디스크립터이면 `false`입니다.',None,'''
struct SerialPort {
    int32 fd = -1;

    uint32 onReadable(const epoll_event* ev) {
        char buf[256];
        const ssize_t len = read(ev->data.fd, buf, sizeof(buf));
        if (len > 0) {
            // 받은 데이터를 처리합니다
        }
        return Ex_Continue;
    }
    bool attach(ExWatch* watch) {
        return watch->ioAdd(this, &SerialPort::onReadable, fd);
    }
};
''','모든 스레드. Watch가 처리 중이면 대기 상태로 들어갈 때까지 기다립니다.',['들어온 데이터를 읽지 않으면 콜백이 계속 호출됩니다.','Linux에서는 콜백이 `Ex_Remove`를 반환해도 감시가 해제되지 않습니다. `ioDel()`을 호출하세요.','이미 등록된 디스크립터로 다시 호출하면 `false`를 반환하지만 콜백은 새 것으로 바뀝니다. 변경할 때는 `ioMod()`를 사용하세요.','일반 파일은 epoll로 감시할 수 없습니다.'],['watch/iomod','watch/iodel','watch/init','timer/start'])

P('watch/iomod','ExWatch::ioMod()','감시 중인 이벤트와 콜백을 바꿉니다','exwatch.h','''
#include "ex.h"

bool ExWatch::ioMod(uint32 (*f)(void*, const epoll_event*), void* d,
                    const ExOsFd mux_fd, const uint32 events = EPOLLIN | EPOLLERR);
bool ExWatch::ioMod(A* d, uint32 (A::*f)(T*),
                    const ExOsFd mux_fd, const uint32 events = EPOLLIN | EPOLLERR);
''',[('f, d','새 콜백과 데이터입니다. 이벤트만 바꿀 때도 다시 지정해야 합니다.'),('mux_fd','`ioAdd()`로 등록한 디스크립터입니다.'),('events','새로 감시할 이벤트입니다.')],'''
등록된 항목의 콜백과 이벤트를 모두 새 값으로 바꿉니다. 보낼 데이터가 있을 때만 `EPOLLOUT`을 켜는 방식으로 자주 사용합니다.
''','성공하면 `true`, 등록되지 않은 디스크립터이면 `false`입니다.',None,'''
struct Sender {
    int32 fd;
    ExWatch* watch;

    uint32 onEvent(const epoll_event* ev) {
        if ((ev->events & EPOLLOUT) != 0U) {
            // 남은 데이터를 보내고, 다 보냈으면 EPOLLOUT을 끕니다
            watch->ioMod(this, &Sender::onEvent, fd, EPOLLIN);
        }
        return Ex_Continue;
    }
    void requestSend() {
        watch->ioMod(this, &Sender::onEvent, fd, EPOLLIN | EPOLLOUT);
    }
};
''','모든 스레드',[],['watch/ioadd','watch/iodel'])

P('watch/iodel','ExWatch::ioDel()','파일 디스크립터 감시를 끝냅니다','exwatch.h','''
#include "ex.h"

bool ExWatch::ioDel(const ExOsFd mux_fd);
''',[('mux_fd','감시를 끝낼 디스크립터입니다.')],'''
감시 목록에서 제거합니다. 디스크립터는 닫지 않으므로 이어서 직접 닫아야 합니다.
''','성공하면 `true`입니다. 등록되지 않았거나 Watch가 이미 정지 상태이면 `false`입니다.',None,'''
void closeDevice(ExWatch* watch, int32& fd) {
    if (fd != -1) {
        (void)watch->ioDel(fd);     // 닫기 전에 감시부터 해제
        close(fd);
        fd = -1;
    }
}
''','모든 스레드',['디스크립터를 닫기 전에 호출하세요. 먼저 닫으면 목록에 남은 항목이 같은 번호의 새 디스크립터와 충돌할 수 있습니다.','콜백 안에서는 자기 디스크립터만 제거하세요. 같은 차례에 처리를 기다리는 다른 항목을 제거하면 해제된 메모리를 참조할 수 있습니다.'],['watch/ioadd','watch/iomod'])

P('watch/enter','ExWatch::enter(), ExWatch::leave()','Watch를 잠그거나 풉니다','exwatch.h','''
#include "ex.h"

bool ExWatch::enter() const;
bool ExWatch::leave() const;
''',[],'''
Watch의 콜백은 잠금을 가진 상태로 실행되고, 이벤트를 기다리는 동안에만 잠금이 풀립니다. 다른 스레드에서 `enter()`를 호출하면 콜백이 실행되지 않는 순간을 얻을 수 있습니다. 보조 스레드에서 위젯을 다룰 때는 반드시 GUI Watch(`exWatchDisp`)를 잠그세요.

같은 스레드에서 여러 번 잠글 수 있으며 잠근 횟수만큼 풀어야 합니다.
''','- `enter()`: 잠그면 `true`입니다.\n- `leave()`: 풀면 `true`입니다.',None,'''
// 보조 스레드에서 위젯 값을 바꿉니다.
void updateFromWorker(ExWidget* gauge, int32 value) {
    exWatchDisp->enter();
    gauge->value = value;
    gauge->damage();
    exWatchDisp->leave();
    exWatchDisp->wakeup();      // GUI 루프를 깨워 화면을 갱신
}
''','모든 스레드',['잠금만으로는 GUI 루프가 깨어나지 않습니다. 화면을 바로 갱신하려면 `wakeup()`을 호출하세요.','두 Watch를 잠글 때는 항상 같은 순서로 잠그세요.','잠근 채 오래 걸리는 작업을 하면 화면이 멈춥니다. 값만 전달할 때는 `ExEmitMessage()`가 더 안전합니다.'],['watch/wakeup','msg/emit','sync/mutex'])

P('watch/wakeup','ExWatch::wakeup()','대기 중인 Watch를 깨웁니다','exwatch.h','''
#include "ex.h"

bool ExWatch::wakeup() const;
''',[],'''
이벤트를 기다리는 루프를 바로 한 바퀴 돌게 합니다. GUI Watch라면 쌓인 메시지를 처리하고 화면을 갱신합니다. `ExEmitMessage()`, `PostMessage()`, `ExTimer::start()`는 필요할 때 내부에서 호출하므로 따로 부르지 않아도 됩니다.
''','성공하면 `true`입니다.',None,'''
void requestRedraw(ExWidget* wgt) {
    exWatchDisp->enter();
    wgt->damage();
    exWatchDisp->leave();
    exWatchDisp->wakeup();
}
''','모든 스레드',['`init()`으로 초기화한 Watch에만 호출하세요.'],['watch/enter','msg/emit'])

P('watch/halt','ExWatch::setHalt(), ExWatch::getHalt()','Watch의 루프를 끝내도록 요청하거나 상태를 읽습니다','exwatch.h','''
#include "ex.h"

uint32 ExWatch::setHalt(uint32 r = Ex_Halt);
uint32 ExWatch::getHalt() const;
''',[('r','`Ex_Halt` 비트를 포함한 값입니다. 보통 기본값을 사용합니다.')],'''
`setHalt()`는 정지 상태를 기록하고 루프를 깨웁니다. 처리 중인 콜백이 끝나면 루프가 종료됩니다. 콜백에서 `Ex_Halt`를 반환해도 같은 결과가 됩니다.

`fini()`와 달리 스레드가 끝날 때까지 기다리지 않습니다.
''','둘 다 현재 정지 상태 값입니다. 0이면 실행 중이며, `ExIsHalt()`로 확인할 수 있습니다.',None,'''
bool isRunning(const ExWatch& watch) {
    return !ExIsHalt(watch.getHalt());
}

void requestStop(ExWatch& worker) {
    worker.setHalt();       // 요청만 하고 바로 돌아옴
}
''','모든 스레드',['정지 상태를 되돌리는 함수는 없습니다. 멈춘 Watch는 다시 사용할 수 없습니다.'],['watch/fini','app/quit','type/retcode'])

P('watch/tick','ExWatch::getTick(), getTickMs(), ExGetTickCount()','경과 시간을 구합니다','exwatch.h','''
#include "ex.h"

uint64 ExWatch::getTick() const;
uint32 ExWatch::getTickMs() const;
static uint64 ExWatch::tickAppLaunch;

uint64 ExGetTickCount();        // extypes.h
''',[],'''
- `ExGetTickCount()`: 호출한 순간의 단조 증가 시각(마이크로초)입니다. 시스템 시계를 바꿔도 영향을 받지 않습니다.
- `getTick()`: Watch가 마지막으로 깨어나 이벤트를 처리한 시각(마이크로초)입니다. 시스템 호출 없이 바로 읽습니다.
- `getTickMs()`: `getTick()`을 밀리초로 바꾼 32비트 값입니다.
- `tickAppLaunch`: 프로그램을 시작한 시각(마이크로초)입니다.
''','마이크로초 또는 밀리초 단위의 시각입니다.',None,'''
uint64 measureRender(ExWindow* wnd) {
    const uint64 begin = ExGetTickCount();
    wnd->render();
    return ExGetTickCount() - begin;        // 걸린 시간(마이크로초)
}
''','모든 스레드',['소요 시간을 잴 때는 `ExGetTickCount()`를 사용하세요. `getTick()`은 콜백이 실행되는 동안 바뀌지 않습니다.','`getTickMs()`는 약 49일마다 0으로 돌아갑니다.'],['timer/start'])

P('watch/thread','ExThread::create(), ExThread::join()','스레드를 만들고 끝나기를 기다립니다','exthread.h','''
#include "ex.h"

explicit ExThread::ExThread(const char* name);
bool ExThread::create(const Proc& proc, size_t stacksize = 1048576UL,
                      bool joinable = true);
bool ExThread::join(uint wait = 4000U);
static ExThread* ExThread::self();
''',[('name','스레드 이름입니다. 문자열을 복사하지 않으므로 상수를 넘기세요.'),('proc','스레드에서 실행할 함수입니다. 0을 반환해야 합니다.'),('stacksize','스택 크기(바이트)입니다.'),('joinable','`join()`으로 끝나기를 기다릴지 정합니다.'),('wait','기다릴 최대 시간(밀리초)입니다. Windows에서만 적용되며 Linux는 끝날 때까지 기다립니다.')],'''
이벤트 루프가 필요 없는 계산이나 파일 작업을 별도 스레드에서 실행합니다. 소켓이나 타이머를 다룬다면 `ExWatch`가 더 알맞습니다.

`self()`는 현재 스레드의 `ExThread` 객체를 반환합니다.
''','- `create()`, `join()`: 성공하면 `true`입니다. 시작하지 않았거나 `joinable`이 `false`인 스레드에 `join()`을 호출하면 `false`입니다.\n- `self()`: 현재 스레드의 객체입니다. `ExThread`로 만들지 않은 스레드에서는 `nullptr`입니다.',None,'''
constexpr int32 WM_APP_LOADED = WM_APP + 2;

class Loader : public ExThread {
public:
    Loader() noexcept : ExThread("Loader") {}

    uint32 run(ExThread*) {
        // 오래 걸리는 작업
        ExEmitMessage(WM_APP_LOADED, 0U);   // 끝났음을 GUI에 알림
        return 0U;
    }
    bool start() { return create(Proc(this, &Loader::run)); }
};
''','`join()`은 해당 스레드가 아닌 다른 스레드',['객체는 스레드가 끝날 때까지 살아 있어야 합니다. 소멸자는 스레드를 기다리지 않습니다.','Linux에서 스레드의 우선순위 설정은 아직 구현되지 않았습니다.'],['watch/init','watch/enter','msg/emit'])

sec('msg','메시지')
P('msg/emit','ExEmitMessage()','GUI 메시지 큐에 메시지를 넣습니다','exmessage.h','''
#include "ex.h"

ExMsg* ExEmitMessage(int32 message, uint32 wParam, int64 lParam = 0LL);
ExMsg* ExEmitMessage(const ExMsg* const em = nullptr);
''',[('message','메시지 번호입니다. 앱이 정의하는 메시지는 `WM_APP` 이상의 값을 사용합니다.'),('wParam, lParam','메시지와 함께 전달할 값입니다.'),('em','큐에 복사할 메시지입니다.')],'''
메시지를 큐에 넣고 GUI 루프를 깨웁니다. 메시지는 `ExApp::mainWnd`의 필터, 기본 처리, 핸들러 순서로 전달됩니다. 보조 스레드에서 GUI로 결과를 알릴 때 가장 안전한 방법입니다.
''','큐에 들어간 메시지의 포인터입니다. 큐(256개)가 가득 차면 `nullptr`을 반환하고 메시지는 버려집니다.',None,'''
constexpr int32 WM_APP_SENSOR = WM_APP + 10;

// 보조 스레드
bool reportSensor(uint32 id, int64 value) {
    return (ExEmitMessage(WM_APP_SENSOR, id, value) != nullptr);
}

// GUI 스레드
uint32 onSensor(ExWidget* gauge, ExWindow*, ExCbInfo* cbinfo) {
    if (cbinfo->exmsg->message != WM_APP_SENSOR) {
        return Ex_Continue;
    }
    gauge->value = static_cast<int32>(cbinfo->exmsg->lParam);
    gauge->damage();
    return Ex_Break;
}

void listenSensor(ExWindow* wnd, ExWidget* gauge) {
    wnd->addHandler(onSensor, gauge);
}
''','모든 스레드',['반환된 포인터는 성공 여부를 확인하는 데만 쓰세요. GUI 루프가 곧 그 자리를 다시 사용합니다.','짧은 간격으로 쏟아지는 데이터는 큐를 채울 수 있습니다. 최신 값만 저장하고 알림은 한 번만 보내는 방식이 좋습니다.','`ExApp::mainWnd`가 없거나 창 핸들이 `None`이면 메시지가 전달되지 않습니다.'],['msg/post','msg/ptr','window/handler','type/exmsg'])

P('msg/post','PostMessage()','특정 창으로 메시지를 보냅니다','exmessage.h','''
#include "ex.h"

bool PostMessage(HWND hwnd, int32 message, uint32 wparam = 0U, int64 lparam = 0LL);
''',[('hwnd','받을 창의 핸들입니다. `None`이면 `ExApp::mainWnd`로 보냅니다.'),('message','메시지 번호입니다.'),('wparam, lparam','메시지와 함께 전달할 값입니다.')],'''
같은 이름의 Windows API에 대응하는 Linux용 함수입니다. 메시지를 큐에 넣고 바로 돌아옵니다. 창이 여러 개일 때 받을 창을 지정할 수 있다는 점이 `ExEmitMessage()`와 다릅니다.
''','큐에 넣었으면 `true`, 큐가 가득 찼으면 `false`입니다.',None,'''
void sendEscape(ExWindow* wnd) {
    PostMessage(wnd->getHwnd(), WM_KEYDOWN, VK_ESCAPE, 0);
}
''','모든 스레드',['Windows에서는 운영체제의 `PostMessage()`가 호출됩니다.'],['msg/emit','window/handler'])

P('msg/ptr','ExEmitPtrMsg()','포인터 메시지를 큐에 넣습니다','exmessage.h','''
#include "ex.h"

ExMsg* ExEmitPtrMsg(int32 message, int32 pt_x, int32 pt_y);
''',[('message','`WM_MOUSEMOVE`, `WM_LBUTTONDOWN`, `WM_LBUTTONUP` 중 하나입니다.'),('pt_x, pt_y','창 기준 좌표입니다.')],'''
터치 장치나 입력 재생 도구에서 얻은 좌표를 GUI에 전달합니다. 메시지의 좌표(`pt`)와 시각(`time`)을 함께 채웁니다. 이후에는 실제 마우스 입력과 똑같이 처리됩니다.
''','큐에 들어간 메시지의 포인터입니다. 큐가 가득 차면 `nullptr`입니다.',None,'''
void tap(int32 x, int32 y) {
    ExEmitPtrMsg(WM_MOUSEMOVE, x, y);
    ExEmitPtrMsg(WM_LBUTTONDOWN, x, y);
    ExEmitPtrMsg(WM_LBUTTONUP, x, y);
}
''','모든 스레드',['오른쪽과 가운데 버튼 메시지는 위젯으로 전달되지 않습니다. 창의 필터나 핸들러에서만 받을 수 있습니다.'],['msg/emit','type/input','widget/hit'])

P('msg/peek','ExPeekMessage()','큐에서 메시지를 하나 꺼냅니다','exmessage.h','''
#include "ex.h"

// Linux
ExMsg* ExPeekMessage(ExMsg* em = nullptr);
// Windows
MSG* ExPeekMessage(MSG* msg = nullptr);
''',[('em, msg','꺼낸 메시지를 복사해 받을 변수입니다.')],'''
기다리지 않고 메시지를 하나 꺼냅니다. 메인 루프가 내부에서 사용하므로 보통은 직접 호출하지 않습니다. 사용자 정의 루프를 만들 때 사용합니다. 큐에 쌓인 특정 범위의 메시지를 버리려면 `exMsgList.filter(min, max)`를 사용하세요.
''','메시지가 있으면 `nullptr`이 아닌 값, 없으면 `nullptr`입니다.',None,'''
// 화면을 전환하면서 쌓여 있던 포인터 입력을 버립니다.
void dropPendingPointer() {
    (void)exMsgList.filter(WM_MOUSEFIRST, WM_MOUSELAST);
}
''','GUI 스레드',['꺼낸 메시지는 창으로 전달되지 않습니다. 확인만 하고 되돌릴 수 없습니다.','Windows에서는 `msg`를 생략하면 안 됩니다.','반환된 포인터 대신 `em`에 복사된 값을 사용하세요.'],['msg/emit','app/mainloop'])

sec('sync','동기화')
P('sync/event','ExEvent','스레드 사이의 신호를 주고받습니다','exevent.h','''
#include "ex.h"

bool ExEvent::init();
void ExEvent::fini();
bool ExEvent::setEvent(uint64 u64 = 1UL) const;
bool ExEvent::getEvent(uint64* u64 = nullptr) const;
bool ExEvent::signal() const;       // setEvent(1)
bool ExEvent::reset() const;        // getEvent()
bool ExEvent::isSignaled() const;
''',[('u64','`setEvent()`에서는 더할 값, `getEvent()`에서는 누적된 값을 받을 변수입니다.')],'''
Linux에서는 eventfd, Windows에서는 수동 리셋 이벤트를 감싼 클래스입니다. `setEvent()`를 여러 번 호출하면 값이 누적되고 `getEvent()`가 누적 값을 읽으면서 0으로 되돌립니다.

디스크립터로 변환되므로 `ExWatch::ioAdd()`에 바로 넘길 수 있습니다. 소멸자가 `fini()`를 호출합니다.
''','- `init()`, `setEvent()`, `getEvent()`, `signal()`, `reset()`: 성공하면 `true`입니다.\n- `isSignaled()`: 신호가 있으면 `true`입니다.',None,'''
struct Job {
    ExEvent ready;

    uint32 onReady(const epoll_event*) {
        uint64 count = 0UL;
        ready.getEvent(&count);     // 읽어야 신호가 꺼짐
        // count개의 작업을 처리합니다
        return Ex_Continue;
    }
    bool attach(ExWatch* watch) {
        return ready.init() && watch->ioAdd(this, &Job::onReady, ready);
    }
    void post() { ready.signal(); }     // 다른 스레드에서 호출
};
''','모든 스레드',['Linux에서 신호가 없을 때 `getEvent()`나 `reset()`을 호출하면 신호가 올 때까지 멈춥니다. Windows에서는 바로 돌아옵니다.','`isSignaled()`의 값은 Linux에서 내부 변수로 확인하므로 다른 스레드와 동시에 쓰면 정확하지 않을 수 있습니다.','`init()`은 한 번만 호출하세요.'],['watch/ioadd','sync/mutex'])

P('sync/mutex','ExMutex','재귀 잠금이 가능한 뮤텍스입니다','exevent.h','''
#include "ex.h"

bool ExMutex::lock() const;
bool ExMutex::unlock() const;
bool ExMutex::isowner() const;
''',[],'''
생성자가 초기화하므로 바로 사용할 수 있습니다. 같은 스레드에서 여러 번 잠글 수 있고 잠근 횟수만큼 풀어야 합니다. `isowner()`는 현재 스레드가 잠금을 가지고 있는지 확인합니다.

빠져나가는 경로가 여러 개인 함수에서는 `ExAutoLock`을 사용하는 편이 안전합니다.
''','- `lock()`, `unlock()`: 성공하면 `true`입니다.\n- `isowner()`: 현재 스레드가 잠갔으면 `true`입니다.',None,'''
class SharedValue {
    ExMutex mutex;
    int32 value = 0;
public:
    void set(int32 v) {
        mutex.lock();
        value = v;
        mutex.unlock();
    }
};
''','모든 스레드',['다른 스레드가 잠근 뮤텍스를 풀면 Linux에서는 트랩이 발생합니다.','Linux에서는 잠그지 않은 뮤텍스를 풀어도 로그만 남기고 `true`를 반환합니다.','디버그 빌드는 오래 기다리면 교착 상태로 보고 로그를 남깁니다.'],['sync/autolock','watch/enter'])

P('sync/autolock','ExAutoLock','범위를 벗어나면 자동으로 풀리는 잠금입니다','exevent.h','''
#include "ex.h"

explicit ExAutoLock::ExAutoLock(const ExMutex& mutex);
''',[('mutex','잠글 뮤텍스입니다.')],'''
생성할 때 잠그고 소멸할 때 풉니다. 중간에 `return`하거나 예외가 발생해도 잠금이 남지 않습니다. 복사할 수 없습니다.
''','없습니다.',None,'''
class Queue {
    ExMutex mutex;
    std::list<int32> items;
public:
    bool pop(int32* out) {
        ExAutoLock lock(mutex);
        if (items.empty()) {
            return false;           // 자동으로 풀림
        }
        *out = items.front();
        items.pop_front();
        return true;
    }
};
''','모든 스레드',['변수 이름을 꼭 붙이세요. 이름 없는 임시 객체로 만들면 그 줄에서 바로 풀립니다.'],['sync/mutex'])
