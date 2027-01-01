# ExIoHandle 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExIoHandle.md)

`ExIoHandle`은 `ExWatch`에 등록한 운영체제 디스크립터 하나를 소유합니다. 이 디스크립터의 입출력 이벤트를 연결된 수신자 하나에 전달합니다.

[libex2/excu/exstream.h](../../../../libex2/excu/exstream.h) · [libex2/excu/exstream.cpp](../../../../libex2/excu/exstream.cpp)

콘솔 앱은 `libec2`를 링크하고 다른 EXTK 헤더보다 `<excu2.h>`를 먼저 포함합니다. 아래 `ExMainLoop()` 예제는 `<extk2.h>`와 `libex2`를 사용합니다.

[`ExIoEvent`](#exioevent) · [`link`](#link) · [`linkDirect`](#link) · [`unlinkReceiver`](#link) · [`close`](#close) · [`isOpen`](#isopen) · [`getError`](#geterror) · [`exErrnoFromWin32`](#exerrnofromwin32) · [`exErrnoFromWinsock`](#exerrnofromwin32) · [`exWinsockStartup`](#exerrnofromwin32) · [`getHandle`](#gethandle) · [`getWatch`](#getwatch) · [`lifetime`](#lifetime) · [`setWaitTimeout`](#setwaittimeout) · [`getWaitTimeout`](#setwaittimeout) · [`setExpireTime`](#setexpiretime) · [`getExpireTime`](#setexpiretime) · [`refresh`](#setexpiretime) · [`getModel`](#getmodel) · [파생 핸들](#파생-핸들)

## ExIoEvent

핸들의 수신자에게 전달하는 이벤트입니다.

**Synopsis**

```cpp
#include <extk2.h>

inline constexpr int32 EX_TIMEDOUT = static_cast<int32>(std::errc::timed_out);

struct ExIoEvent {
    enum : uint32 {
        Opened   = 0x01U,
        Readable = 0x02U,
        Drained  = 0x04U,
        Closed   = 0x08U,
        Failed   = 0x10U,
        Timeout  = 0x20U,
        Dropped  = 0x40U,
        Expired  = 0x80U,
    };
    uint32 type;
    int32 error;
    size_t size;
};
```

**Library**

`libec2` / `libex2`

**Description**

이벤트는 나중에 완료되는 작업만 알립니다. 호출이 바로 실패하면 `false`를 반환하고 `getError()`에 `errno` 값을 남기며, `Failed`는 전달하지 않습니다.

**Value**

`type`에는 다음 값 중 하나가 들어 있습니다. `error`는 `Failed`일 때 `errno` 값, `Dropped`일 때 버린 이유이고, 그 밖에는 `0`입니다. `size`는 스트림의 `Readable`에서 `read()`가 반환할 수 있는 바이트 수입니다. 평소에는 버퍼의 입력 전체이고, [framer](ExStream.md#linkframer)가 입력을 나눌 때는 패킷 크기입니다. `Dropped`에서는 버린 바이트 수입니다. 다만 Windows에서 [입력 한도를 넘긴 데이터그램](ExDatagram.md#open)을 버리면 Winsock이 원래 길이를 알려 주지 않으므로 수신 버퍼에 지정한 크기를 기록합니다. 그 밖의 이벤트에서는 `0`입니다.

진행 중인 작업이 시간 초과로 실패하면 `type`은 `ExIoEvent::Failed`이고 `error`는 `EX_TIMEDOUT`입니다. `EX_TIMEDOUT`은 `std::errc::timed_out`에 해당하는 운영체제 오류 코드입니다. 핸들이 유휴 상태여서 `ExIoEvent::Timeout`이 발생하면 `error`는 `0`입니다.

| 값 | 전달 시점 |
| --- | --- |
| `Opened` | 진행 중이던 연결이 완료됐습니다. 이 이벤트 전에 쓴 데이터는 이어서 전송합니다. |
| `Readable` | 스트림이 새 입력을 버퍼에 받았거나 패킷을 완성했거나, 서버에 대기 중인 연결이 있습니다. |
| `Drained` | 로컬 송신 대기열이 비었습니다. 상대의 수신이나 처리 완료는 보장하지 않습니다. 즉시 끝난 쓰기는 알리지 않습니다. |
| `Closed` | 상대가 스트림을 닫았거나 `flushAndClose()`가 끝났습니다. 버퍼에 남은 입력은 계속 읽을 수 있습니다. |
| `Failed` | 입출력 오류로 핸들이 닫혔습니다. |
| `Timeout` | [대기 시간](#setwaittimeout) 동안 입출력이 없었습니다. 유휴 상태가 이어지면 반복합니다. |
| `Dropped` | 스트림이 전달하거나 보낼 수 없는 데이터를 버렸습니다. 완성될 수 없는 패킷이나 입력 한도를 넘긴 데이터그램은 `EMSGSIZE`, 데이터그램에서 framer가 나누지 못한 나머지는 `EBADMSG`, framer가 없는 데이터그램 스트림은 `ENOMSG`, OS가 거부한 큐의 데이터그램은 그 `errno` 값입니다. 스트림은 열린 상태로 남습니다. |
| `Expired` | 앱이 [유효 기간](#setexpiretime) 안에 `refresh()`를 호출하지 않았습니다. 갱신하지 않으면 같은 간격으로 반복합니다. |

**Classification**

입출력. 콜백 안에서 수신자가 읽습니다.

**See also**

[`ExIoHandle::link`](#link) · [`ExStream::read`](ExStream.md#read) · [`ExServer::accept`](ExServer.md#accept) · [`ExDatagram::receiveFrom`](ExDatagram.md#receivefrom) · [예제](#examples)

## link

이 핸들의 이벤트를 처리할 수신자를 연결합니다.

**Synopsis**

```cpp
#include <extk2.h>

template <typename A, typename W, typename C>
ExLink link(A* receiver, uint32 (A::*method)(W*, C*));

template <typename A, typename W, typename C>
ExLink link(const ExWeakLife& life, A* receiver, uint32 (A::*method)(W*, C*));

template <typename A, typename W, typename C>
bool linkDirect(A* receiver, uint32 (A::*method)(W*, C*));
void unlinkReceiver() noexcept;
```

**Arguments**

- `life` — 만료되면 연결을 끝내는 토큰입니다. 첫 번째 형식은 `receiver->lifetime()`을 사용합니다.
- `receiver` — 이벤트를 처리할 멤버 함수를 가진 객체입니다.
- `method` — 핸들을 `W*`로, 이벤트를 `ExIoEvent*`로 받는 멤버 함수입니다. `W`는 이 핸들의 클래스이거나 그 기반 클래스여야 합니다.

**Library**

`libec2` / `libex2`

**Description**

핸들 하나에는 수신자 하나만 연결됩니다. 새로 연결하면 이전 연결을 대체하고, 이전 연결에서 받은 핸들의 `linked()`는 `false`를 반환합니다. 토큰이 만료되거나, 핸들의 복사본 중 하나에서 `unlink()`를 호출하거나, 수신자가 `Ex_Remove`를 반환하면 연결이 끝납니다. 수신자는 콜백 안에서 핸들을 닫거나 소멸시켜도 됩니다. 위젯이 아닌 객체는 [예제](#examples)처럼 [ExLife](ExLife.md) 멤버로 `lifetime()`을 제공하면 됩니다.

`link()`는 연결 노드를 동적으로 할당합니다. `linkDirect()`는 수신자 주소와 멤버 함수만 저장하므로 `lifetime()`과 연결 노드가 필요 없습니다. 두 방식 모두 같은 수신자 자리를 쓰고 `close()` 뒤에도 연결을 유지합니다. 직접 연결할 때는 소유자가 마지막 호출이 끝날 때까지 수신자를 유지하고 수신자를 해제하기 전에 `unlinkReceiver()`를 호출합니다. 어느 방식이든 `Ex_Remove`로 연결을 끊을 수 있습니다. 사용법은 [직접 연결 예제](ExDatagram.md#examples)에서 확인하면 됩니다.

**Returns**

새 연결의 `ExLink`를 반환합니다. `receiver`나 `method`가 null이거나 토큰이 이미 만료됐으면 빈 핸들을 반환하고, 이전 연결은 그대로 둡니다.

`linkDirect()`는 성공하면 `true`, 수신자나 멤버 함수가 null이면 기존 연결을 유지하고 `false`를 반환합니다. `unlinkReceiver()`는 현재 연결을 해제하며 반환값이 없습니다.

**Classification**

입출력. 핸들이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExLink::unlink`](ExLink.md#unlink) · [`ExWidget::link`](ExWidget.md#link) · [`ExIoEvent`](#exioevent) · [예제](#examples)

## close

디스크립터를 즉시 해제합니다.

**Synopsis**

```cpp
#include <extk2.h>

virtual void close() noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

디스크립터를 워치에서 제거하고 닫습니다. 이벤트는 전달하지 않습니다. 수신자 연결은 유지되므로 다시 열면 이벤트를 계속 받습니다. `ExStream`은 대기 중인 출력도 버리고, 버퍼에 받은 입력은 남겨 둡니다. 핸들을 소멸시킬 때도 같은 방식으로 닫습니다. 모든 핸들은 워치보다 먼저 소멸시킵니다.

**Returns**

반환값이 없습니다.

**Classification**

입출력. 핸들이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExStream::flushAndClose`](ExStream.md#flushandclose) · [`ExIoHandle::isOpen`](#isopen) · [예제](#examples)

## isOpen

핸들이 디스크립터를 소유하고 있는지 확인합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool isOpen() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

`close()`를 호출한 뒤, `Closed`나 `Failed` 이벤트 뒤, 그리고 열기에 실패한 뒤에는 `false`가 됩니다.

**Returns**

디스크립터를 소유하고 있으면 `true`입니다.

**Classification**

입출력. 핸들이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExStream::getState`](ExStream.md#getstate) · [`ExIoHandle::close`](#close)

## getError

마지막으로 실패한 작업의 `errno` 값을 반환합니다.

**Synopsis**

```cpp
#include <extk2.h>

int32 getError() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

함수가 `false`나 `-1`을 반환하거나 `Failed` 이벤트를 받으면 오류 코드를 읽습니다. 열기에 성공하면 `0`으로 초기화됩니다. Windows 오류 코드는 가장 가까운 `errno` 값으로 바꿉니다.

**Returns**

`ECONNREFUSED`, `ENOBUFS`, `EAGAIN` 같은 `errno` 값이나 `0`입니다.

**Classification**

입출력. 핸들이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExIoEvent`](#exioevent) · [`ExStream::write`](ExStream.md#write)

## exErrnoFromWin32

Windows의 입출력 오류를 공통 오류 번호로 변환하고 Winsock을 초기화합니다.

**Synopsis**

```cpp
#include <extk2.h>

#ifdef WIN32
int32 exErrnoFromWin32(uint32 error) noexcept;
int32 exErrnoFromWinsock(int32 error) noexcept;
int32 exWinsockStartup() noexcept;
#endif
```

**Arguments**

- `error` — `exErrnoFromWin32()`에는 `GetLastError()`의 결과를, `exErrnoFromWinsock()`에는 `WSAGetLastError()`의 결과를 전달합니다.

**Library**

`libec2` / `libex2`

**Description**

파일과 파이프, 직렬 포트는 Win32 오류를, 소켓은 Winsock 오류를 변환합니다. `ERROR_IO_PENDING`과 `WSAEWOULDBLOCK`은 모두 `EAGAIN`으로, `ERROR_SEM_TIMEOUT`과 `WSAETIMEDOUT`은 `EX_TIMEDOUT`으로 변환합니다. 이 오류와 유휴 상태를 알리는 [ExIoEvent::Timeout](#exioevent)은 별개입니다.

소켓 초기화 경로에서 `exWinsockStartup()`이 `WSAStartup()`을 한 번 호출해 Winsock 2.2를 요청합니다. 초기화에 실패해도 그 결과를 보관하므로 다시 호출해도 재시도하지 않습니다.

**Returns**

변환 함수는 성공 코드에 `0`을, 알려진 오류에 대응하는 오류 번호를, 나머지 오류에 `EIO`를 반환합니다. `exWinsockStartup()`은 성공하면 `0`, 실패하면 변환한 오류 번호를 반환합니다.

**Classification**

Windows 전용 독립 함수입니다.

**See also**

[`getError`](#geterror) · [`ExSocket::connect`](ExSocket.md#connect) · [예제](#examples)

## getHandle

핸들이 소유한 디스크립터를 반환합니다.

**Synopsis**

```cpp
#include <extk2.h>

ExIoFd getHandle() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

`ioctl()`처럼 클래스가 감싸지 않은 OS 호출에 사용합니다. 핸들이 직접 닫기와 등록을 관리하므로 호출자는 디스크립터를 닫거나 `ExWatch::ioAdd()`에 등록하지 말아주세요.

**Returns**

디스크립터를 반환합니다. 닫힌 핸들은 `ExIoFdNone`을 반환합니다.

**Classification**

입출력. 핸들이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExWatch::ioAdd`](ExWatch.md#ioadd) · [`ExIoHandle::isOpen`](#isopen)

## getWatch

핸들의 이벤트를 전달하는 워치를 반환합니다.

**Synopsis**

```cpp
#include <extk2.h>

ExWatch* getWatch() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

열기 함수는 워치를 인자로 받습니다. 인자가 null이면 `exWatchLast`를 사용합니다.

**Returns**

마지막으로 성공한 열기의 워치, 또는 `nullptr`입니다.

**Classification**

입출력. 핸들이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExWatch`](ExWatch.md) · [`ExServer::accept`](ExServer.md#accept)

## lifetime

핸들이 소멸하면 만료되는 토큰을 반환합니다.

**Synopsis**

```cpp
#include <extk2.h>

ExWeakLife lifetime() const;
```

**Library**

`libec2` / `libex2`

**Description**

핸들 자신이 다른 핸들이나 위젯의 이벤트를 받는 수신자가 될 때 사용합니다.

**Returns**

핸들의 `ExWeakLife`입니다.

**Classification**

수명 관리. 핸들이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExLife::weak`](ExLife.md#weak) · [`ExIoHandle::link`](#link)

## setWaitTimeout

핸들이 유휴 상태로 있으면 대기 프로시저를 실행합니다.

**Synopsis**

```cpp
#include <extk2.h>

void setWaitTimeout(uint32 ms);
uint32 getWaitTimeout() const noexcept;
```

**Arguments**

- `ms` — 유휴 시간(밀리초)입니다. `0`이면 타이머를 끕니다.

**Library**

`libec2` / `libex2`

**Description**

`ms`로 지정한 시간 동안 데이터가 오가지 않으면 핸들이 대기 프로시저를 실행합니다. 유휴 상태가 이어지면 `ms`밀리초마다 다시 실행합니다. 운영체제에서 데이터를 읽거나 쓰고 나면 그때부터 유휴 시간을 다시 잽니다. 연결을 완료하거나 새 연결을 받아들일 때도 마찬가지입니다. 입력 한도를 초과해 [데이터그램](ExDatagram.md#open)을 버려도 수신 시각부터 다시 잽니다. 데이터 전송 없이 워치만 깨어나면 유휴 시간은 계속 늘어납니다. 상대가 계속 보내도 수신자가 입력 버퍼를 가득 채운 채로 두어 새 데이터를 읽지 못하면 유휴 시간은 초기화되지 않습니다. 전송할 때는 시계를 한 번 읽어 새 마감 시각만 기록합니다. 밀리초 단위로 예약하므로 유휴 마감까지 1밀리초 이하가 남았을 때도 대기 프로시저를 실행할 수 있습니다. 그보다 많이 남으면 다시 기다립니다. 기본 대기 프로시저는 수신자에게 `Timeout`을 전달합니다. 수신자는 이때 핸들을 닫거나 파괴할 수 있습니다. 설정은 `close()` 뒤에도 남아 핸들을 다시 열면 적용됩니다. 타이머는 핸들이 열려 있을 때만 동작합니다. [파생 핸들](#파생-핸들)은 대기 프로시저를 바꿀 수 있습니다.

송신이 계속되거나 빈 데이터그램만 수신해도 대기 시간이 갱신됩니다. 유효한 입력이 끊겼는지 확인하려면 [setExpireTime()](#setexpiretime)을 사용합니다.

**Returns**

`getWaitTimeout()`은 설정값(밀리초) 또는 `0`을 반환합니다.

**Classification**

입출력. 핸들이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExIoEvent`](#exioevent) · [`ExTimer`](ExTimer.md) · [파생 핸들](#파생-핸들)

## setExpireTime

앱이 유효한 입력을 확인한 뒤 `refresh()`로 갱신할 유효 기간을 설정합니다.

**Synopsis**

```cpp
#include <extk2.h>

void setExpireTime(uint32 ms);
uint32 getExpireTime() const noexcept;
void refresh() noexcept;
```

**Arguments**

- `ms` — 유효 기간(밀리초)입니다. 기본값은 `0`이며, `0`으로 설정하면 만료 검사를 끕니다.

**Library**

`libec2` / `libex2`

**Description**

핸들을 열거나 열린 핸들에서 `setExpireTime(ms)`를 호출하면 유효 기간이 시작됩니다. 기간 안에 앱이 `refresh()`를 호출하지 않으면 수신자에게 `Expired` 이벤트를 전달합니다. 갱신하지 않으면 같은 간격으로 다시 알립니다. 수신자는 이벤트를 처리하면서 핸들을 닫거나 파괴해도 됩니다.

`Readable`에서 송신자, 세션, 메시지 형식과 순번 등을 확인한 뒤 유효한 메시지에만 `refresh()`를 호출합니다. 하트비트를 감시한다면 수신한 하트비트를 확인한 뒤에만 호출합니다. 송신, 연결 완료, 폐기한 데이터그램, `Readable` 이벤트 자체는 유효 기간을 갱신하지 않습니다. 여러 상대가 소켓 하나를 공유한다면 앱이 상대별로 시각을 관리합니다.

`refresh()`를 호출하면 호출 시점부터 유효 기간을 다시 셉니다. [setWaitTimeout()](#setwaittimeout)으로 설정한 입출력 대기 시간에는 영향을 주지 않습니다. 두 기한은 핸들에 내장된 타이머 하나를 공유하며, `refresh()`는 새 만료 시각만 기록합니다. `close()`는 만료 검사를 멈추고 설정값은 유지합니다. 다시 열면 새 유효 기간이 시작됩니다. 핸들이 닫혀 있거나 만료 검사를 껐을 때는 `refresh()`를 호출해도 아무 일도 일어나지 않습니다.

두 마감 시각을 검사할 때는 호출 한 번에 이벤트 하나만 전달합니다. 두 시각이 같고 이미 지났으면 `Expired`를 먼저 전달합니다. 타이머는 콜백 전에 다음 검사 시각을 예약하므로 콜백에서 핸들을 닫거나 주기를 바꿀 수 있습니다.

**Returns**

`getExpireTime()`은 설정한 유효 기간(밀리초)을 반환합니다. 만료 검사를 껐으면 `0`을 반환합니다. 나머지 두 함수는 반환값이 없습니다.

**Classification**

입출력. 핸들이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExIoEvent`](#exioevent) · [`ExIoHandle::setWaitTimeout`](#setwaittimeout) · [`ExStream::read`](ExStream.md#read) · [stream_fixed.cpp](../../../../appdemo/tests/stream_fixed.cpp)

## getModel

워치가 핸들을 알리는 방식을 반환합니다.

**Synopsis**

```cpp
#include <extk2.h>

enum Model : uint8 {
    Readiness,
    Overlapped,
};

Model getModel() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

`Readiness` 핸들은 읽거나 쓸 수 있게 되면 알립니다. Linux의 모든 디스크립터와 Windows의 소켓이 여기에 속하며, Windows에서는 워치가 `WSAEventSelect()`로 설정한 이벤트를 기다립니다. `Overlapped` 핸들은 작업이 끝나면 알립니다. `FILE_FLAG_OVERLAPPED`로 연 Windows의 파일, 파이프, 직렬 포트가 여기에 속합니다. 모델은 핸들을 열 때 정해지며 수신자가 받는 이벤트는 같습니다.

**Returns**

마지막으로 열었을 때의 모델입니다. 한 번도 열지 않은 핸들은 `Readiness`를 반환합니다.

**Classification**

입출력. 핸들이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExStream::adopt`](ExStream.md#adopt) · [`ExSocket::adopt`](ExSocket.md#adopt) · [파생 핸들](#파생-핸들)

## 파생 핸들

파생 클래스는 워치가 호출할 프로시저를 설치합니다.

**Synopsis**

```cpp
#include <extk2.h>

protected:
    using IoProc = uint32 (ExIoHandle::*)(uint32 events);
    using WaitProc = uint32 (ExIoHandle::*)();

    template <typename D> void setIoProc(uint32 (D::*proc)(uint32)) noexcept;
    template <typename D> void setWaitProc(uint32 (D::*proc)()) noexcept;
    uint32 onWait();
    void touch() noexcept;
    bool attach(ExWatch* watch, ExIoFd handle, uint32 events, Model model);
    bool watchEvents(uint32 events);
    uint32 watchedEvents() const noexcept;
    void setError(int32 error) noexcept;
    void release() noexcept;
#ifdef WIN32
    ExIoFd getEvent() const noexcept;
    int32 getEventError() const noexcept;
    void resumeOutput() noexcept;
    void resumeInput() noexcept;
#endif
    bool fail(int32 error);
    bool emit(uint32 type, int32 error = 0, size_t size = 0U);
```

**Arguments**

- `D`, `proc` — 핸들을 구현하는 파생 클래스와 그 클래스의 입출력 또는 대기 처리 함수입니다.
- `watch`, `handle`, `model` — 입출력을 담당할 워치, 소유권을 넘길 열린 핸들, [통지 방식](#getmodel)입니다. `watch`가 `nullptr`이면 `exWatchLast`를 사용합니다.
- `events` — 감시할 입출력 이벤트의 비트 조합입니다.
- `type`, `error`, `size` — [ExIoEvent](#exioevent)의 종류, 오류 번호와 바이트 수입니다.

**Library**

`libec2` / `libex2`

**Description**

워치는 핸들에 이벤트가 발생할 때마다 파생 클래스의 멤버 함수를 호출합니다. 보통 생성자에서 `setIoProc()`으로 이 함수를 등록합니다. 다시 호출하면 등록한 함수가 즉시 바뀝니다. `Readiness` 핸들은 `events`에 `EPOLLIN`, `EPOLLOUT`, `EPOLLERR`, `EPOLLHUP` 비트를 조합해 전달합니다. Windows에서는 소켓의 네트워크 이벤트를 먼저 이 비트로 변환합니다. `Overlapped` 핸들은 공유 이벤트가 설정됐다는 사실만 알리므로 등록한 함수에서 어떤 작업이 끝났는지 확인해야 합니다. [ExStream](ExStream.md#파생-스트림)은 `onIo()`를, [ExServer](ExServer.md)는 `onAccept()`를 등록합니다.

`setWaitProc()`은 [대기 타이머](#setwaittimeout)가 호출할 함수를 바꿉니다. 기본 `onWait()`는 `Timeout`을 전달합니다. 파생 핸들이 `ExStream`의 버퍼를 거치지 않고 데이터를 옮기면 `touch()`로 대기 시간을 다시 측정합니다. `attach()`는 이미 연 핸들을 넘겨받아 `events`를 감시하며, 실패하면 핸들을 닫습니다. `watchEvents()`는 감시할 이벤트를 바꿉니다. `emit()`은 수신자를 호출하고, `fail()`은 핸들을 닫은 뒤 `Failed`를 전달합니다.

`setError()`는 [getError()](#geterror)로 읽을 오류 번호를 기록합니다. `release()`는 대기 타이머와 감시를 중지하고 운영체제 핸들을 닫습니다. 파생 클래스에서 관리하는 버퍼와 비동기 작업은 파생 클래스의 `close()`에서 정리합니다.

Windows에서는 `getEvent()`로 워치가 기다리는 이벤트 핸들을, `getEventError()`로 마지막 소켓 이벤트 오류를 공통 오류 번호로 읽습니다. 읽기나 쓰기를 잠시 중단했다가 다음 차례에 이어갈 때는 `resumeInput()`이나 `resumeOutput()`으로 워치를 깨울 수 있습니다.

**Returns**

`attach()`와 `watchEvents()`는 성공하면 `true`를 반환합니다. `watchedEvents()`는 현재 감시하는 이벤트의 비트 조합을, `onWait()`는 `Ex_Continue`를 반환합니다. `emit()`과 `fail()`은 수신자가 객체를 파괴하거나 같은 객체에 새 핸들을 연결하면 `false`를 반환합니다. 이때는 즉시 복귀해주세요. 수신자가 핸들을 닫기만 했다면 `true`일 수 있으므로 계속 사용하기 전에 [isOpen()](#isopen)도 확인합니다.

**Classification**

입출력. 핸들이 속한 워치의 스레드에서 호출됩니다.

**See also**

[`ExStream` 파생 스트림](ExStream.md#파생-스트림) · [`ExIoHandle::setWaitTimeout`](#setwaittimeout) · [`ExWatch::ioAdd`](ExWatch.md#ioadd)

## Examples

현재 스레드에서 파이프를 읽습니다. 일반 객체가 `ExLife` 멤버로 `lifetime()`을 제공하고 `Readable`과 `Closed`를 차례로 받습니다.

```cpp
#include <extk2.h>
#include <cstdio>
#include <fcntl.h>
#include <unistd.h>

// 일반 객체가 자신의 수명 토큰으로 이벤트를 받습니다.
struct Printer {
    ExLife life;
    ExWeakLife lifetime() const { return life.weak(); }

    uint32 onEvent(ExStream* stream, ExIoEvent* event) {
        if (event->type == ExIoEvent::Readable) {
            std::printf("read: %s\n", stream->readAll().c_str());
        } else if (event->type == ExIoEvent::Closed) {
            std::printf("closed\n");
            ExQuitMainLoop();
        }
        return Ex_Continue;
    }
};

int main() {
    ExWatch loop("io");
    if (!ExModule::init(&loop, "./io")) return 1;
    if (!loop.init(8, 0)) {
        ExModule::fini();
        return 1;
    }
    loop.enter();
    int result = 1;
    {
        int fds[2];
        ExStream reader, writer;
        Printer printer;
        if (pipe2(fds, O_CLOEXEC) == 0 &&
            reader.adopt(&loop, fds[0], ExStream::ReadOnly) &&
            writer.adopt(&loop, fds[1], ExStream::WriteOnly)) {
            const ExLink link = reader.link(&printer, &Printer::onEvent);
            writer.write("hello");
            writer.close(); // 읽는 쪽은 데이터 다음에 EOF를 받습니다.
            result = link.linked() ? ExMainLoop() : 1;
        }
    }
    loop.leave();
    loop.fini();
    ExModule::fini();
    return result;
}
```

`read: hello`와 `closed`를 차례로 출력합니다. 핸들을 안쪽 블록에 두어 `loop.fini()`보다 먼저 소멸시킵니다.

[이 예제 빌드와 실행](README.md#독립-예제-실행) · [stream.cpp](../../../../libex2/exux/tests/stream.cpp) · [페이지 처음](#exiohandle-클래스) · [API 색인](README.md)
