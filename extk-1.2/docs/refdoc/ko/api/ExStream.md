# ExStream 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExStream.md)

`ExStream`은 크기가 제한된 입출력 버퍼로 바이트 스트림을 읽고 씁니다. 읽기와 쓰기는 비차단 방식이며 입력은 패킷 단위로 나누어 받을 수도 있습니다.

[libex2/excu/exstream.h](../../../../libex2/excu/exstream.h) · [libex2/excu/exstream.cpp](../../../../libex2/excu/exstream.cpp)

콘솔 앱은 `libec2`를 링크하고 다른 EXTK 헤더보다 `<excu2.h>`를 먼저 포함합니다. 아래 `ExMainLoop()` 예제는 `<extk2.h>`와 `libex2`를 사용합니다.

[`prepareBuffers`](#preparebuffers) · [`usesExternalBuffers`](#preparebuffers) · [`inputCapacity`](#preparebuffers) · [`outputCapacity`](#preparebuffers) · [`recordCapacity`](#preparebuffers) · [`adopt`](#adopt) · [`open`](#open) · [`write`](#write) · [`linkFramer`](#linkframer) · [`linkFramerDirect`](#linkframer) · [`unlinkFramer`](#linkframer) · [`read`](#read) · [`readAll`](#readall) · [`skip`](#skip) · [`peek`](#peek) · [`available`](#available) · [`pending`](#pending) · [`pendingRecords`](#pending) · [`peakPending`](#pending) · [`peakRecords`](#pending) · [`outputOverflows`](#pending) · [`flushAndClose`](#flushandclose) · [`close`](#close) · [`getState`](#getstate) · [`isPacket`](#ispacket) · [`setBufferLimits`](#setbufferlimits) · [파생 스트림](#파생-스트림)

`ExStream`은 [ExIoHandle](ExIoHandle.md)을 상속합니다. [link](ExIoHandle.md#link)로 수신자를 연결하면 `Readable`, `Drained`, `Closed`, `Failed` 이벤트를 받습니다. [ExSerial](ExSerial.md), [ExSocket](ExSocket.md), [ExDatagram](ExDatagram.md)이 이 클래스를 상속하므로 `ExStream*`을 받는 수신자와 [framer](#linkframer) 하나로 모두 처리할 수 있습니다. [prepareBuffers](#preparebuffers)로 입력과 출력 원형 버퍼의 용량을 미리 정할 수 있습니다. [exserial.h](../../../../libex2/excu/exserial.h) 끝의 사용 예 주석에서 세 클래스를 함께 쓰는 방법을 볼 수 있습니다. `Readable` 수신자가 스트림을 다시 열면 이전 연결의 EOF나 오류로 새 연결이 닫히지 않습니다.

## prepareBuffers

입출력 원형 버퍼와 데이터그램 대기열을 미리 준비합니다. 스트림이 직접 할당하거나 소유자가 제공한 저장소를 빌려 씁니다.

**Synopsis**

```cpp
#include <extk2.h>

static constexpr size_t InputCapacity = 64U * 1024U;
static constexpr size_t DefaultOutputCapacity = 64U * 1024U;
static constexpr size_t DefaultPacketOutputCapacity = 8U * 1024U;
static constexpr size_t DefaultRecordCapacity = 64U;
static constexpr size_t FlushBytes = 64U * 1024U;
static constexpr size_t FlushRecords = 64U;

#ifdef WIN32
struct Async {
    ExIoOverlapWin32 port;
    ExIoOverlap engine;
    Async() noexcept;
};
#endif

struct Buffers {
    uint8* input = nullptr;
    size_t inputBytes = 0U;
    uint8* output = nullptr;
    size_t outputBytes = 0U;
    size_t* lengths = nullptr;
    size_t recordCount = 0U;
    uint8* scratch = nullptr;
    size_t scratchBytes = 0U;
    ExSockAddr* destinations = nullptr;
    size_t destinationCount = 0U;
#ifdef WIN32
    Async* async = nullptr;
#endif
};

template <size_t In, size_t Out>
struct Storage {
    std::array<uint8, In> input;
    std::array<uint8, Out> output;
    Buffers buffers() & noexcept;
};

bool prepareBuffers(size_t inputBytes, size_t outputBytes,
                    size_t recordCount = DefaultRecordCapacity) noexcept;
bool prepareBuffers(const Buffers& buffers) noexcept;
bool usesExternalBuffers() const noexcept;
size_t inputCapacity() const noexcept;
size_t outputCapacity() const noexcept;
size_t recordCapacity() const noexcept;
```

**Arguments**

- `inputBytes`, `outputBytes` — 각 원형 버퍼의 바이트 수입니다. 입력은 최대 64 KiB입니다. 한 방향에 `0`을 지정하면 그 방향을 사용할 수 없습니다.
- `recordCount` — 동시에 대기할 수 있는 데이터그램 수입니다. 데이터그램 송신을 사용하면 한 칸 이상이 필요합니다. 바이트 스트림에서는 무시합니다.
- `buffers` — 소유자가 제공하는 쓰기 가능한 배열과 크기입니다. 각 배열은 원소 타입에 맞게 정렬하고 서로 겹치지 않게 둡니다. 쓰지 않는 배열의 포인터는 `nullptr`로, 크기는 `0`으로 설정합니다.
- `lengths`, `scratch` — 데이터그램 송신에 필요한 길이 배열 `recordCount`개와 임시 버퍼입니다. 링 끝에서 나뉜 데이터그램을 한 번에 전송하려면 `scratchBytes`가 `min(outputBytes, InputCapacity)` 이상이어야 합니다.
- `destinations` — [ExDatagram](ExDatagram.md#open)은 송신할 데이터그램마다 목적지를 보관하므로 `destinationCount`가 `recordCount` 이상이어야 합니다. 두 값 모두 원소 수입니다.
- `async` — Windows에서 외부 버퍼로 파일, 파이프 또는 직렬 포트를 열 때 핸들마다 별도의 `Async` 객체를 지정합니다. 소켓에는 필요 없습니다.

**Library**

`libec2` / `libex2`

**Description**

읽지 않은 입력이 없는 `Idle` 상태에서 호출합니다. 패킷을 전달하거나 framer를 실행하는 동안에는 교체할 수 없습니다. 준비에 성공하면 처리 한도를 새 용량으로 맞추고 사용량 통계를 초기화합니다. 실패하면 기존 버퍼와 통계를 유지합니다. [setBufferLimits](#setbufferlimits)는 준비된 저장소 안에서 처리 한도만 바꿉니다.

크기를 넘기면 입력과 출력, 데이터그램용 임시 버퍼를 한 블록에 할당합니다. 데이터그램의 길이 배열과 `ExDatagram`의 목적지 배열은 따로 할당합니다. 준비를 생략하면 각 방향을 처음 열 때 필요한 버퍼를 할당합니다. 같은 방향으로 다시 열면 기존 버퍼를 재사용합니다. 입력 기본값은 64 KiB입니다.

| 종류 | 기본 출력 | 양방향 기본 버퍼 합계 |
| --- | ---: | ---: |
| `ExStream`, [ExSerial](ExSerial.md#open), [ExIoFifo](ExIoFifo.md#create) | 64 KiB | 128 KiB |
| [ExSocket](ExSocket.md#connect) | 256 KiB | 320 KiB |
| [ExDatagram](ExDatagram.md#open) | 8 KiB, 64칸 | 89 KiB |

데이터그램 합계는 `sizeof(size_t) == 8`, `sizeof(ExSockAddr) == 136`일 때 임시 버퍼와 두 배열을 포함합니다. 객체와 연결, Windows의 `Async`, OS 버퍼는 별도입니다. 한 방향만 열면 기본 버퍼도 그 방향에만 준비합니다.

`Buffers`를 넘기면 스트림은 메모리를 새로 할당하지 않고 포인터와 크기만 보관합니다. 바이트 스트림에는 처음 네 필드만 필요하며, `ExStream::Storage<In, Out>`의 `buffers()`로 채울 수 있습니다. 데이터그램에는 [ExDatagram::Storage](ExDatagram.md#open)를 사용합니다. 저장소는 스트림마다 따로 두고, `close()` 후에도 다음 준비가 성공하거나 스트림이 소멸할 때까지 주소와 수명을 유지합니다. 저장소를 스트림보다 먼저 선언하면 소멸 순서가 맞습니다.

초기화 중에 핸들을 열고 수신자와 framer를 연결합니다. Windows에서는 외부 버퍼에 `async`가 없으면 중첩 입출력 핸들을 열 때 `EINVAL`로 실패합니다. 내부 버퍼를 쓰면 처음 열 때 `Async`를 따로 할당합니다. 긴 Windows 경로 변환과 FIFO 경로 저장에도 할당이 발생할 수 있습니다. 처리 중에는 [read](#read)로 고정 배열에 읽고, 소유자가 수명을 관리하는 콜백은 [linkDirect](ExIoHandle.md#link)와 [linkFramerDirect](#linkframer)로 연결합니다. 사용자 콜백과 OS 내부의 할당은 따로 확인합니다.

**Returns**

`prepareBuffers()`는 성공하면 `true`를 반환합니다. 사용 중이면 `EBUSY`, 잘못된 크기나 저장소 구성에는 `EINVAL`, 내부 할당 실패에는 `ENOMEM`과 함께 `false`를 반환합니다. `usesExternalBuffers()`는 소유자의 저장소를 사용할 때 `true`입니다. 용량 조회 함수는 확보한 바이트 수 또는 레코드 수를 반환합니다. 준비하지 않은 항목은 `0`입니다.

**Classification**

입출력. 스트림이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExStream::pending`](#pending) · [`ExStream::setBufferLimits`](#setbufferlimits) · [`ExDatagram`](ExDatagram.md#examples)

## adopt

이미 연 디스크립터의 소유권을 넘겨받습니다.

**Synopsis**

```cpp
#include <extk2.h>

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

`libec2` / `libex2`

**Description**

워치에 등록할 때는 기존 스트림을 먼저 닫습니다. 스트림이 디스크립터를 소유하며 등록에 실패해도 디스크립터를 닫습니다. Linux에서는 등록 전에 디스크립터를 비차단 모드로 바꿉니다. 기본 epoll 구성에서는 일반 파일을 감시할 수 없어 `EPERM`으로 실패합니다.

Windows에서는 [`Overlapped` 모델](ExIoHandle.md#getmodel)을 사용합니다. [ExIoOverlap](ExIoOverlap.md) 엔진은 읽기와 쓰기에 각각 16KiB 임시 버퍼를 사용하며, 두 작업을 동시에 하나씩 처리할 수 있습니다. 스트림은 Linux와 같은 이벤트를 전달합니다. `FILE_FLAG_OVERLAPPED`로 연 핸들을 사용해주세요. 소켓은 [ExSocket::adopt](ExSocket.md#adopt)에 전달해주세요.

읽는 쪽이 닫힌 파이프나 FIFO에 쓰면 앱이 신호를 무시하도록 설정하지 않은 한 `SIGPIPE`가 발생합니다. [ExSocket](ExSocket.md)은 이 신호를 일으키지 않습니다.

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
#include <extk2.h>

bool open(ExWatch* watch, const char* path, uint32 mode = ReadWrite);
```

**Arguments**

- `watch` — 이벤트를 전달할 워치입니다. `nullptr`이면 `exWatchLast`를 사용합니다.
- `path` — 문자 장치나 FIFO의 경로입니다. Windows에서는 `\\.\pipe\name`처럼 UTF-8로 적은 장치나 명명된 파이프의 경로입니다.
- `mode` — `ReadOnly`, `WriteOnly`, `ReadWrite` 중 하나입니다.

**Library**

`libec2` / `libex2`

**Description**

Linux에서는 `O_CLOEXEC`와 `O_NOCTTY`를 지정해 비차단 모드로 열고 `adopt()`와 같은 방식으로 등록합니다. FIFO를 `WriteOnly`로 열 때 읽는 쪽이 없으면 `ENXIO`로 실패합니다. Windows에서는 `CreateFileW()`에 `OPEN_EXISTING`과 `FILE_FLAG_OVERLAPPED`를 지정하고 공유를 허용하지 않습니다. 직렬 포트는 [ExSerial::open](ExSerial.md#open)으로 엽니다.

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
#include <extk2.h>

bool write(const void* data, size_t size);
bool write(const std::string& data);
```

**Arguments**

- `data` — 전송할 버퍼 또는 문자열입니다.
- `size` — 버퍼에서 전송할 바이트 수입니다. 문자열을 넘기면 `data.size()`를 사용합니다.

**Library**

`libec2` / `libex2`

**Description**

큐가 비어 있으면 바로 쓰고, 쓰지 못한 데이터는 큐에 넣습니다. 연결 중이면 `Opened` 뒤에 보냅니다. 즉시 쓰기와 큐를 비우는 작업은 각각 한 번에 최대 `FlushBytes`(64 KiB)까지 처리하며 `writeSome()`을 최대 `FlushRecords`회(64회) 호출합니다. Linux에서는 이 한도에 도달해 전송을 멈추면 내장 타이머로 1ms 뒤에 다시 시도합니다. 쓰기 알림이 늦어져도 전송을 이어 가기 위해서입니다. 다음에 쓸 수 있을 때 남은 데이터를 보내고, 큐를 비우면 `Drained`를 전달합니다. 바이트 스트림에서 즉시 쓰기가 실패하면 `Failed`를 알리지 않고 스트림을 닫습니다.

Windows에서는 전송 한도에 도달해 양보할 때 이벤트에 다시 신호를 보냅니다. [TCP 소켓](ExSocket.md#connect)의 입력 링이 가득 찼다가 수신 처리로 공간이 생기면 다음 차례에 다시 읽습니다. 이때 새 `FD_READ` 알림이 올 때까지 기다리지 않습니다.

[데이터그램 스트림](#ispacket)에서는 호출마다 빈 데이터그램을 포함해 데이터그램 하나를 보내고, 큐에 넣은 데이터그램도 경계를 유지합니다. OS가 바로 거부한 데이터그램은 `write()`가 `false`를 반환하고 오류를 남깁니다. 큐에 있다가 나중에 거부된 데이터그램은 `Dropped`로 알립니다. 두 경우 모두 스트림은 열린 상태로 남습니다.

대기열의 바이트 한도를 넘거나 데이터그램 슬롯이 없으면 요청 전체를 `ENOBUFS`로 거부합니다. 빈 데이터그램도 대기할 때 한 칸을 씁니다. `prepareBuffers()`나 `setBufferLimits()`로 지정한 한도는 대기열이 비어 있어도 적용합니다.

데이터그램의 기본 한도를 그대로 쓰고 `Open` 상태에서 대기열이 비어 있으면 8 KiB를 초과하고 64 KiB 이하인 데이터그램도 즉시 송신을 시도합니다. OS가 `EAGAIN`을 반환하면 대기열에 넣을 수 없어 `ENOBUFS`로 실패합니다. 이 경로에서 64 KiB를 넘으면 `EMSGSIZE`로 거부합니다. 전송 프로토콜의 한도는 더 작을 수 있습니다. `write()`의 성공과 `Drained`는 상대편의 수신을 보장하지 않습니다.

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
#include <extk2.h>

struct ExIoPacket {
    size_t available;
    size_t skip;
    size_t length;
};

template <typename A, typename W, typename C>
ExLink linkFramer(A* receiver, uint32 (A::*method)(W*, C*));

template <typename A, typename W, typename C>
ExLink linkFramer(const ExWeakLife& life, A* receiver, uint32 (A::*method)(W*, C*));

template <typename A, typename W, typename C>
bool linkFramerDirect(A* receiver, uint32 (A::*method)(W*, C*));
void unlinkFramer() noexcept;
```

**Arguments**

- `life` — 만료되면 연결을 끝내는 토큰입니다. 첫 번째 형식은 `receiver->lifetime()`을 사용합니다.
- `receiver` — 패킷 길이를 계산할 멤버 함수를 가진 객체입니다.
- `method` — 스트림을 `W*`로, `ExIoPacket*`을 받는 멤버 함수입니다. `W`는 스트림의 클래스이거나 그 기반 클래스여야 합니다.

**Library**

`libec2` / `libex2`

**Description**

입력이 도착할 때마다 스트림이 framer를 호출합니다. `available`은 현재 버퍼에 있는 바이트 수입니다. [peek](#peek)으로 내용을 확인하고 시작 표시 앞의 잡음처럼 먼저 버릴 바이트 수를 `skip`에 지정합니다. 그 뒤에 완성된 패킷이 있으면 패킷 크기를 `length`에 기록합니다. 입력이 더 필요하면 `length`를 `0`으로 둡니다. 완성된 패킷마다 스트림은 `size`에 패킷 크기를 담아 `Readable`을 한 번 전달한 뒤 framer를 다시 호출합니다. 이 이벤트를 처리하는 동안 [read](#read)는 패킷 끝에서 멈춥니다. 수신자가 읽지 않은 나머지 데이터는 버립니다. 바이트 스트림에서 `length`가 `skip` 처리 후 남은 바이트 수와 입력 한도를 모두 넘으면 스트림은 입력을 버리고 `EMSGSIZE`를 담은 [`Dropped`](ExIoHandle.md#exioevent)를 전달합니다. framer가 `skip`으로 건너뛴 바이트는 따로 알리지 않습니다.

framer는 입력을 버퍼에서 꺼내지 않고 내용만 확인합니다. framer 안에서 `read()`, `readAll()`, `skip()`을 호출하면 입력을 꺼내지 않고 `getError()`에 `EBUSY`를 남기며 단언 실패 메시지를 출력합니다. `close()`는 framer가 반환한 뒤에 적용되며 이후에는 패킷을 전달하지 않습니다. framer 안에서 스트림을 소멸시키거나 데이터를 쓸 수는 있지만 새 핸들을 연결할 수는 없습니다. framer가 예외를 던져도 예약한 `close()`를 처리합니다. 패킷 수신자가 예외를 던지면 스트림은 현재 패킷의 나머지를 버리고 예외를 전파합니다.

framer가 없으면 바이트 스트림은 버퍼의 입력 전체를 `Readable`로 알립니다. [데이터그램 스트림](#ispacket)은 데이터그램마다 따로 패킷을 나누고 남은 부분을 버리므로 framer가 필요합니다. framer가 없으면 입력을 버리고 assertion 메시지를 출력하며 `ENOMSG`를 담은 `Dropped`를 전달합니다. 데이터그램에서 framer가 나누지 못한 나머지는 `EBADMSG`로, 데이터그램보다 긴 패킷은 `EMSGSIZE`로 알립니다.

스트림 하나에는 framer 하나만 연결됩니다. 새로 연결하면 이전 연결을 대체하고, `Ex_Remove`를 반환한 framer는 연결이 끊깁니다.

`linkFramer()`는 수명 토큰과 동적 연결 노드를 사용합니다. `linkFramerDirect()`는 수신자 주소와 멤버 함수만 저장합니다. 직접 연결할 때는 소유자가 마지막 호출이 끝날 때까지 객체를 유지합니다. `close()` 뒤에도 연결이 남으므로 객체를 해제하기 전에 `unlinkFramer()`로 연결을 끊습니다.

**Returns**

새 연결의 `ExLink`를 반환합니다. `receiver`나 `method`가 null이거나 토큰이 이미 만료됐으면 빈 핸들을 반환합니다.

`linkFramerDirect()`는 성공하면 `true`, 수신자나 멤버 함수가 null이면 `false`를 반환합니다. `unlinkFramer()`는 현재 framer 연결을 해제하며 반환값이 없습니다.

**Classification**

입출력. 스트림이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExStream::peek`](#peek) · [`ExIoHandle::link`](ExIoHandle.md#link) · [`ExIoEvent`](ExIoHandle.md#exioevent) · [예제](#examples)

## read

버퍼에 받은 입력을 복사합니다.

**Synopsis**

```cpp
#include <extk2.h>

size_t read(void* buffer, size_t size);
```

**Arguments**

- `buffer` — 복사한 입력을 저장할 버퍼입니다.
- `size` — 복사할 최대 바이트 수입니다.

**Library**

`libec2` / `libex2`

**Description**

입력 버퍼에서 최대 `size`바이트를 꺼냅니다. OS를 기다리지 않습니다. 입력 버퍼가 가득 차면 디스크립터 읽기를 멈추고, 버퍼에서 꺼내면 다시 읽습니다. `Closed`나 `Failed` 뒤에도 버퍼에 남은 입력은 읽을 수 있습니다. 패킷 이벤트 중에는 패킷 끝에서 멈춥니다. [linkFramer](#linkframer)에서 확인하면 됩니다. framer 안에서는 `EBUSY`와 함께 `0`을 반환합니다.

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
#include <extk2.h>

std::string readAll();
```

**Library**

`libec2` / `libex2`

**Description**

`read()`가 반환할 수 있는 바이트를 모두 꺼냅니다. 평소에는 버퍼 전체, 패킷 이벤트 중에는 패킷의 나머지입니다. 반환할 `std::string`을 만들 때 메모리를 동적으로 할당할 수 있습니다. 고정 버퍼가 필요하면 [read](#read)를 사용합니다.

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
#include <extk2.h>

size_t skip(size_t size);
```

**Arguments**

- `size` — 입력 버퍼에서 건너뛸 최대 바이트 수입니다.

**Library**

`libec2` / `libex2`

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
#include <extk2.h>

size_t peek(void* buffer, size_t size, size_t offset = 0U) const;
```

**Arguments**

- `buffer` — 복사한 입력을 저장할 버퍼입니다.
- `size` — 복사할 최대 바이트 수입니다.
- `offset` — 읽지 않은 첫 바이트부터 복사를 시작할 위치까지의 바이트 수입니다.

**Library**

`libec2` / `libex2`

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
#include <extk2.h>

size_t available() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

패킷 이벤트 밖에서는 버퍼에 있는 바이트 수입니다. [`setBufferLimits()`](#setbufferlimits)로 입력 한도를 낮췄거나 상대가 연결을 끊은 뒤 남은 데이터를 읽으면 이 값이 입력 한도를 넘을 수 있습니다. 패킷 이벤트 중에는 패킷에서 아직 읽지 않은 바이트 수입니다.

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
#include <extk2.h>

size_t pending() const noexcept;
size_t pendingRecords() const noexcept;
size_t peakPending() const noexcept;
size_t peakRecords() const noexcept;
uint64 outputOverflows() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

빈 데이터그램만 대기하면 `pending()`은 `0`이어도 `pendingRecords()`는 양수입니다. 같은 저장소로 다시 열면 최대 사용량과 거절 횟수는 유지됩니다.

**Returns**

`pending()`과 `pendingRecords()`는 대기 바이트 수와 데이터그램 수입니다. `peakPending()`과 `peakRecords()`는 각각의 최댓값입니다. `outputOverflows()`는 바이트 또는 레코드 한도 때문에 `ENOBUFS`로 거절한 쓰기 요청 수입니다.

**Classification**

입출력. 스트림이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExStream::write`](#write)

## flushAndClose

큐에 남은 출력을 모두 쓴 뒤 닫습니다.

**Synopsis**

```cpp
#include <extk2.h>

void flushAndClose();
```

**Library**

`libec2` / `libex2`

**Description**

읽기를 멈추고 `Closing` 상태가 되며 이후의 쓰기를 거부합니다. 상대가 송신만 종료해 이미 `Closing`이 된 경우에도 `flushAndClose()`는 남은 출력을 유지합니다. 큐를 다 쓰면 `Closed`를, 쓰다가 실패하면 `Failed`를 전달합니다. 큐가 비어 있거나 연결이 진행 중이면 즉시 닫고 이벤트를 전달하지 않습니다.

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
#include <extk2.h>

void close() noexcept override;
```

**Library**

`libec2` / `libex2`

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
#include <extk2.h>

enum State : uint8 {
    Idle,
    Opening,
    Open,
    Closing,
};

State getState() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

| 상태 | 의미 |
| --- | --- |
| `Idle` | 디스크립터가 없습니다. |
| `Opening` | 연결이 진행 중입니다. 쓰기는 큐에 넣습니다. |
| `Open` | 읽고 쓰는 중입니다. |
| `Closing` | `flushAndClose()`를 호출했거나 상대가 송신을 끝낸 뒤 남은 출력을 마저 쓰는 중입니다. 새 쓰기는 거부합니다. |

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
#include <extk2.h>

bool isPacket() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

[ExDatagram](ExDatagram.md) 같은 데이터그램 스트림은 `write()`마다 데이터그램 하나를 보냅니다. 최대 64 KiB인 데이터그램은 받는 즉시 [framer](#linkframer)가 패킷으로 나누고, 패킷마다 전달한 뒤 남은 부분은 버립니다. 그래서 이벤트 사이에 버퍼에 남는 입력이 없습니다. framer가 없으면 입력을 버립니다. 버린 데이터는 [`Dropped`](ExIoHandle.md#exioevent)로 알리며, 빈 데이터그램은 무시합니다. 입력이 끝나도 `Closed`를 전달하지 않으며, 거부된 데이터그램 때문에 닫히지도 않습니다.

**Returns**

데이터그램 스트림이면 `true`입니다.

**Classification**

입출력. 스트림이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExDatagram::setPeer`](ExDatagram.md#setpeer) · [`ExStream::write`](#write)

## setBufferLimits

입출력 원형 버퍼의 처리 한도를 정합니다.

**Synopsis**

```cpp
#include <extk2.h>

void setBufferLimits(size_t inputLimit, size_t outputLimit);
```

**Arguments**

- `inputLimit` — 입력 버퍼에 보관할 최대 바이트 수입니다.
- `outputLimit` — 출력 큐에 보관할 최대 바이트 수입니다.

**Library**

`libec2` / `libex2`

**Description**

처음 열기 전에 호출하면 [기본 버퍼 크기](#preparebuffers) 대신 지정한 한도에 맞춰 저장소를 준비합니다. 입력 한도는 1바이트부터 `InputCapacity`(64 KiB)까지로 제한합니다. 이미 준비한 버퍼는 재할당하지 않습니다. 이때 활성화한 입력의 한도는 1바이트부터 입력 버퍼의 용량까지, 출력 한도는 0부터 출력 버퍼의 용량까지입니다. 데이터그램 대기열의 칸 수는 바뀌지 않습니다.

입력 한도를 낮춰도 이미 버퍼에 있는 데이터는 유지됩니다. 바이트 스트림은 버퍼에 있는 바이트 수가 입력 한도 이상이면 디스크립터에서 읽기를 멈추므로 송신 측이 대기할 수 있습니다. 연결이 끊긴 뒤에는 입력 한도를 넘어도 남은 데이터를 읽습니다. 이때 수신자가 가득 찬 원형 버퍼를 비우지 않으면 스트림이 `ENOBUFS`로 실패합니다. 입력 한도를 넘긴 데이터그램은 통째로 버립니다.

출력 한도는 [write()](#write)가 대기열에 넣을 수 있는 바이트 수를 제한합니다. 이 함수를 호출하면 대기열이 비어 있어도 한도를 넘는 데이터그램은 즉시 송신을 시도하지 않고 `ENOBUFS`로 거부합니다.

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
#include <extk2.h>

protected:
    explicit ExStream(bool packets) noexcept;
    virtual int64 readSome(void* buffer, size_t size);
    virtual int64 writeSome(const void* data, size_t size);
    virtual int32 completeOpen();
    virtual bool prepareRecords(size_t count) noexcept;
    virtual bool borrowRecords(ExSockAddr* addresses, size_t count) noexcept;
    virtual void rememberRecord(size_t index) noexcept;
    size_t frontRecord() const noexcept;
    bool begin(ExWatch* watch, ExIoFd handle, uint32 mode, bool pending, Model model);
    bool isPacketEvent() const noexcept;
    void setZeroReadEof(bool eof) noexcept;

    uint32 onIo(uint32 events);
    uint32 onReady(uint32 events);
    uint32 onOverlapped(uint32 events);
```

**Arguments**

- `packets` — 데이터그램 경계를 유지하려면 `true`를 지정합니다.
- `buffer`, `data`, `size` — 읽기 대상 버퍼, 쓰기 원본 버퍼와 한 번에 읽거나 쓸 최대 바이트 수입니다.
- `addresses`, `count` — 외부 목적지 주소 배열과 준비할 레코드 슬롯 수입니다.
- `index` — 대기 중인 데이터그램의 정보를 저장할 슬롯 번호입니다.
- `watch`, `handle`, `mode` — 입출력을 감시할 워치, 열린 핸들과 읽기·쓰기 모드입니다.
- `pending` — 연결을 완료해야 하면 `true`를 지정합니다.
- `model` — 입출력 처리 방식으로 `Readiness` 또는 `Overlapped`를 지정합니다.
- `eof` — 0바이트 읽기를 파일 끝으로 처리하려면 `true`를 지정합니다.
- `events` — 워치가 전달한 입출력 이벤트 비트 마스크입니다.

**Library**

`libec2` / `libex2`

**Description**

`begin()`은 열린 디스크립터를 지정한 [모델](ExIoHandle.md#getmodel)로 등록합니다. `pending`이 `true`이면 `Opening` 상태로 시작합니다. 쓰기가 가능해지거나 오류나 연결 종료를 감지하면 `completeOpen()`으로 연결 결과를 확인합니다. [ExSocket](ExSocket.md)은 이 함수들과 `readSome()`, `writeSome()`을 사용해 비차단 연결 결과를 확인하고 `recv()`와 `send()`로 데이터를 주고받습니다.

`packets`가 `true`이면 생성자가 [데이터그램 스트림](#ispacket)을 만듭니다. `readSome()`과 `writeSome()`은 호출마다 데이터그램 하나를 처리합니다. 다음 `readSome()` 호출 전에 데이터그램을 패킷으로 나누어 전달하므로 파생 클래스는 [ExDatagram](ExDatagram.md)의 송신자 주소처럼 데이터그램별 정보를 멤버 하나에 보관하고 읽을 때마다 갱신할 수 있습니다.

내부 저장소를 쓸 때는 `prepareRecords()`로 레코드별 메모리를 준비합니다. 외부 저장소를 쓸 때는 다른 검사를 모두 통과한 뒤 `borrowRecords()`가 목적지 배열과 레코드 수를 받습니다. 배열을 사용할 수 없으면 기존 저장소를 유지하고 `false`를 반환합니다. `rememberRecord()`로 대기 중인 데이터그램의 정보를 슬롯에 복사합니다.

생성자는 `onIo()`를 [입출력 처리 함수](ExIoHandle.md#파생-핸들)로 등록합니다. `onIo()`는 `Overlapped` 핸들이면 `onOverlapped()`를, 그 밖에는 `onReady()`를 호출합니다. `onReady()`는 `EPOLLOUT`에서 대기 중인 데이터를 쓰고 `EPOLLIN`에서 입력 버퍼를 채웁니다. `EPOLLHUP`이나 `EPOLLERR`가 발생하면 남은 입출력을 처리한 뒤 스트림을 닫습니다. Windows에서 `onOverlapped()`는 [ExIoOverlap::wake()](ExIoOverlap.md#wake)로 완료된 작업을 확인하고 감시 중인 읽기·쓰기 중 새로 시작할 수 있는 작업을 `onReady()`에 알립니다. 쓰기 실패는 `Failed`로 알립니다. Linux에서 `onOverlapped()`는 `onReady()`를 호출합니다. Windows의 [ExSerial](ExSerial.md)은 읽기 시간 초과로 0바이트를 받아도 다음 읽기를 시작하도록 `setZeroReadEof(false)`를 호출합니다. 파생 스트림은 `setIoProc()`으로 처리 함수를 교체하고 기존 처리 함수를 호출해 버퍼링을 유지할 수 있습니다.

**Returns**

`begin()`은 성공하면 `true`, 실패하면 `false`를 반환합니다. `completeOpen()`이 `0`을 반환하면 스트림이 `Opened`를, `errno` 오류 코드를 반환하면 `Failed`를 전달합니다. `readSome()`과 `writeSome()`은 처리한 바이트 수를 반환하며 오류가 발생하면 `-EAGAIN`처럼 음수로 바꾼 `errno` 값을 반환합니다. Windows의 `Overlapped` 스트림은 임시 버퍼를 사용하며 작업이 진행 중이면 `-EAGAIN`을 반환합니다. `readSome()`의 반환값 `0`은 바이트 스트림에서는 파일 끝을, 데이터그램 스트림에서는 빈 데이터그램을 뜻합니다. `isPacketEvent()`는 패킷을 전달하는 동안 `true`를 반환합니다. `onIo()`, `onReady()`, `onOverlapped()`는 `Ex_Continue`를 반환합니다.

`prepareRecords()`와 `borrowRecords()`는 저장소를 준비하면 `true`, 실패하면 `false`를 반환합니다. `frontRecord()`는 송신할 첫 번째 레코드의 슬롯 번호를 반환합니다.

**Classification**

입출력. 스트림이 속한 워치의 스레드에서 호출됩니다.

**See also**

[`ExSocket::connect`](ExSocket.md#connect) · [`ExDatagram::receiveFrom`](ExDatagram.md#receivefrom) · [`ExIoEvent`](ExIoHandle.md#exioevent)

## Examples

소켓 쌍의 송신 쪽 출력 한도를 256 KiB로 설정하고 1 MiB를 보냅니다. 큐가 가득 차서 `write()`가 실패하면 `Drained` 이벤트를 기다렸다가 전송을 이어 갑니다. `flushAndClose()`를 호출하면 남은 데이터를 모두 쓴 뒤 송신 쪽 소켓이 닫힙니다. 수신 쪽에서는 파일 끝에 도달하면 `Closed` 이벤트를 받고 총 수신 바이트 수를 출력합니다.

```cpp
#include <extk2.h>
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
        received += stream->skip(stream->available());
        if (event->type == ExIoEvent::Closed) {
            std::printf("received %zu bytes\n", received);
            ExQuitMainLoop();
        }
        return Ex_Continue;
    }
};

int main() {
    ExWatch loop("stream");
    if (!ExModule::init(&loop, "./stream")) return 1;
    if (!loop.init(8, 0)) {
        ExModule::fini();
        return 1;
    }
    loop.enter();
    int result = 1;
    {
        Transfer transfer;
        int fds[2];
        if (transfer.sender.prepareBuffers(64U * 1024U, 256U * 1024U) &&
            transfer.receiver.prepareBuffers(64U * 1024U, 4096U) &&
            socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, fds) == 0 &&
            transfer.sender.adopt(&loop, fds[0]) && transfer.receiver.adopt(&loop, fds[1])) {
            transfer.sender.link(&transfer, &Transfer::onSender);
            transfer.receiver.link(&transfer, &Transfer::onReceiver);
            transfer.pump();
            result = ExMainLoop();
        }
    }
    loop.leave();
    loop.fini();
    ExModule::fini();
    return result;
}
```

`received 1048576 bytes`를 출력합니다. 소켓 쌍에 `ExSocket`을 사용해서, 상대가 닫혀도 `SIGPIPE` 대신 `EPIPE`로 알립니다.

다음은 `libec2`에서 입출력 버퍼를 각각 4 KiB와 8 KiB로 준비하는 독립 예제입니다. Windows에서 파일이나 파이프를 열 수 있도록 `Async`도 함께 둡니다. 준비에 성공하면 `0`을 반환합니다.

```cpp
#include <excu2.h>

int main() {
    ExStream::Storage<4096, 8192> storage;
    auto buffers = storage.buffers();
#ifdef WIN32
    ExStream::Async io;
    buffers.async = &io;
#endif
    ExStream stream;
    return stream.prepareBuffers(buffers) && stream.usesExternalBuffers() ? 0 : 1;
}
```

[이 예제 빌드와 실행](README.md#독립-예제-실행) · [stream.cpp](../../../../libex2/exux/tests/stream.cpp) · [페이지 처음](#exstream-클래스) · [API 색인](README.md)
