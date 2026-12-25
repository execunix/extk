# ExDatagram API

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExDatagram.md)

연결 없이 UDP·로컬 데이터그램을 주고받습니다.

[libex2/exsocket.h](../../../../libex2/exsocket.h) · [libex2/exsocket.cpp](../../../../libex2/exsocket.cpp)

[`open`](#open) · [`setPeer`](#setpeer) · [`sendTo`](#sendto) · [`receiveFrom`](#receivefrom) · [`localAddress`](#localaddress)

`ExDatagram`은 [ExStream](ExStream.md)을 상속하므로 `ExStream`용 코드에서 그대로 사용할 수 있습니다. [write](ExStream.md#write)는 호출마다 `setPeer()`로 정한 상대에게 데이터그램 하나를 보냅니다. 받은 데이터그램은 도착하는 즉시 [framer](ExStream.md#linkframer)가 패킷으로 나누고, 패킷마다 `Readable`로 전달한 뒤 남은 부분은 버립니다. 이벤트 사이에 버퍼에 남는 입력이 없으므로 데이터그램이 아무리 빨리 와도 메모리가 늘지 않습니다. framer가 없는 소켓은 입력을 버리고 assertion 메시지를 출력하며, `ENOMSG`를 담은 [`Dropped`](ExIoHandle.md#exioevent)를 전달합니다. 데이터그램 하나를 패킷 하나로 쓰려면 framer가 `length`를 `available`로 지정하면 됩니다.

## open

데이터그램 소켓을 로컬 주소에 바인드합니다.

**Synopsis**

```cpp
#include <ex.h>

bool open(ExWatch* watch, const ExSockAddr& address);
```

**Arguments**

- `watch` — 이벤트를 전달할 워치입니다. `nullptr`이면 `exWatchLast`를 사용합니다.
- `address` — 로컬 주소입니다. 포트 `0`이면 OS가 빈 포트를 고릅니다. 주소 체계에 따라 IPv4, IPv6, 로컬 데이터그램이 정해집니다.

**Library**

`libex2`

**Description**

소켓이 열려 있으면 닫고 새 소켓을 만들어 바인드합니다. 이전에 버퍼에 받은 입력은 버립니다. Windows에서도 버퍼보다 긴 데이터그램은 Linux처럼 잘리며, 앞서 보낸 데이터그램의 ICMP 오류로 생긴 `WSAECONNRESET`은 소켓을 닫지 않고 `getError()`로 알립니다.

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
#include <ex.h>

void setPeer(const ExSockAddr& address) noexcept;
const ExSockAddr& getPeer() const noexcept;
const ExSockAddr& getSender() const noexcept;
```

**Library**

`libex2`

**Description**

[ExStream::write](ExStream.md#write)는 호출마다 이 주소로 데이터그램 하나를 보내며, 빈 데이터그램도 보냅니다. 받는 쪽은 거르지 않으므로 어느 상대가 보낸 데이터그램이든 전달하며, `getSender()`는 전달 중인 데이터그램의 보낸 쪽 주소를 반환합니다. 상대를 정하지 않으면 이미 연결된 소켓을 `adopt()`한 경우에만 `write()`가 동작하고, 그 밖에는 `EDESTADDRREQ`로 실패합니다. 프로토콜이 허용하는 크기를 넘는 데이터그램(`EMSGSIZE`)처럼 OS가 거부한 데이터그램은 버리고 `getError()`에 오류를 남기며, 소켓은 열린 상태로 남습니다. 큐에 있다가 나중에 거부된 데이터그램은 `size`가 데이터그램 크기인 `Dropped`로 알립니다.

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
#include <ex.h>

int64 sendTo(const void* data, size_t size, const ExSockAddr& to);
```

**Library**

`libex2`

**Description**

데이터그램은 바로 보내거나 보내지 않으며, `write()`의 출력 큐를 거치지 않습니다. 송신 버퍼가 가득 차면 `EAGAIN`으로 실패합니다. 도달할 수 없는 포트처럼 앞서 보낸 데이터그램 때문에 생긴 ICMP 오류는 이후 이벤트 뒤에 `getError()`에 나타날 수 있으며, 소켓은 열린 상태로 남습니다.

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
#include <ex.h>

int64 receiveFrom(void* buffer, size_t size, ExSockAddr* from = nullptr);
```

**Arguments**

- `buffer`, `size` — 받을 곳입니다. 더 긴 패킷은 잘리고 나머지는 버려집니다.
- `from` — null이 아니면 보낸 쪽의 주소를 받습니다.

**Library**

`libex2`

**Description**

`Readable`을 받은 수신자 안에서 호출합니다. 패킷 전체를, `read()`가 앞부분을 이미 가져갔다면 나머지를 꺼내며, `buffer`에 들어가지 않는 부분은 버립니다. 패킷 이벤트 밖에서는 버퍼에 남은 입력이 없습니다. 이 함수는 기다리지 않습니다.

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
#include <ex.h>

ExSockAddr localAddress() const;
```

**Library**

`libex2`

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
#include <ex.h>
#include <cstdio>

// 루프백 소켓 두 개가 UDP 데이터그램 하나를 주고받습니다.
struct Listener {
    ExLife life;
    ExWeakLife lifetime() const { return life.weak(); }

    // 데이터그램 하나가 패킷 하나입니다.
    uint32 onFrame(ExDatagram*, ExIoPacket* packet) {
        packet->length = packet->available;
        return Ex_Continue;
    }
    uint32 onDatagram(ExDatagram* socket, ExIoEvent*) {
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
    ExInitProcess(&loop, "./datagram");
    if (!loop.init(8, 0)) {
        ExFiniProcess();
        return 1;
    }
    loop.enter();
    int result = 1;
    {
        ExDatagram sender, receiver;
        Listener listener;
        if (sender.open(&loop, ExSockAddr::loopback(0)) &&
            receiver.open(&loop, ExSockAddr::loopback(0))) {
            receiver.linkFramer(&listener, &Listener::onFrame);
            receiver.link(&listener, &Listener::onDatagram);
            if (sender.sendTo("status?", 7U, receiver.localAddress()) == 7) {
                result = ExMainLoop();
            }
        }
    }
    loop.leave();
    loop.fini();
    ExFiniProcess();
    return result;
}
```

`status? from 127.0.0.1:` 뒤에 보낸 쪽의 포트를 출력합니다.

아래 framer와 수신자는 `ExStream*`을 받으므로 `ExSerial`이나 `ExSocket`에도 그대로 쓸 수 있습니다.

```cpp
#include <ex.h>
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
    ExInitProcess(&loop, "./datagram");
    if (!loop.init(8, 0)) {
        ExFiniProcess();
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
    ExFiniProcess();
    return result;
}
```

`got: hello`와 `got: world`를 출력합니다. 데이터그램 하나에 패킷 두 개가 들어 있습니다.

[이 예제 빌드와 실행](README.md#독립-예제-실행) · [stream.cpp](../../../../libextk/tests/stream.cpp) · [페이지 처음](#exdatagram-api) · [API 색인](README.md)
