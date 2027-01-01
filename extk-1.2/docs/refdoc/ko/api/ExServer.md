# ExServer 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExServer.md)

TCP 주소나 로컬 소켓 주소에서 연결을 기다립니다. 새 연결을 수락하면 `ExSocket`으로 데이터를 주고받습니다.

[libex2/excu/exsocket.h](../../../../libex2/excu/exsocket.h) · [libex2/excu/exsocket.cpp](../../../../libex2/excu/exsocket.cpp)

[`listen`](#listen) · [`accept`](#accept) · [`localAddress`](#localaddress)

`ExServer`는 [ExIoHandle](ExIoHandle.md)을 상속합니다. 수신자는 대기 중인 연결마다 `Readable`을, 대기 소켓이 실패하면 `Failed`를 받습니다.

## listen

대기 소켓을 주소에 바인드합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool listen(ExWatch* watch, const ExSockAddr& address, int32 backlog = 16);
```

**Arguments**

- `watch` — 이벤트를 전달할 워치입니다. `nullptr`이면 `exWatchLast`를 사용합니다.
- `address` — 연결을 기다릴 주소입니다. 포트 `0`이면 OS가 빈 포트를 고릅니다.
- `backlog` — `accept()` 전에 OS가 대기시킬 연결의 수입니다.

**Library**

`libec2` / `libex2`

**Description**

서버가 열려 있으면 먼저 닫습니다. Linux에서는 TCP 주소에 `SO_REUSEADDR`를 지정해 서버를 다시 시작해도 바로 바인드할 수 있게 합니다. Windows에서는 다른 소켓이 포트를 가져갈 수 있게 되므로 지정하지 않습니다. 로컬 주소는 남아 있는 소켓 파일을 먼저 지워야 합니다. 이 함수는 파일을 삭제하지 않습니다. 서버는 `onAccept()`를 [입출력 프로시저](ExIoHandle.md#파생-핸들)로 설치하며, 이 프로시저가 대기 중인 연결마다 `Readable`을 전달합니다.

**Returns**

성공하면 `true`입니다. 실패하면 `false`를 반환하고 `getError()`에 `EADDRINUSE` 같은 `errno` 값을 남깁니다.

**Classification**

입출력. 워치의 스레드에서 호출합니다.

**See also**

[`ExServer::accept`](#accept) · [`ExSockAddr::anyIPv4`](ExSockAddr.md#anyipv4) · [예제](#examples)

## accept

대기 중인 연결 하나를 소켓에 넘깁니다.

**Synopsis**

```cpp
#include <extk2.h>

bool accept(ExSocket& socket, ExWatch* watch = nullptr);
```

**Arguments**

- `socket` — 연결을 받을 소켓입니다. 열려 있으면 먼저 닫습니다.
- `watch` — 새 소켓의 워치입니다. `nullptr`이면 서버의 워치를 사용합니다.

**Library**

`libec2` / `libex2`

**Description**

`Readable` 이벤트를 받은 콜백에서 호출합니다. `accept()`가 성공하면 소켓은 이미 열려 있어 `Opened` 이벤트가 발생하지 않습니다. 첫 데이터를 놓치지 않도록 소켓에 수신자를 바로 연결해주세요. 콜백이 연결을 수락하지 않고 반환하면 서버가 대신 수락한 뒤 닫습니다. 대기 중인 연결이 워치를 계속 깨우지 않도록 하기 위해서입니다.

**Returns**

성공하면 `true`입니다. 대기 중인 연결이 없으면 `EAGAIN`, 그 밖에는 실패한 `errno` 값과 함께 `false`를 반환합니다. 오류는 서버의 `getError()`로 확인합니다.

**Classification**

입출력. 서버가 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExSocket`](ExSocket.md) · [`ExIoHandle::link`](ExIoHandle.md#link) · [예제](#examples)

## localAddress

서버가 연결을 기다리는 주소를 반환합니다.

**Synopsis**

```cpp
#include <extk2.h>

ExSockAddr localAddress() const;
```

**Library**

`libec2` / `libex2`

**Description**

포트 `0`으로 `listen()`을 호출했다면 OS가 고른 포트가 들어 있습니다.

**Returns**

주소를 반환합니다. 닫힌 서버는 유효하지 않은 주소를 반환합니다.

**Classification**

입출력. 서버가 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExSockAddr::getPort`](ExSockAddr.md#getport)

## Examples

클라이언트마다 인사말을 보내고, 다 보낸 뒤 연결을 닫습니다. 서버는 받은 소켓을 벡터에 보관하고, `flushAndClose()`가 출력을 다 쓴 소켓을 닫습니다.

```cpp
#include <extk2.h>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

// 클라이언트마다 인사말을 보내고, 다 보내면 연결을 닫습니다.
struct Greeter {
    ExLife life;
    ExServer server;
    std::vector<std::unique_ptr<ExSocket>> clients;
    ExWeakLife lifetime() const { return life.weak(); }

    uint32 onServer(ExServer* source, ExIoEvent*) {
        auto client = std::make_unique<ExSocket>();
        if (source->accept(*client)) {
            client->write("hello " + client->peerAddress().toString() + "\n");
            client->flushAndClose();
            clients.push_back(std::move(client));
        }
        return Ex_Continue;
    }
};

struct Visitor {
    ExLife life;
    ExSocket socket;
    std::string text;
    ExWeakLife lifetime() const { return life.weak(); }

    uint32 onSocket(ExStream* stream, ExIoEvent* event) {
        text += stream->readAll();
        if (event->type == ExIoEvent::Closed || event->type == ExIoEvent::Failed) {
            std::printf("%s", text.c_str());
            ExQuitMainLoop();
        }
        return Ex_Continue;
    }
};

int main() {
    ExWatch loop("server");
    if (!ExModule::init(&loop, "./server")) return 1;
    if (!loop.init(8, 0)) {
        ExModule::fini();
        return 1;
    }
    loop.enter();
    int result = 1;
    {
        Greeter greeter;
        Visitor visitor;
        if (greeter.server.listen(&loop, ExSockAddr::loopback(0))) {
            greeter.server.link(&greeter, &Greeter::onServer);
            visitor.socket.link(&visitor, &Visitor::onSocket);
            if (visitor.socket.connect(&loop, greeter.server.localAddress())) {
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

`hello 127.0.0.1:` 뒤에 클라이언트 포트를 출력합니다. 오래 실행하는 서버라면 소켓마다 수신자를 연결해, 닫힌 소켓을 벡터에서 제거해야 합니다.

[이 예제 빌드와 실행](README.md#독립-예제-실행) · [stream.cpp](../../../../libex2/exux/tests/stream.cpp) · [페이지 처음](#exserver-클래스) · [API 색인](README.md)
