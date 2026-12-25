# ExIoHandle API

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExIoHandle.md)

`ExWatch`에 등록한 OS 디스크립터 하나를 소유하고, 입출력 이벤트를 연결된 수신자 하나에 알립니다.

[libex2/exstream.h](../../../../libex2/exstream.h) · [libex2/exstream.cpp](../../../../libex2/exstream.cpp)

[`ExIoEvent`](#exioevent) · [`link`](#link) · [`close`](#close) · [`isOpen`](#isopen) · [`getError`](#geterror) · [`getHandle`](#gethandle) · [`getWatch`](#getwatch) · [`lifetime`](#lifetime) · [`setWaitTimeout`](#setwaittimeout) · [`getModel`](#getmodel) · [파생 핸들](#파생-핸들)

## ExIoEvent

핸들의 수신자에게 전달하는 이벤트입니다.

**Synopsis**

```cpp
#include <ex.h>

struct ExIoEvent {
    enum : uint32 {
        Opened   = 0x01U,
        Readable = 0x02U,
        Drained  = 0x04U,
        Closed   = 0x08U,
        Failed   = 0x10U,
        Timeout  = 0x20U,
        Dropped  = 0x40U,
    };
    uint32 type;
    int32 error;
    size_t size;
};
```

**Library**

`libex2`

**Description**

`type`에는 다음 값 중 하나가 들어 있습니다. `error`는 `Failed`일 때 `errno` 값, `Dropped`일 때 버린 이유이고, 그 밖에는 `0`입니다. `size`는 스트림의 `Readable`에서 `read()`가 반환할 수 있는 바이트 수입니다. 평소에는 버퍼의 입력 전체이고, [framer](ExStream.md#linkframer)가 입력을 나눌 때는 패킷 크기입니다. `Dropped`에서는 버린 바이트 수이며, 그 밖에는 `0`입니다.

| 값 | 전달 시점 |
| --- | --- |
| `Opened` | 진행 중이던 연결이 완료됐습니다. 이 이벤트 전에 쓴 데이터는 이어서 전송합니다. |
| `Readable` | 스트림이 새 입력을 버퍼에 받았거나 패킷을 완성했거나, 서버에 대기 중인 연결이 있습니다. |
| `Drained` | `write()`가 큐에 넣은 출력을 모두 썼습니다. 바로 완료된 쓰기는 알리지 않습니다. |
| `Closed` | 상대가 스트림을 닫았거나 `flushAndClose()`가 끝났습니다. 버퍼에 남은 입력은 계속 읽을 수 있습니다. |
| `Failed` | 입출력 오류로 핸들이 닫혔습니다. |
| `Timeout` | [대기 시간](#setwaittimeout) 동안 워치에서 이벤트가 오지 않았습니다. 유휴 상태가 이어지면 반복합니다. |
| `Dropped` | 스트림이 전달하거나 보낼 수 없는 데이터를 버렸습니다. 완성될 수 없는 패킷은 `EMSGSIZE`, 데이터그램에서 framer가 나누지 못한 나머지는 `EBADMSG`, framer가 없는 데이터그램 스트림은 `ENOMSG`, OS가 거부한 큐의 데이터그램은 그 `errno` 값입니다. 스트림은 열린 상태로 남습니다. |

이벤트는 나중에 완료되는 작업만 알립니다. 호출이 바로 실패하면 `false`를 반환하고 `getError()`에 `errno` 값을 남기며, `Failed`는 전달하지 않습니다.

**Classification**

입출력. 콜백 안에서 수신자가 읽습니다.

**See also**

[`ExIoHandle::link`](#link) · [`ExStream::read`](ExStream.md#read) · [`ExServer::accept`](ExServer.md#accept) · [`ExDatagram::receiveFrom`](ExDatagram.md#receivefrom) · [예제](#examples)

## link

이 핸들의 이벤트를 처리할 수신자를 연결합니다.

**Synopsis**

```cpp
#include <ex.h>

template <typename A, typename W, typename C>
ExLink link(A* receiver, uint32 (A::*method)(W*, C*));

template <typename A, typename W, typename C>
ExLink link(const ExWeakLife& life, A* receiver, uint32 (A::*method)(W*, C*));
```

**Arguments**

- `life` — 만료되면 연결을 끝내는 토큰입니다. 첫 번째 형식은 `receiver->lifetime()`을 사용합니다.
- `receiver` — 이벤트를 처리할 멤버 함수를 가진 객체입니다.
- `method` — 핸들을 `W*`로, 이벤트를 `ExIoEvent*`로 받는 멤버 함수입니다. `W`는 이 핸들의 클래스이거나 그 기반 클래스여야 합니다.

**Library**

`libex2`

**Description**

핸들 하나에는 수신자 하나만 연결됩니다. 새로 연결하면 이전 연결을 대체하고, 이전 연결에서 받은 핸들의 `linked()`는 `false`를 반환합니다. 토큰이 만료되거나, 핸들의 복사본 중 하나에서 `unlink()`를 호출하거나, 수신자가 `Ex_Remove`를 반환하면 연결이 끝납니다. 수신자는 콜백 안에서 핸들을 닫거나 소멸시켜도 됩니다. 위젯이 아닌 객체는 [예제](#examples)처럼 [ExLife](ExLife.md) 멤버로 `lifetime()`을 제공하면 됩니다.

**Returns**

새 연결의 `ExLink`를 반환합니다. `receiver`나 `method`가 null이거나 토큰이 이미 만료됐으면 빈 핸들을 반환하고, 이전 연결은 그대로 둡니다.

**Classification**

입출력. 핸들이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExLink::unlink`](ExLink.md#unlink) · [`ExWidget::link`](ExWidget.md#link) · [`ExIoEvent`](#exioevent) · [예제](#examples)

## close

디스크립터를 즉시 해제합니다.

**Synopsis**

```cpp
#include <ex.h>

virtual void close() noexcept;
```

**Library**

`libex2`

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
#include <ex.h>

bool isOpen() const noexcept;
```

**Library**

`libex2`

**Description**

`close()`를 호출한 뒤, `Closed`나 `Failed` 이벤트 뒤, 그리고 열기에 실패한 뒤에는 `false`가 됩니다.

**Returns**

디스크립터를 소유하고 있으면 `true`입니다.

**Classification**

입출력. 핸들이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExStream::getState`](ExStream.md#getstate) · [`ExIoHandle::close`](#close)

## getError

마지막 실패의 `errno` 값을 반환합니다.

**Synopsis**

```cpp
#include <ex.h>

int32 getError() const noexcept;
```

**Library**

`libex2`

**Description**

호출이 `false`나 `-1`을 반환했을 때, 또는 `Failed` 이벤트를 받았을 때 읽습니다. 열기에 성공하면 `0`으로 초기화됩니다. Windows 오류 코드는 가장 가까운 `errno` 값으로 바꿉니다.

**Returns**

`ECONNREFUSED`, `ENOBUFS`, `EAGAIN` 같은 `errno` 값이나 `0`입니다.

**Classification**

입출력. 핸들이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExIoEvent`](#exioevent) · [`ExStream::write`](ExStream.md#write)

## getHandle

핸들이 소유한 디스크립터를 반환합니다.

**Synopsis**

```cpp
#include <ex.h>

ExIoFd getHandle() const noexcept;
```

**Library**

`libex2`

**Description**

`ioctl()`처럼 클래스가 감싸지 않은 OS 호출에 사용합니다. 닫거나 `ExWatch::ioAdd()`에 등록하지 마세요. 두 작업은 핸들이 관리합니다.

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
#include <ex.h>

ExWatch* getWatch() const noexcept;
```

**Library**

`libex2`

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
#include <ex.h>

ExWeakLife lifetime() const;
```

**Library**

`libex2`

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
#include <ex.h>

void setWaitTimeout(uint32 ms);
uint32 getWaitTimeout() const noexcept;
```

**Arguments**

- `ms` — 유휴 시간(밀리초)입니다. `0`이면 타이머를 끕니다.

**Library**

`libex2`

**Description**

`ms` 밀리초 동안 데이터가 오가지 않으면 핸들이 대기 프로시저를 실행하고, 유휴 상태가 이어지면 `ms`마다 다시 실행합니다. OS에서 읽거나 OS에 쓴 데이터, 완료된 연결, 들어온 연결이 시간을 다시 세게 하므로 꾸준히 오가는 데이터는 시간 초과에 닿지 않습니다. 아무것도 옮기지 않은 깨어남은 시간을 다시 세지 않으며, 상대가 계속 보내더라도 수신자가 가득 찬 버퍼에 남겨 둔 입력도 마찬가지입니다. 전송은 새 마감 시각만 기록하고, 마감 전에 깨어난 타이머가 남은 시간만큼 다시 잠들므로 전송마다 드는 비용은 시계를 한 번 읽는 것뿐입니다. 기본 대기 프로시저는 수신자에게 `Timeout`을 전달하며, 수신자는 그 안에서 핸들을 닫거나 파괴해도 됩니다. 설정은 `close()` 뒤에도 남아 핸들을 다시 열면 적용되며, 타이머는 핸들이 열려 있을 때만 동작합니다. [파생 핸들](#파생-핸들)은 대기 프로시저를 바꿀 수 있습니다.

**Returns**

`getWaitTimeout()`은 설정값(밀리초) 또는 `0`을 반환합니다.

**Classification**

입출력. 핸들이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExIoEvent`](#exioevent) · [`ExTimer`](ExTimer.md) · [파생 핸들](#파생-핸들)

## getModel

워치가 핸들을 알리는 방식을 반환합니다.

**Synopsis**

```cpp
#include <ex.h>

enum Model : uint8 {
    Readiness,
    Overlapped,
};

Model getModel() const noexcept;
```

**Library**

`libex2`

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
#include <ex.h>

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
    bool fail(int32 error);
    bool emit(uint32 type, int32 error = 0, size_t size = 0U);
```

**Library**

`libex2`

**Description**

입출력 프로시저는 워치가 핸들의 이벤트마다 호출하는 파생 클래스의 멤버 함수입니다. 보통 생성자에서 `setIoProc()`으로 설치하며, 나중에 호출하면 바로 교체됩니다. `Readiness` 핸들에서 `events`에는 `EPOLLIN`, `EPOLLOUT`, `EPOLLERR`, `EPOLLHUP` 비트가 들어 있습니다. Windows에서는 핸들이 소켓의 네트워크 이벤트를 먼저 이 비트로 바꿉니다. `Overlapped` 핸들에서는 공유 이벤트가 설정됐다는 사실만 알려 주므로 프로시저가 무엇이 끝났는지 직접 확인해야 합니다. [ExStream](ExStream.md#파생-스트림)은 `onIo()`를, [ExServer](ExServer.md)는 `onAccept()`를 설치합니다.

`setWaitProc()`은 [대기 타이머](#setwaittimeout)가 실행할 프로시저를 바꿉니다. 기본 `onWait()`는 `Timeout`을 전달합니다. `ExStream`의 버퍼링 밖에서 데이터를 옮기는 파생 핸들은 `touch()`를 호출해 시간을 다시 세게 합니다. `attach()`는 이미 연 핸들을 소유하고 `events`를 감시하며, 실패하면 핸들을 닫습니다. `watchEvents()`는 감시할 이벤트를 바꾸고, `fail()`은 핸들을 닫은 뒤 `Failed`를 전달하며, `emit()`은 수신자를 호출합니다. 수신자가 핸들을 파괴하면 `fail()`과 `emit()`이 `false`를 반환합니다. 이때는 멤버에 접근하지 말고 바로 반환해주세요.

**Classification**

입출력. 핸들이 속한 워치의 스레드에서 호출됩니다.

**See also**

[`ExStream` 파생 스트림](ExStream.md#파생-스트림) · [`ExIoHandle::setWaitTimeout`](#setwaittimeout) · [`ExWatch::ioAdd`](ExWatch.md#ioadd)

## Examples

현재 스레드에서 파이프를 읽습니다. 일반 객체가 `ExLife` 멤버로 `lifetime()`을 제공하고 `Readable`과 `Closed`를 차례로 받습니다.

```cpp
#include <ex.h>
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
    ExInitProcess(&loop, "./io");
    if (!loop.init(8, 0)) {
        ExFiniProcess();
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
    ExFiniProcess();
    return result;
}
```

`read: hello`와 `closed`를 차례로 출력합니다. 핸들을 안쪽 블록에 두어 `loop.fini()`보다 먼저 소멸시킵니다.

[이 예제 빌드와 실행](README.md#독립-예제-실행) · [stream.cpp](../../../../libextk/tests/stream.cpp) · [페이지 처음](#exiohandle-api) · [API 색인](README.md)
