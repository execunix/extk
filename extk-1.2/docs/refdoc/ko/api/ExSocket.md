# ExSocket 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExSocket.md)

비차단 TCP 소켓이나 로컬 스트림 소켓을 연결합니다. 연결한 뒤에는 `ExStream`의 읽기와 쓰기 함수로 데이터를 주고받습니다.

[libex2/excu/exsocket.h](../../../../libex2/excu/exsocket.h) · [libex2/excu/exsocket.cpp](../../../../libex2/excu/exsocket.cpp)

콘솔 앱은 `libec2`를 링크하고 다른 EXTK 헤더보다 `<excu2.h>`를 먼저 포함합니다. 아래 `ExMainLoop()` 예제는 `<extk2.h>`와 `libex2`를 사용합니다.

[`connect`](#connect) · [`adopt`](#adopt) · [`localAddress`](#localaddress) · [`peerAddress`](#peeraddress) · [`setNoDelay`](#setnodelay) · [`setKeepAlive`](#setkeepalive)

`ExSocket`은 [ExStream](ExStream.md)을 상속합니다. 읽기, 쓰기, 닫기는 그 클래스의 함수를 사용합니다. [ExServer::accept](ExServer.md#accept)로 받은 소켓은 이미 열려 있습니다. 쓰기에 `MSG_NOSIGNAL`을 사용하므로 상대가 닫혀도 `SIGPIPE` 대신 `EPIPE`로 알립니다.

## connect

주소로 연결을 시작합니다.

**Synopsis**

```cpp
#include <extk2.h>

static constexpr size_t DefaultSocketOutputCapacity = 256U * 1024U;

bool connect(ExWatch* watch, const ExSockAddr& address);
```

**Arguments**

- `watch` — 이벤트를 전달할 워치입니다. `nullptr`이면 `exWatchLast`를 사용합니다.
- `address` — 서버의 IPv4, IPv6, 로컬 주소입니다.

**Library**

`libec2` / `libex2`

**Description**

기존 소켓이 열려 있으면 닫고 비차단 연결을 시작합니다. 소켓은 `Opening` 상태가 됩니다. 연결이 즉시 완료돼도 워치는 나중에 `Opened`를 전달합니다. 진행 중인 연결이 실패하면 `Failed`와 함께 `ECONNREFUSED`, [`EX_TIMEDOUT`](ExIoHandle.md#exioevent) 같은 오류 코드를 전달합니다. `Opened` 전에 쓴 데이터는 큐에 넣었다가 연결이 열리면 보냅니다. 대기 시간을 제한하려면 [ExTimer](ExTimer.md)를 시작하고 만료되면 `close()`를 호출합니다. Windows에서는 연결을 시작하기 전에 감시할 이벤트를 지정하고 `FD_CONNECT`로 연결 결과를 확인합니다.

기본 입력은 64 KiB, 출력은 256 KiB이며 두 원형 버퍼를 합쳐 320 KiB를 한 번에 할당합니다. 용량을 바꾸려면 `connect()`, [adopt](#adopt) 또는 [ExServer::accept](ExServer.md#accept) 전에 양방향을 모두 [prepareBuffers](ExStream.md#preparebuffers)로 준비합니다. 소유자가 제공한 `ExStream::Storage<In, Out>`를 쓰면 소켓마다 독립된 버퍼를 두고 소켓이 소멸할 때까지 유지합니다. Windows 소켓에는 `Async`가 필요 없습니다.

Windows에서 `connect()`가 만드는 소켓에는 `WSA_FLAG_OVERLAPPED`와 `WSA_FLAG_NO_HANDLE_INHERIT`를 함께 지정합니다. 소켓은 계속 `WSAEventSelect()`를 쓰는 [Readiness 방식](ExIoHandle.md#getmodel)으로 감시합니다. `FD_CONNECT`로 연결이 끝난 뒤 감시 항목을 바꾸면 선택한 읽기와 쓰기를 한 번씩 다시 시도합니다.

**Returns**

연결 시도를 시작하면 `true`를 반환합니다. 주소가 유효하지 않거나 운영체제가 즉시 연결을 거부하면 `false`를 반환합니다. 이때는 `Failed` 이벤트가 발생하지 않으므로 `getError()`로 `errno` 값을 확인하면 됩니다.

**Classification**

입출력. 워치의 스레드에서 호출합니다.

**See also**

[`ExStream::getState`](ExStream.md#getstate) · [`ExIoEvent`](ExIoHandle.md#exioevent) · [`ExSockAddr::parse`](ExSockAddr.md#parse) · [예제](#examples)

## adopt

연결된 소켓을 소유합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool adopt(ExWatch* watch, ExIoFd socket);
```

**Arguments**

- `watch` — 이벤트를 전달할 워치입니다. `nullptr`이면 `exWatchLast`를 사용합니다.
- `socket` — `socketpair()`의 한쪽 끝처럼 연결된 스트림 소켓입니다. Windows에서는 `ExIoFd`로 변환한 `SOCKET`입니다.

**Library**

`libec2` / `libex2`

**Description**

기존 소켓이 열려 있으면 닫고 `socket`을 `Open` 상태의 스트림으로 등록합니다. `Opened` 이벤트는 따로 보내지 않습니다. 스트림이 소켓을 소유하며 등록에 실패해도 소켓을 닫습니다. [ExServer::accept](ExServer.md#accept)가 이 함수를 사용합니다. 이 함수는 Windows에서 비동기 입출력용 파일·파이프 핸들을 받는 [ExStream::adopt](ExStream.md#adopt)를 가립니다. Windows에서는 `WSAEventSelect()`로 [`Readiness` 모델](ExIoHandle.md#getmodel)을 사용하며, 이 호출이 소켓을 비차단 모드로 바꿉니다.

**Returns**

성공하면 `true`입니다. 실패하면 `false`를 반환하고 `getError()`에 `errno` 값을 남깁니다.

**Classification**

입출력. 워치의 스레드에서 호출합니다.

**See also**

[`ExServer::accept`](ExServer.md#accept) · [`ExSocket::connect`](#connect)

## localAddress

소켓의 로컬 주소를 반환합니다.

**Synopsis**

```cpp
#include <extk2.h>

ExSockAddr localAddress() const;
```

**Library**

`libec2` / `libex2`

**Description**

연결을 시작한 뒤에는 OS가 고른 포트가 들어 있습니다.

**Returns**

주소를 반환합니다. 닫힌 소켓은 유효하지 않은 주소를 반환합니다.

**Classification**

입출력. 소켓이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExSocket::peerAddress`](#peeraddress)

## peerAddress

연결된 상대의 주소를 반환합니다.

**Synopsis**

```cpp
#include <extk2.h>

ExSockAddr peerAddress() const;
```

**Library**

`libec2` / `libex2`

**Description**

`Opened` 뒤부터 유효합니다. `ExServer::accept()`로 받은 소켓은 바로 사용할 수 있습니다.

**Returns**

주소를 반환합니다. 연결되지 않은 소켓은 유효하지 않은 주소를 반환합니다.

**Classification**

입출력. 소켓이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExSockAddr::toString`](ExSockAddr.md#tostring) · [예제](#examples)

## setNoDelay

TCP 소켓의 Nagle 알고리즘을 끕니다.

**Synopsis**

```cpp
#include <extk2.h>

bool setNoDelay(bool enable);
```

**Arguments**

- `enable` — `TCP_NODELAY` 옵션을 켜려면 `true`, 끄려면 `false`를 지정합니다.

**Library**

`libec2` / `libex2`

**Description**

`enable`을 지정하면 작은 쓰기를 모으지 않고 바로 보냅니다. 짧은 메시지로 요청과 응답을 주고받는 프로토콜에 사용합니다.

**Returns**

성공하면 `true`입니다. 닫힌 소켓은 `EBADF`, 그 밖에는 로컬 소켓처럼 OS가 거부한 오류와 함께 `false`를 반환합니다.

**Classification**

입출력. 소켓이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExSocket::setKeepAlive`](#setkeepalive)

## setKeepAlive

유휴 연결에 TCP keepalive 확인 패킷을 보냅니다.

**Synopsis**

```cpp
#include <extk2.h>

bool setKeepAlive(bool enable);
```

**Arguments**

- `enable` — `SO_KEEPALIVE` 옵션을 켜려면 `true`, 끄려면 `false`를 지정합니다.

**Library**

`libec2` / `libex2`

**Description**

연결을 닫지 않고 사라진 상대를 시스템의 keepalive 제한 시간이 지난 뒤 `Failed`로 알립니다.

**Returns**

성공하면 `true`입니다. 닫힌 소켓은 `EBADF`, 그 밖에는 OS의 오류와 함께 `false`를 반환합니다.

**Classification**

입출력. 소켓이 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExSocket::setNoDelay`](#setnodelay)

## Examples

같은 워치에서 루프백 에코 서버와 클라이언트를 실행합니다. 클라이언트는 연결이 열리기 전에 `ping`을 쓰고, 데이터는 `Opened` 뒤에 전송됩니다.

각 소켓에 입출력 버퍼를 4 KiB씩 제공합니다. 이 예제의 `link()`, `readAll()`, `toString()`은 동적 할당을 할 수 있습니다.

```cpp
#include <extk2.h>
#include <cstdio>

// 루프백 에코 서버에 연결하고 응답을 출력합니다.
struct Echo {
    ExLife life;
    ExServer server;
    ExStream::Storage<4096, 4096> peerStorage, clientStorage;
    ExSocket peer, client;
    ExWeakLife lifetime() const { return life.weak(); }

    uint32 onServer(ExServer* source, ExIoEvent*) {
        if (source->accept(peer)) {
            peer.link(this, &Echo::onPeer);
        }
        return Ex_Continue;
    }
    uint32 onPeer(ExStream* stream, ExIoEvent* event) {
        if (event->type == ExIoEvent::Readable) {
            stream->write(stream->readAll()); // 받은 데이터를 돌려보냅니다.
        }
        return Ex_Continue;
    }
    uint32 onClient(ExStream* stream, ExIoEvent* event) {
        switch (event->type) {
        case ExIoEvent::Opened:
            std::printf("connected to %s\n", client.peerAddress().toString().c_str());
            break;
        case ExIoEvent::Readable:
            std::printf("reply: %s\n", stream->readAll().c_str());
            ExQuitMainLoop();
            break;
        case ExIoEvent::Failed:
            std::printf("failed: errno %d\n", event->error);
            ExQuitMainLoop();
            break;
        }
        return Ex_Continue;
    }
};

int main() {
    ExWatch loop("socket");
    if (!ExModule::init(&loop, "./socket")) return 1;
    if (!loop.init(8, 0)) {
        ExModule::fini();
        return 1;
    }
    loop.enter();
    int result = 1;
    {
        Echo echo;
        if (echo.peer.prepareBuffers(echo.peerStorage.buffers()) &&
            echo.client.prepareBuffers(echo.clientStorage.buffers()) &&
            echo.server.listen(&loop, ExSockAddr::loopback(0))) {
            echo.server.link(&echo, &Echo::onServer);
            echo.client.link(&echo, &Echo::onClient);
            if (echo.client.connect(&loop, echo.server.localAddress())) {
                echo.client.write("ping"); // Opened까지 큐에 넣습니다.
                result = ExMainLoop();
            }
        }
    }
    loop.leave();
    loop.fini();
    ExModule::fini();
    return result;
}
```

`connected to 127.0.0.1:` 뒤에 서버 포트를, 이어서 `reply: ping`을 출력합니다. 다른 호스트에 연결하려면 서버 대신 [ExSockAddr::parse](ExSockAddr.md#parse)로 만든 주소를 사용하면 됩니다.

[이 예제 빌드와 실행](README.md#독립-예제-실행) · [stream.cpp](../../../../libex2/exux/tests/stream.cpp) · [페이지 처음](#exsocket-클래스) · [API 색인](README.md)
