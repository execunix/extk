# ExDatagram 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExDatagram.md)

연결 없이 UDP·로컬 데이터그램을 주고받습니다.

[libex2/excu/exsocket.h](../../../../libex2/excu/exsocket.h) · [libex2/excu/exsocket.cpp](../../../../libex2/excu/exsocket.cpp)

콘솔 앱은 `libec2`를 링크하고 다른 EXTK 헤더보다 `<excu2.h>`를 먼저 포함합니다. 아래 `ExMainLoop()` 예제는 `<extk2.h>`와 `libex2`를 사용합니다.

[`open`](#open) · [`setPeer`](#setpeer) · [`sendTo`](#sendto) · [`receiveFrom`](#receivefrom) · [`localAddress`](#localaddress)

`ExDatagram`은 [ExStream](ExStream.md)을 상속하므로 `ExStream`용 코드에서 그대로 사용할 수 있습니다. [write](ExStream.md#write)는 호출마다 `setPeer()`로 정한 상대에게 데이터그램 하나를 보냅니다. 받은 데이터그램은 도착하는 즉시 [framer](ExStream.md#linkframer)가 패킷으로 나누고, 패킷마다 `Readable`로 전달한 뒤 남은 부분은 버립니다. 이벤트 사이에 버퍼에 남는 입력이 없으므로 데이터그램이 아무리 빨리 와도 메모리가 늘지 않습니다. framer가 없는 소켓은 입력을 버리고 assertion 메시지를 출력하며, `ENOMSG`를 담은 [`Dropped`](ExIoHandle.md#exioevent)를 전달합니다. 데이터그램 하나를 패킷 하나로 쓰려면 framer가 `length`를 `available`로 지정하면 됩니다.

## open

데이터그램 소켓을 로컬 주소에 바인드합니다.

**Synopsis**

```cpp
#include <extk2.h>

template <size_t In, size_t Out, size_t Records = DefaultRecordCapacity>
struct Storage {
    std::array<uint8, In> input;
    std::array<uint8, Out> output;
    std::array<size_t, Records> lengths;
    std::array<uint8, (Out < InputCapacity ? Out : InputCapacity)> scratch;
    std::array<ExSockAddr, Records> destinations;
    Buffers buffers() & noexcept;
};

bool open(ExWatch* watch, const ExSockAddr& address);
```

**Arguments**

- `watch` — 이벤트를 전달할 워치입니다. `nullptr`이면 `exWatchLast`를 사용합니다.
- `address` — 로컬 주소입니다. 포트 `0`이면 OS가 빈 포트를 고릅니다. 주소 체계에 따라 IPv4, IPv6, 로컬 데이터그램이 정해집니다.
- `In`, `Out`, `Records` — 입력과 출력의 바이트 수, 대기할 수 있는 데이터그램 수입니다. 세 값은 모두 양수이며 입력은 최대 64 KiB입니다.

**Library**

`libec2` / `libex2`

**Description**

기존 소켓을 닫고 입력 버퍼를 비운 뒤 새 소켓을 지정한 주소에 바인딩합니다. Windows에서 이전에 보낸 데이터그램의 ICMP 오류가 `WSAECONNRESET`으로 돌아오면 소켓을 유지하고 `getError()`에 `ECONNRESET`을 남깁니다.

`open()`은 양방향을 모두 사용합니다. 기본값은 입력 64 KiB, 출력 8 KiB, 데이터그램 64칸입니다. 직접 준비할 때는 소켓마다 별도의 `ExDatagram::Storage<In, Out, Records>`를 먼저 선언하고 [prepareBuffers](ExStream.md#preparebuffers)에 `storage.buffers()`를 넘깁니다. `Buffers`를 직접 구성할 때는 두 원형 버퍼와 길이 배열, 임시 버퍼, 목적지 배열이 필요합니다. Windows 소켓에는 `Async`가 필요 없습니다.

필요한 배열의 총 바이트 수는 `In + Out + min(Out, 65536) + Records * (sizeof(size_t) + sizeof(ExSockAddr))`입니다. 두 타입이 각각 8바이트와 136바이트이면 기본값은 91,136바이트이고, `Storage<4096, 8192, 64>`는 29,696바이트입니다. 정렬을 위한 여백과 소켓 객체, 콜백, OS 버퍼는 별도입니다.

입력 한도보다 긴 데이터그램은 앞부분도 전달하지 않고 전체를 버립니다. 이 경우에도 OS에서 데이터그램을 받았으므로 [유휴 시간](ExIoHandle.md#setwaittimeout)을 다시 셉니다. `Dropped`에 `EMSGSIZE`를 담고, `size`에는 Linux에서 원본 길이, Windows에서 수신 버퍼에 제공한 길이를 넣습니다. 이미 전달 중인 패킷을 작은 사용자 버퍼로 읽는 [receiveFrom](#receivefrom)의 잘림과 구분합니다.

한 번에 최대 64회 수신을 시도한 뒤 나머지는 다음 차례에 처리합니다. 데이터그램 하나에서 여러 패킷을 분리할 수 있으므로 `Readable`의 호출 수는 수신 횟수와 다를 수 있습니다.

**Returns**

성공하면 `true`입니다. 실패하면 `false`를 반환하고 `getError()`에 `errno` 값을 남깁니다.

**Classification**

입출력. 워치의 스레드에서 호출합니다.

**See also**

[`ExDatagram::localAddress`](#localaddress) · [`ExSockAddr::loopback`](ExSockAddr.md#loopback) · [예제](#examples)

## setPeer

`write()`의 목적지를 정합니다.

**Synopsis**

```cpp
#include <extk2.h>

void setPeer(const ExSockAddr& address) noexcept;
const ExSockAddr& getPeer() const noexcept;
const ExSockAddr& getSender() const noexcept;
```

**Arguments**

- `address` — `write()`가 사용할 기본 목적지 주소입니다.

**Library**

`libec2` / `libex2`

**Description**

[ExStream::write](ExStream.md#write)는 호출마다 이 주소로 데이터그램 하나를 보내며, 빈 데이터그램도 보냅니다. 수신할 때는 송신자에 관계없이 모든 데이터그램을 전달합니다. `getSender()`는 전달 중인 데이터그램의 송신자 주소를 반환합니다. 상대 주소를 지정하지 않으면 이미 연결된 소켓을 `adopt()`로 넘긴 경우에만 `write()`가 동작합니다. 그 밖에는 `EDESTADDRREQ`로 실패합니다. 프로토콜이 허용하는 크기를 넘는 데이터그램(`EMSGSIZE`)처럼 OS가 거부한 데이터그램은 버리고 `getError()`에 오류를 남기며, 소켓은 열린 상태로 남습니다. 큐에 있다가 나중에 거부된 데이터그램은 `size`가 데이터그램 크기인 `Dropped`로 알립니다.

송신이 보류되면 `write()`가 호출 당시의 목적지를 레코드에 복사합니다. `setPeer()`로 목적지를 A에서 B로 바꿔도 A로 보내려고 대기열에 넣은 데이터그램은 그대로 A로 전송합니다. 빈 데이터그램도 한 칸을 쓰므로 [pendingRecords](ExStream.md#pending)로 대기 개수를 확인합니다. [sendTo](#sendto)는 대기열과 별개로 즉시 전송을 시도합니다.

기본값을 그대로 사용하고 송신 대기열이 비어 있으면 `write()`는 8 KiB를 초과하고 64 KiB 이하인 데이터그램도 즉시 송신을 시도합니다. OS가 `EAGAIN`을 반환하면 큐에 들어가지 않아 `ENOBUFS`로 실패합니다. `prepareBuffers()` 또는 `setBufferLimits()`로 정한 출력 한도는 즉시 송신에도 적용합니다.

**Returns**

`getPeer()`는 주소를 반환합니다. 정하지 않았으면 유효하지 않은 주소를 반환합니다. `getSender()`는 현재 또는 마지막으로 받은 데이터그램의 보낸 쪽 주소를 반환합니다.

**Classification**

입출력. 소켓이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExStream::write`](ExStream.md#write) · [`ExDatagram::sendTo`](#sendto) · [예제](#examples)

## sendTo

데이터그램 하나를 보냅니다.

**Synopsis**

```cpp
#include <extk2.h>

int64 sendTo(const void* data, size_t size, const ExSockAddr& to);
```

**Arguments**

- `data` — 보낼 데이터그램의 내용입니다.
- `size` — 데이터그램의 바이트 수입니다.
- `to` — 이 데이터그램을 보낼 목적지 주소입니다.

**Library**

`libec2` / `libex2`

**Description**

데이터그램 전체를 즉시 보내지 못하면 전송에 실패합니다. `write()`의 출력 큐를 사용하지 않으므로 송신 버퍼가 가득 차면 `EAGAIN`으로 실패합니다. 앞서 보낸 데이터그램에서 포트에 도달할 수 없다는 등의 ICMP 오류가 발생하면 이후 이벤트를 처리한 뒤 `getError()`에서 확인할 수 있습니다. 소켓은 열린 상태를 유지합니다.

**Returns**

보낸 바이트 수를 반환합니다. 실패하면 `-1`을 반환하고 `getError()`에 `errno` 값을 남깁니다.

**Classification**

입출력. 소켓이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExDatagram::receiveFrom`](#receivefrom)

## receiveFrom

전달 중인 패킷을 꺼냅니다.

**Synopsis**

```cpp
#include <extk2.h>

int64 receiveFrom(void* buffer, size_t size, ExSockAddr* from = nullptr);
```

**Arguments**

- `buffer`, `size` — 받을 곳입니다. 더 긴 패킷은 잘리고 나머지는 버려집니다.
- `from` — null이 아니면 보낸 쪽의 주소를 받습니다.

**Library**

`libec2` / `libex2`

**Description**

수신자가 `Readable`을 받으면 `receiveFrom()`을 호출합니다. 패킷 전체를 읽되, `read()`로 앞부분을 이미 읽었다면 남은 바이트만 꺼냅니다. `buffer`에 들어가지 않는 바이트는 버립니다. 패킷 이벤트 밖에서는 버퍼에 남은 입력이 없습니다. 이 함수는 기다리지 않습니다.

**Returns**

저장한 바이트 수를 반환합니다. 패킷 이벤트 밖이거나 패킷을 이미 꺼냈으면 `getError()`에 `EAGAIN`을, 소켓도 닫혀 있으면 `EBADF`를 남기고 `-1`을 반환합니다.

**Classification**

입출력. 소켓이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExDatagram::sendTo`](#sendto) · [`ExIoEvent`](ExIoHandle.md#exioevent) · [예제](#examples)

## localAddress

소켓이 바인드된 주소를 반환합니다.

**Synopsis**

```cpp
#include <extk2.h>

ExSockAddr localAddress() const;
```

**Library**

`libec2` / `libex2`

**Description**

포트 `0`으로 `open()`을 호출했다면 OS가 고른 포트가 들어 있습니다.

**Returns**

주소를 반환합니다. 닫힌 소켓은 유효하지 않은 주소를 반환합니다.

**Classification**

입출력. 소켓이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExSockAddr::getPort`](ExSockAddr.md#getport)

## Examples

루프백 소켓 두 개가 데이터그램 하나를 주고받고, 보낸 쪽의 주소를 출력합니다.

```cpp
#include <extk2.h>
#include <cstdio>

// 루프백 소켓 두 개가 UDP 데이터그램 하나를 주고받습니다.
struct Listener {
    // 데이터그램 하나가 패킷 하나입니다.
    uint32 onFrame(ExDatagram*, ExIoPacket* packet) {
        packet->length = packet->available;
        return Ex_Continue;
    }
    uint32 onDatagram(ExDatagram* socket, ExIoEvent* event) {
        if (event->type != ExIoEvent::Readable) return Ex_Continue;
        char buffer[64];
        ExSockAddr from;
        const int64 n = socket->receiveFrom(buffer, sizeof(buffer), &from);
        if (n >= 0) {
            std::printf("%.*s from %s\n", static_cast<int>(n), buffer, from.toString().c_str());
            ExQuitMainLoop();
        }
        return Ex_Continue;
    }
};

int main() {
    ExWatch loop("datagram");
    if (!ExModule::init(&loop, "./datagram")) return 1;
    if (!loop.init(8, 0)) {
        ExModule::fini();
        return 1;
    }
    loop.enter();
    int result = 1;
    {
        Listener listener;
        ExDatagram::Storage<4096, 8192, 64> tx, rx;
        ExDatagram sender, receiver;
        if (sender.prepareBuffers(tx.buffers()) &&
            receiver.prepareBuffers(rx.buffers()) &&
            sender.open(&loop, ExSockAddr::loopback(0)) &&
            receiver.open(&loop, ExSockAddr::loopback(0)) &&
            receiver.linkFramerDirect(&listener, &Listener::onFrame) &&
            receiver.linkDirect(&listener, &Listener::onDatagram)) {
            if (sender.sendTo("status?", 7U, receiver.localAddress()) == 7) {
                result = ExMainLoop();
            }
        }
        receiver.unlinkFramer();
        receiver.unlinkReceiver();
    }
    loop.leave();
    loop.fini();
    ExModule::fini();
    return result;
}
```

`status? from 127.0.0.1:` 뒤에 보낸 쪽의 포트를 출력합니다.

저장소와 수신자는 두 소켓보다 먼저 만들고 소켓을 소멸시킨 뒤에 해제합니다. `linkFramerDirect()`와 `linkDirect()`는 수명을 검사하지 않으므로 수신자를 해제하기 전에 연결을 끊습니다. 주소를 표시하는 `toString()`은 문자열을 할당할 수 있습니다.

아래 framer와 수신자는 `ExStream*`을 받으므로 `ExSerial`이나 `ExSocket`에도 그대로 쓸 수 있습니다.

이 예제의 `link()`와 `linkFramer()`는 관리형 연결을 만들고 `readAll()`은 문자열을 반환합니다. 이 과정에서 동적 할당이 발생할 수 있습니다.

```cpp
#include <extk2.h>
#include <cstdio>
#include <string>

// 모든 ExStream에 쓸 수 있습니다. 같은 콜백이 ExSerial이나 ExSocket도 처리합니다.
struct Console {
    ExLife life;
    int lines = 0;
    ExWeakLife lifetime() const { return life.weak(); }

    // 패킷은 한 줄이며, 데이터그램 하나에 여러 줄이 들어갈 수 있습니다.
    uint32 onFrame(ExStream* stream, ExIoPacket* packet) {
        char c = 0;
        for (size_t i = 0; stream->peek(&c, 1U, i) == 1U; ++i) {
            if (c == '\n') {
                packet->length = i + 1U;
                break;
            }
        }
        return Ex_Continue;
    }
    uint32 onStream(ExStream* stream, ExIoEvent* event) {
        if (event->type == ExIoEvent::Readable) {
            std::string line = stream->readAll();
            line.pop_back();
            std::printf("got: %s\n", line.c_str());
            if (++lines == 2) {
                ExQuitMainLoop();
            }
        }
        return Ex_Continue;
    }
};

// write() 한 번이 데이터그램 하나입니다.
void send(ExStream& stream, const char* text) {
    if (!stream.write(text)) {
        std::printf("write failed: errno %d\n", stream.getError());
    }
}

int main() {
    ExWatch loop("datagram");
    if (!ExModule::init(&loop, "./datagram")) return 1;
    if (!loop.init(8, 0)) {
        ExModule::fini();
        return 1;
    }
    loop.enter();
    int result = 1;
    {
        ExDatagram sender, receiver;
        Console console;
        if (sender.open(&loop, ExSockAddr::loopback(0)) &&
            receiver.open(&loop, ExSockAddr::loopback(0))) {
            sender.setPeer(receiver.localAddress());
            receiver.linkFramer(&console, &Console::onFrame);
            receiver.link(&console, &Console::onStream);
            send(sender, "hello\nworld\n");
            result = ExMainLoop();
        }
    }
    loop.leave();
    loop.fini();
    ExModule::fini();
    return result;
}
```

`got: hello`와 `got: world`를 출력합니다. 데이터그램 하나에 패킷 두 개가 들어 있습니다.

[이 예제 빌드와 실행](README.md#독립-예제-실행) · [stream.cpp](../../../../libex2/exux/tests/stream.cpp) · [페이지 처음](#exdatagram-클래스) · [API 색인](README.md)
