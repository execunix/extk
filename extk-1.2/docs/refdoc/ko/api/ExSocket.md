# ExSocket API

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExSocket.md)

non-blocking TCP·로컬 스트림 소켓으로 연결하고 `ExStream`처럼 데이터를 주고받습니다.

[libex2/exsocket.h](../../../../libex2/exsocket.h) · [libex2/exsocket.cpp](../../../../libex2/exsocket.cpp)

[`connect`](#connect) · [`adopt`](#adopt) · [`localAddress`](#localaddress) · [`peerAddress`](#peeraddress) · [`setNoDelay`](#setnodelay) · [`setKeepAlive`](#setkeepalive)

`ExSocket`은 [ExStream](ExStream.md)을 상속합니다. 읽기, 쓰기, 닫기는 그 클래스의 함수를 사용합니다. [ExServer::accept](ExServer.md#accept)로 받은 소켓은 이미 열려 있습니다. 쓰기에 `MSG_NOSIGNAL`을 사용하므로 상대가 닫혀도 `SIGPIPE` 대신 `EPIPE`로 알립니다.

## connect

주소로 연결을 시작합니다.

**Synopsis**

```cpp
#include <ex.h>

bool connect(ExWatch* watch, const ExSockAddr& address);
```

**Arguments**

- `watch` — 이벤트를 전달할 워치입니다. `nullptr`이면 `exWatchLast`를 사용합니다.
- `address` — 서버의 IPv4, IPv6, 로컬 주소입니다.

**Library**

`libex2`

**Description**

소켓이 열려 있으면 닫고 non-blocking 연결을 시작합니다. 소켓은 `Opening` 상태가 되고, 결과는 나중에 `Opened`나 `ECONNREFUSED`, `ETIMEDOUT` 같은 오류를 담은 `Failed`로 전달됩니다. 바로 완료된 연결도 이 호출 안이 아니라 워치에서 `Opened`를 전달합니다. `Opened` 전에 쓴 데이터는 큐에 넣었다가 그 뒤에 보냅니다. 대기 시간을 제한하려면 [ExTimer](ExTimer.md)를 시작하고 만료되면 `close()`를 호출합니다. Windows에서는 연결하기 전에 이벤트를 선택하며, `FD_CONNECT`로 연결이 완료됩니다.

**Returns**

연결을 시작하면 `true`입니다. 주소가 유효하지 않거나 OS가 연결을 바로 거부하면 `false`를 반환하고 `getError()`에 `errno` 값을 남깁니다.

**Classification**

입출력. 워치의 스레드에서 호출합니다.

**See also**

[`ExStream::getState`](ExStream.md#getstate) · [`ExIoEvent`](ExIoHandle.md#exioevent) · [`ExSockAddr::parse`](ExSockAddr.md#parse) · [예제](#examples)

## adopt

연결된 소켓을 소유합니다.

**Synopsis**

```cpp
#include <ex.h>

bool adopt(ExWatch* watch, ExIoFd socket);
```

**Arguments**

- `watch` — 이벤트를 전달할 워치입니다. `nullptr`이면 `exWatchLast`를 사용합니다.
- `socket` — `socketpair()`의 한쪽 끝처럼 연결된 스트림 소켓입니다. Windows에서는 `ExIoFd`로 변환한 `SOCKET`입니다.

**Library**

`libex2`

**Description**

소켓이 열려 있으면 닫고 `socket`을 `Open` 상태의 스트림으로 등록합니다. 뒤따르는 `Opened` 이벤트는 없습니다. 이후 스트림이 소켓을 소유하며 실패해도 닫습니다. [ExServer::accept](ExServer.md#accept)가 이 함수를 사용합니다. 이 함수는 Windows에서 overlapped 파일·파이프 핸들을 받는 [ExStream::adopt](ExStream.md#adopt)를 가립니다. Windows에서는 `WSAEventSelect()`를 통해 [`Readiness` 모델](ExIoHandle.md#getmodel)을 사용하며, 이 호출이 소켓을 non-blocking으로 바꿉니다.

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
#include <ex.h>

ExSockAddr localAddress() const;
```

**Library**

`libex2`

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
#include <ex.h>

ExSockAddr peerAddress() const;
```

**Library**

`libex2`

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
#include <ex.h>

bool setNoDelay(bool enable);
```

**Library**

`libex2`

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
#include <ex.h>

bool setKeepAlive(bool enable);
```

**Library**

`libex2`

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

```cpp
#include <ex.h>
#include <cstdio>

// 루프백 에코 서버에 연결하고 응답을 출력합니다.
struct Echo {
    ExLife life;
    ExServer server;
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
    ExInitProcess(&loop, "./socket");
    if (!loop.init(8, 0)) {
        ExFiniProcess();
        return 1;
    }
    loop.enter();
    int result = 1;
    {
        Echo echo;
        if (echo.server.listen(&loop, ExSockAddr::loopback(0))) {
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
    ExFiniProcess();
    return result;
}
```

`connected to 127.0.0.1:` 뒤에 서버 포트를, 이어서 `reply: ping`을 출력합니다. 다른 호스트에 연결하려면 서버 대신 [ExSockAddr::parse](ExSockAddr.md#parse)로 만든 주소를 사용하면 됩니다.

[이 예제 빌드와 실행](README.md#독립-예제-실행) · [stream.cpp](../../../../libextk/tests/stream.cpp) · [페이지 처음](#exsocket-api) · [API 색인](README.md)
