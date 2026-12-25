# ExStream API

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExStream.md)

입력과 출력 버퍼의 크기를 제한한 non-blocking 바이트 스트림을 읽고 쓰며, 필요하면 패킷으로 나눕니다.

[libex2/exstream.h](../../../../libex2/exstream.h) · [libex2/exstream.cpp](../../../../libex2/exstream.cpp)

[`adopt`](#adopt) · [`open`](#open) · [`write`](#write) · [`linkFramer`](#linkframer) · [`read`](#read) · [`readAll`](#readall) · [`skip`](#skip) · [`peek`](#peek) · [`available`](#available) · [`pending`](#pending) · [`flushAndClose`](#flushandclose) · [`close`](#close) · [`getState`](#getstate) · [`isPacket`](#ispacket) · [`setBufferLimits`](#setbufferlimits) · [파생 스트림](#파생-스트림)

`ExStream`은 [ExIoHandle](ExIoHandle.md)을 상속합니다. [link](ExIoHandle.md#link)로 수신자를 연결하면 `Readable`, `Drained`, `Closed`, `Failed` 이벤트를 받습니다. [ExSerial](ExSerial.md), [ExSocket](ExSocket.md), [ExDatagram](ExDatagram.md)이 이 클래스를 상속하므로 `ExStream*`을 받는 수신자와 [framer](#linkframer) 하나로 모두 처리할 수 있습니다. 입력은 64KiB 고정 크기 원형 버퍼에 보관합니다. [exserial.h](../../../../libex2/exserial.h) 끝의 사용 예 주석에서 세 클래스를 함께 쓰는 방법을 볼 수 있습니다.

## adopt

이미 연 디스크립터의 소유권을 넘겨받습니다.

**Synopsis**

```cpp
#include <ex.h>

enum : uint32 {
    ReadOnly  = 0x1U,
    WriteOnly = 0x2U,
    ReadWrite = ReadOnly | WriteOnly,
};

bool adopt(ExWatch* watch, ExIoFd handle, uint32 mode = ReadWrite);
```

**Arguments**

- `watch` — 이벤트를 전달할 워치입니다. `nullptr`이면 `exWatchLast`를 사용합니다.
- `handle` — 파이프의 한쪽 끝, FIFO, `socketpair()`의 한쪽 끝처럼 이미 연 디스크립터입니다. Windows에서는 `FILE_FLAG_OVERLAPPED`로 연 파일, 파이프, 장치 핸들입니다.
- `mode` — 스트림이 사용할 방향입니다. 파이프의 쓰기 쪽에는 `WriteOnly`를 지정합니다.

**Library**

`libex2`

**Description**

스트림이 열려 있으면 먼저 닫고, 디스크립터를 non-blocking으로 바꿔 워치에 등록합니다. 이후 스트림이 디스크립터를 소유하며 실패해도 닫습니다. Linux에서 일반 파일은 감시할 수 없어 `EPERM`으로 실패합니다.

Windows에서는 핸들이 [`Overlapped` 모델](ExIoHandle.md#getmodel)을 사용합니다. 스트림은 [ExIoOverlap](ExIoOverlap.md) 엔진으로 각각 16 KiB 스테이징 버퍼를 둔 읽기와 쓰기를 하나씩 진행시키며, Linux와 같은 이벤트를 전달합니다. `FILE_FLAG_OVERLAPPED` 없이 연 핸들은 동작하지 않습니다. 소켓은 [ExSocket::adopt](ExSocket.md#adopt)에 전달해주세요.

읽는 쪽이 닫힌 파이프나 FIFO에 쓰면 앱이 신호를 무시하도록 설정하지 않은 한 `SIGPIPE`가 발생합니다. [ExSocket](ExSocket.md)은 이 신호를 발생시키지 않습니다.

**Returns**

성공하면 `true`입니다. 실패하면 `false`를 반환하고 `getError()`에 `errno` 값을 남깁니다.

**Classification**

입출력. 워치의 스레드에서 호출합니다.

**See also**

[`ExStream::open`](#open) · [`ExIoHandle::link`](ExIoHandle.md#link) · [예제](#examples)

## open

장치 노드나 FIFO를 엽니다.

**Synopsis**

```cpp
#include <ex.h>

bool open(ExWatch* watch, const char* path, uint32 mode = ReadWrite);
```

**Arguments**

- `watch` — 이벤트를 전달할 워치입니다. `nullptr`이면 `exWatchLast`를 사용합니다.
- `path` — 문자 장치나 FIFO의 경로입니다. Windows에서는 `\\.\pipe\name`처럼 UTF-8로 적은 장치나 명명된 파이프의 경로입니다.
- `mode` — `ReadOnly`, `WriteOnly`, `ReadWrite` 중 하나입니다.

**Library**

`libex2`

**Description**

경로를 non-blocking 모드와 `O_CLOEXEC`, `O_NOCTTY`로 열고 `adopt()`와 같은 방식으로 등록합니다. FIFO를 `WriteOnly`로 열 때 읽는 쪽이 없으면 `ENXIO`로 실패합니다. Windows에서는 `CreateFileW()`에 `OPEN_EXISTING`, 공유 없음, `FILE_FLAG_OVERLAPPED`를 지정해 엽니다. 직렬 포트는 [ExSerial::open](ExSerial.md#open)으로 엽니다.

**Returns**

성공하면 `true`입니다. 실패하면 `false`를 반환하고 `getError()`에 `errno` 값을 남깁니다.

**Classification**

입출력. 워치의 스레드에서 호출합니다.

**See also**

[`ExStream::adopt`](#adopt) · [`ExSerial::open`](ExSerial.md#open)

## write

데이터를 쓰고, OS가 바로 받지 않은 부분은 큐에 넣습니다.

**Synopsis**

```cpp
#include <ex.h>

bool write(const void* data, size_t size);
bool write(const std::string& data);
```

**Library**

`libex2`

**Description**

큐가 비어 있으면 바로 씁니다. 남은 부분은 큐에 넣어 디스크립터에 쓸 수 있게 될 때마다 쓰고, 다 쓰면 `Drained`를 전달합니다. 연결이 진행 중일 때는 모두 큐에 넣었다가 `Opened` 뒤에 보냅니다. 큐가 출력 한도를 넘게 되면 아무것도 받지 않고 `ENOBUFS`로 실패합니다. 이때는 `Drained`를 기다렸다가 다시 씁니다. 쓰기 오류가 나면 `Failed`를 전달하지 않고 스트림을 닫습니다.

[데이터그램 스트림](#ispacket)에서는 호출마다 빈 데이터그램을 포함해 데이터그램 하나를 보내고, 큐에 넣은 데이터그램도 경계를 유지합니다. OS가 바로 거부한 데이터그램은 `write()`가 `false`를 반환하고 오류를 남깁니다. 큐에 있다가 나중에 거부된 데이터그램은 `Dropped`로 알립니다. 두 경우 모두 스트림은 열린 상태로 남습니다.

**Returns**

모두 쓰거나 큐에 넣으면 `true`입니다. 닫힌 스트림은 `ENOTCONN`, `flushAndClose()` 중에는 `EPIPE`, 읽기 전용 스트림은 `EBADF`, 큐가 가득 차면 `ENOBUFS`, 그 밖에는 스트림을 닫은 오류와 함께 `false`를 반환합니다. 데이터그램 스트림에서는 거부된 데이터그램의 오류를 반환합니다.

**Classification**

입출력. 스트림이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExStream::pending`](#pending) · [`ExStream::setBufferLimits`](#setbufferlimits) · [`ExIoEvent`](ExIoHandle.md#exioevent) · [예제](#examples)

## linkFramer

패킷이 끝나는 위치를 찾는 콜백을 연결합니다.

**Synopsis**

```cpp
#include <ex.h>

struct ExIoPacket {
    size_t available;
    size_t skip;
    size_t length;
};

template <typename A, typename W, typename C>
ExLink linkFramer(A* receiver, uint32 (A::*method)(W*, C*));

template <typename A, typename W, typename C>
ExLink linkFramer(const ExWeakLife& life, A* receiver, uint32 (A::*method)(W*, C*));
```

**Arguments**

- `life` — 만료되면 연결을 끝내는 토큰입니다. 첫 번째 형식은 `receiver->lifetime()`을 사용합니다.
- `receiver` — 패킷 길이를 계산할 멤버 함수를 가진 객체입니다.
- `method` — 스트림을 `W*`로, `ExIoPacket*`을 받는 멤버 함수입니다. `W`는 스트림의 클래스이거나 그 기반 클래스여야 합니다.

**Library**

`libex2`

**Description**

framer는 입력이 도착할 때마다 호출됩니다. `available`에는 버퍼에 있는 바이트 수가 들어 있습니다. [peek](#peek)으로 내용을 확인한 뒤, 시작 표시 앞의 잡음처럼 앞에서 버릴 바이트 수를 `skip`에, 그 뒤에 오는 완성된 패킷의 크기를 `length`에 지정합니다. 입력이 더 필요하면 `length`를 `0`으로 둡니다. 스트림은 완성된 패킷마다 `size`가 패킷 크기인 `Readable`을 하나씩 전달한 뒤 framer를 다시 호출합니다. 이 이벤트 동안 [read](#read)는 패킷 끝에서 멈추고, 수신자가 읽지 않은 나머지는 버립니다. 입력 한도보다 긴 패킷은 완성될 수 없으므로 입력을 버리고 `EMSGSIZE`를 담은 [`Dropped`](ExIoHandle.md#exioevent)를 전달합니다. framer가 `skip`으로 건너뛴 바이트는 알리지 않습니다.

framer는 입력을 확인만 합니다. framer 안에서 `read()`, `readAll()`, `skip()`은 아무것도 꺼내지 않고 `getError()`에 `EBUSY`를 남기며 assertion 메시지를 출력합니다. `close()`는 framer가 반환한 뒤에 적용되며, 그 뒤로는 패킷을 전달하지 않습니다. framer 안에서 스트림을 소멸시키거나 쓰는 것은 허용됩니다.

framer가 없으면 바이트 스트림은 버퍼의 입력 전체를 `Readable`로 알립니다. [데이터그램 스트림](#ispacket)은 데이터그램마다 따로 패킷을 나누고 남은 부분을 버리므로 framer가 필요합니다. framer가 없으면 입력을 버리고 assertion 메시지를 출력하며 `ENOMSG`를 담은 `Dropped`를 전달합니다. 데이터그램에서 framer가 나누지 못한 나머지는 `EBADMSG`로, 데이터그램보다 긴 패킷은 `EMSGSIZE`로 알립니다.

스트림 하나에는 framer 하나만 연결됩니다. 새로 연결하면 이전 연결을 대체하고, `Ex_Remove`를 반환한 framer는 연결이 끊깁니다.

**Returns**

새 연결의 `ExLink`를 반환합니다. `receiver`나 `method`가 null이거나 토큰이 이미 만료됐으면 빈 핸들을 반환합니다.

**Classification**

입출력. 스트림이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExStream::peek`](#peek) · [`ExIoHandle::link`](ExIoHandle.md#link) · [`ExIoEvent`](ExIoHandle.md#exioevent) · [예제](#examples)

## read

버퍼에 받은 입력을 복사합니다.

**Synopsis**

```cpp
#include <ex.h>

size_t read(void* buffer, size_t size);
```

**Library**

`libex2`

**Description**

입력 버퍼에서 최대 `size`바이트를 꺼냅니다. OS를 기다리지 않습니다. 입력 버퍼가 가득 차면 디스크립터 읽기를 멈추고, 버퍼에서 꺼내면 다시 읽습니다. `Closed`나 `Failed` 뒤에도 버퍼에 남은 입력은 읽을 수 있습니다. 패킷 이벤트 중에는 패킷 끝에서 멈춥니다. [linkFramer](#linkframer)를 참고하세요. framer 안에서는 `EBUSY`와 함께 `0`을 반환합니다.

**Returns**

복사한 바이트 수를 반환합니다. 버퍼가 비어 있으면 `0`입니다.

**Classification**

입출력. 스트림이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExStream::readAll`](#readall) · [`ExStream::available`](#available)

## readAll

읽을 수 있는 입력을 모두 꺼냅니다.

**Synopsis**

```cpp
#include <ex.h>

std::string readAll();
```

**Library**

`libex2`

**Description**

`read()`가 반환할 수 있는 바이트를 모두 꺼냅니다. 평소에는 버퍼 전체, 패킷 이벤트 중에는 패킷의 나머지입니다.

**Returns**

꺼낸 바이트입니다. 빈 문자열일 수 있습니다.

**Classification**

입출력. 스트림이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExStream::read`](#read) · [예제](#examples)

## skip

읽을 수 있는 입력을 버립니다.

**Synopsis**

```cpp
#include <ex.h>

size_t skip(size_t size);
```

**Library**

`libex2`

**Description**

`read()`가 가져갈 바이트 중 최대 `size`바이트를 버립니다. 패킷 이벤트 중에는 그 패킷 안에서만 버립니다.

**Returns**

버린 바이트 수입니다.

**Classification**

입출력. 스트림이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExStream::read`](#read) · [`ExStream::peek`](#peek)

## peek

읽을 수 있는 입력을 꺼내지 않고 복사합니다.

**Synopsis**

```cpp
#include <ex.h>

size_t peek(void* buffer, size_t size, size_t offset = 0) const;
```

**Library**

`libex2`

**Description**

가장 오래된 바이트에서 `offset`바이트 뒤부터 최대 `size`바이트를 복사합니다. framer가 헤더를 읽을 때 사용하며, 패킷 이벤트 중에는 패킷 끝에서 멈춥니다.

**Returns**

복사한 바이트 수입니다. `offset`이 `available()` 이상이면 `0`입니다.

**Classification**

입출력. 스트림이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExStream::linkFramer`](#linkframer) · [`ExStream::available`](#available)

## available

지금 `read()`로 꺼낼 수 있는 바이트 수를 반환합니다.

**Synopsis**

```cpp
#include <ex.h>

size_t available() const noexcept;
```

**Library**

`libex2`

**Description**

패킷 이벤트 밖에서는 버퍼에 있는 바이트 수이며, 상대가 연결을 끊은 경우를 빼면 입력 한도를 넘지 않습니다. 패킷 이벤트 중에는 패킷에서 아직 읽지 않은 바이트 수입니다.

**Returns**

`read()`로 꺼낼 수 있는 바이트 수입니다.

**Classification**

입출력. 스트림이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExStream::setBufferLimits`](#setbufferlimits)

## pending

큐에 남은 출력의 바이트 수를 반환합니다.

**Synopsis**

```cpp
#include <ex.h>

size_t pending() const noexcept;
```

**Library**

`libex2`

**Description**

`Drained`를 전달하기 전에 `0`이 됩니다.

**Returns**

아직 쓰지 못한 바이트 수입니다.

**Classification**

입출력. 스트림이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExStream::write`](#write)

## flushAndClose

큐에 남은 출력을 모두 쓴 뒤 닫습니다.

**Synopsis**

```cpp
#include <ex.h>

void flushAndClose();
```

**Library**

`libex2`

**Description**

읽기를 멈추고 `Closing` 상태가 되며 이후의 쓰기를 거부합니다. 큐를 다 쓰면 `Closed`를, 쓰다가 실패하면 `Failed`를 전달합니다. 큐가 비어 있거나 연결이 진행 중이면 즉시 닫고 이벤트를 전달하지 않습니다.

**Returns**

반환값이 없습니다.

**Classification**

입출력. 스트림이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExStream::close`](#close) · [`ExStream::getState`](#getstate) · [예제](#examples)

## close

큐에 남은 출력을 버리고 즉시 닫습니다.

**Synopsis**

```cpp
#include <ex.h>

void close() noexcept override;
```

**Library**

`libex2`

**Description**

[ExIoHandle::close](ExIoHandle.md#close)처럼 디스크립터를 해제하고 `Idle` 상태로 돌아갑니다. 이벤트는 전달하지 않습니다. 버퍼에 받은 입력은 다음에 열 때까지 읽을 수 있습니다.

**Returns**

반환값이 없습니다.

**Classification**

입출력. 스트림이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExStream::flushAndClose`](#flushandclose)

## getState

스트림의 상태를 반환합니다.

**Synopsis**

```cpp
#include <ex.h>

enum State : uint8 {
    Idle,
    Opening,
    Open,
    Closing,
};

State getState() const noexcept;
```

**Library**

`libex2`

**Description**

| 상태 | 의미 |
| --- | --- |
| `Idle` | 디스크립터가 없습니다. |
| `Opening` | 연결이 진행 중입니다. 쓰기는 큐에 넣습니다. |
| `Open` | 읽고 쓰는 중입니다. |
| `Closing` | `flushAndClose()`가 큐에 남은 출력을 쓰는 중입니다. |

**Returns**

현재 상태입니다.

**Classification**

입출력. 스트림이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExSocket::connect`](ExSocket.md#connect) · [`ExIoHandle::isOpen`](ExIoHandle.md#isopen)

## isPacket

데이터그램을 주고받는 스트림인지 확인합니다.

**Synopsis**

```cpp
#include <ex.h>

bool isPacket() const noexcept;
```

**Library**

`libex2`

**Description**

[ExDatagram](ExDatagram.md) 같은 데이터그램 스트림은 `write()`마다 데이터그램 하나를 보냅니다. 최대 64KiB인 데이터그램은 받는 즉시 [framer](#linkframer)가 패킷으로 나누고, 패킷마다 전달한 뒤 남은 부분은 버립니다. 그래서 이벤트 사이에 버퍼에 남는 입력이 없습니다. framer가 없으면 입력을 버립니다. 버린 데이터는 [`Dropped`](ExIoHandle.md#exioevent)로 알리며, 빈 데이터그램은 무시합니다. 입력이 끝나도 `Closed`를 전달하지 않으며, 거부된 데이터그램 때문에 닫히지도 않습니다.

**Returns**

데이터그램 스트림이면 `true`입니다.

**Classification**

입출력. 스트림이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExDatagram::setPeer`](ExDatagram.md#setpeer) · [`ExStream::write`](#write)

## setBufferLimits

입력과 출력 버퍼의 크기를 정합니다.

**Synopsis**

```cpp
#include <ex.h>

void setBufferLimits(size_t inputLimit, size_t outputLimit);
```

**Library**

`libex2`

**Description**

기본값은 입력 64KiB, 출력 1MiB입니다. 입력 한도는 원형 버퍼 크기인 `InputCapacity`(64KiB)와 1바이트 사이로 제한됩니다. 입력 버퍼가 가득 차면 디스크립터 읽기를 멈추므로, 프로세스 메모리가 끝없이 늘지 않고 상대 쪽이 대기하게 됩니다. 연결이 끊긴 뒤에도 남은 데이터는 계속 읽으며, 수신자가 가득 찬 버퍼를 비우지 않으면 `ENOBUFS`로 실패합니다. 출력 한도는 `write()`가 받아 둘 큐의 크기를 제한합니다.

**Returns**

반환값이 없습니다.

**Classification**

입출력. 스트림이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExStream::write`](#write) · [`ExStream::available`](#available) · [예제](#examples)

## 파생 스트림

파생 클래스는 스트림의 OS 호출과 입출력 프로시저를 바꿀 수 있습니다.

**Synopsis**

```cpp
#include <ex.h>

protected:
    explicit ExStream(bool packets) noexcept;
    virtual int64 readSome(void* buffer, size_t size);
    virtual int64 writeSome(const void* data, size_t size);
    virtual int32 completeOpen();
    bool begin(ExWatch* watch, ExIoFd handle, uint32 mode, bool pending, Model model);
    bool isPacketEvent() const noexcept;
    void setZeroReadEof(bool eof) noexcept;

    uint32 onIo(uint32 events);
    uint32 onReady(uint32 events);
    uint32 onOverlapped(uint32 events);
```

**Library**

`libex2`

**Description**

`readSome()`과 `writeSome()`은 바이트 수를 반환하거나, `-EAGAIN`처럼 `errno` 값에 음수 부호를 붙여 반환합니다. `readSome()`은 파일 끝에서 `0`을 반환합니다. Windows의 `Overlapped` 스트림에서 기본 함수는 스테이징 버퍼와 데이터를 주고받으며, 작업이 진행 중이면 `-EAGAIN`을 반환합니다. `setZeroReadEof(false)`를 호출하면 0바이트로 완료된 읽기가 스트림을 끝내지 않고 다음 읽기를 시작합니다. 읽기 시간이 초과되는 장치를 위한 설정이며, Windows의 [ExSerial](ExSerial.md)이 사용합니다. `begin()`은 이미 연 디스크립터를 주어진 [모델](ExIoHandle.md#getmodel)로 등록합니다. `pending`을 지정하면 `Opening` 상태로 시작하고, 디스크립터에 쓸 수 있게 되면 `completeOpen()`을 호출합니다. `completeOpen()`이 `0`을 반환하면 `Opened`를, `errno` 값을 반환하면 `Failed`를 전달합니다. [ExSocket](ExSocket.md)은 이 함수들로 `recv()`, `send()`와 non-blocking 연결의 결과를 처리합니다.

`packets`를 지정한 생성자는 [데이터그램 스트림](#ispacket)을 만듭니다. 이때 `readSome()`과 `writeSome()`은 호출마다 데이터그램 하나를 다루며, `readSome()`이 반환한 `0`은 파일 끝이 아니라 빈 데이터그램입니다. 데이터그램은 다음 `readSome()` 전에 패킷으로 나뉘어 전달되므로, 파생 클래스는 [ExDatagram](ExDatagram.md)의 보낸 쪽 주소처럼 데이터그램별 정보를 `readSome()`이 갱신하는 멤버 하나에 보관하면 됩니다. `isPacketEvent()`는 framer로 나눈 패킷을 전달하는 동안 `true`입니다.

생성자는 `onIo()`를 [입출력 프로시저](ExIoHandle.md#파생-핸들)로 설치합니다. `onIo()`는 `Overlapped` 핸들이면 `onOverlapped()`를, 그 밖에는 `onReady()`를 호출합니다. `onReady()`는 준비 상태 비트로 버퍼링합니다. `EPOLLOUT`에서 큐의 출력을 쓰고, `EPOLLIN`에서 입력을 채우며, `EPOLLHUP`이나 `EPOLLERR`에서 닫습니다. `onOverlapped()`는 끝난 읽기와 쓰기를 [ExIoOverlap::wake()](ExIoOverlap.md#wake)로 기다리지 않고 거둔 뒤, 진행 중인 읽기가 없으면 `EPOLLIN`을, 진행 중인 쓰기가 없으면 `EPOLLOUT`을 `onReady()`에 전달하고, 쓰기 실패는 `Failed`로 알립니다. Windows가 아니면 `onReady()`와 같습니다. 파생 스트림은 `setIoProc()`으로 자신의 프로시저를 설치하고, 이 함수들을 호출해 버퍼링을 유지할 수 있습니다.

**Classification**

입출력. 스트림이 속한 워치의 스레드에서 호출됩니다.

**See also**

[`ExSocket::connect`](ExSocket.md#connect) · [`ExDatagram::receiveFrom`](ExDatagram.md#receivefrom) · [`ExIoEvent`](ExIoHandle.md#exioevent)

## Examples

출력 한도를 256KiB로 정한 소켓 쌍으로 1MiB를 보냅니다. 큐가 가득 차면 `write()`가 데이터를 거부하고, `Drained`가 오면 전송을 이어 갑니다. 마지막 바이트를 쓴 뒤 `flushAndClose()`가 보내는 쪽을 닫고, 받는 쪽은 파일 끝에서 `Closed`를 받습니다.

```cpp
#include <ex.h>
#include <algorithm>
#include <cstdio>
#include <string>
#include <sys/socket.h>

// 작은 큐 한도로 1MiB를 보내고 도착한 양을 셉니다.
struct Transfer {
    ExLife life;
    ExSocket sender, receiver;
    std::string payload = std::string(1024U * 1024U, 'x');
    size_t sent = 0;
    size_t received = 0;
    ExWeakLife lifetime() const { return life.weak(); }

    void pump() {
        while (sent < payload.size()) {
            const size_t chunk = std::min<size_t>(64U * 1024U, payload.size() - sent);
            if (!sender.write(payload.data() + sent, chunk)) {
                return; // ENOBUFS: Drained를 기다립니다.
            }
            sent += chunk;
        }
        sender.flushAndClose();
    }
    uint32 onSender(ExStream*, ExIoEvent* event) {
        if (event->type == ExIoEvent::Drained) {
            pump();
        }
        return Ex_Continue;
    }
    uint32 onReceiver(ExStream* stream, ExIoEvent* event) {
        received += stream->readAll().size();
        if (event->type == ExIoEvent::Closed) {
            std::printf("received %zu bytes\n", received);
            ExQuitMainLoop();
        }
        return Ex_Continue;
    }
};

int main() {
    ExWatch loop("stream");
    ExInitProcess(&loop, "./stream");
    if (!loop.init(8, 0)) {
        ExFiniProcess();
        return 1;
    }
    loop.enter();
    int result = 1;
    {
        Transfer transfer;
        int fds[2];
        if (socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, fds) == 0 &&
            transfer.sender.adopt(&loop, fds[0]) && transfer.receiver.adopt(&loop, fds[1])) {
            transfer.sender.setBufferLimits(64U * 1024U, 256U * 1024U);
            transfer.sender.link(&transfer, &Transfer::onSender);
            transfer.receiver.link(&transfer, &Transfer::onReceiver);
            transfer.pump();
            result = ExMainLoop();
        }
    }
    loop.leave();
    loop.fini();
    ExFiniProcess();
    return result;
}
```

`received 1048576 bytes`를 출력합니다. 소켓 쌍에 `ExSocket`을 사용해서, 상대가 닫혀도 `SIGPIPE` 대신 `EPIPE`로 알립니다.

[이 예제 빌드와 실행](README.md#독립-예제-실행) · [stream.cpp](../../../../libextk/tests/stream.cpp) · [페이지 처음](#exstream-api) · [API 색인](README.md)
