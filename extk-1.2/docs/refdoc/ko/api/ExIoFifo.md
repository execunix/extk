# ExIoFifo 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExIoFifo.md)

Linux에서는 POSIX FIFO로, Windows에서는 명명된 파이프로 두 프로세스를 연결합니다.

[libex2/excu/exstream.h](../../../../libex2/excu/exstream.h) · [libex2/excu/exstream.cpp](../../../../libex2/excu/exstream.cpp)

콘솔 앱은 `libec2`를 링크하고 다른 EXTK 헤더보다 `<excu2.h>`를 먼저 포함합니다. 아래 `ExMainLoop()` 예제는 `<extk2.h>`와 `libex2`를 사용합니다.

[`create`](#create) · [`open`](#open) · [`close`](#close) · [`path`](#path) · [파생 스트림 참고](#파생-스트림-참고)

[ExStream::prepareBuffers](ExStream.md#preparebuffers)로 `create()` 또는 `open()` 전에 사용할 방향을 준비합니다. 기본 용량은 방향마다 64 KiB입니다. 읽기 전용 서버는 `ExStream::Storage<4096, 0>`, 쓰기 전용 클라이언트는 `ExStream::Storage<0, 4096>`로 필요한 방향에만 4 KiB를 제공할 수 있습니다. Windows에서 외부 버퍼를 쓰면 핸들마다 별도의 `ExStream::Async`를 `Buffers::async`에 지정합니다.

같은 이름으로 다시 열 때는 저장한 경로를 재사용합니다. 경로를 처음 만들거나 바꿀 때, Windows에서 긴 경로를 변환할 때는 메모리를 할당할 수 있으므로 초기화 중에 경로를 준비합니다.

## create

FIFO를 만들고 서버 쪽 끝을 엽니다.

**Synopsis**

```cpp
#include <extk2.h>

bool create(ExWatch* watch, const char* name, uint32 mode = ReadOnly);
```

**Arguments**

- `watch` — 이벤트를 전달할 워치입니다. `nullptr`이면 `exWatchLast`를 사용합니다.
- `name` — FIFO 이름입니다. [path](#path)가 경로로 바꿉니다.
- `mode` — `ReadOnly`는 클라이언트가 쓴 내용을 받고, `WriteOnly`는 클라이언트에 보내며, Windows의 `ReadWrite`는 둘 다 합니다.

**Library**

`libec2` / `libex2`

**Description**

스트림이 열려 있으면 먼저 닫습니다. Linux에서는 경로에 FIFO가 없으면 모드 `0600`으로 FIFO 파일을 만들고, 읽기·쓰기로 엽니다. 양쪽 끝을 모두 쥐고 있으므로 쓰는 쪽이 오가도 스트림이 열린 상태로 남고, 쓰는 쪽이 떠나도 `Closed`를 전달하지 않으며, `WriteOnly` 서버는 읽는 쪽이 오기 전에도 쓸 수 있습니다. 스트림을 닫거나 소멸시키면 파일을 삭제합니다. 경로에 다른 종류의 파일이 있으면 `EEXIST`로 실패합니다.

Windows에서는 명명된 파이프의 인스턴스 하나를 만들고 클라이언트 하나를 기다립니다. 클라이언트가 연결될 때까지 스트림은 `Opening` 상태이고, 연결되면 `Opened`를 전달합니다. 그 전에 쓴 출력은 큐에 보관합니다. 클라이언트가 연결을 끊으면 `Closed`를 전달하므로, 다음 클라이언트를 받으려면 `create()`를 다시 호출해주세요. 같은 이름의 두 번째 서버는 `EACCES`로 실패합니다.

**Returns**

성공하면 `true`입니다. 실패하면 `false`를 반환하고 `getError()`에 `errno` 값을 남깁니다.

**Classification**

입출력. 워치의 스레드에서 호출합니다.

**See also**

[`ExIoFifo::open`](#open) · [`ExStream::write`](ExStream.md#write) · [`ExIoHandle::link`](ExIoHandle.md#link) · [예제](#examples)

## open

`create()`가 만든 FIFO의 클라이언트 쪽 끝을 엽니다.

**Synopsis**

```cpp
#include <extk2.h>

bool open(ExWatch* watch, const char* name, uint32 mode = WriteOnly);
```

**Arguments**

- `watch` — 이벤트를 전달할 워치입니다. `nullptr`이면 `exWatchLast`를 사용합니다.
- `name` — FIFO 이름입니다. [path](#path)가 경로로 바꿉니다.
- `mode` — `ReadOnly` 서버에는 `WriteOnly`를, `WriteOnly` 서버에는 `ReadOnly`를 지정합니다.

**Library**

`libec2` / `libex2`

**Description**

[ExStream::open](ExStream.md#open)과 같은 방식으로 경로를 열며, 그 함수를 가립니다. FIFO가 없으면 `ENOENT`로 실패합니다. Linux에서 `WriteOnly`는 FIFO를 읽는 쪽이 없으면 `ENXIO`로 실패합니다. `create()`로 연 서버 쪽 끝은 항상 읽는 쪽이 됩니다. Windows에서는 파이프 인스턴스가 다른 클라이언트를 처리하는 동안 `EBUSY`로 실패합니다.

**Returns**

성공하면 `true`입니다. 실패하면 `false`를 반환하고 `getError()`에 `errno` 값을 남깁니다.

**Classification**

입출력. 워치의 스레드에서 호출합니다.

**See also**

[`ExIoFifo::create`](#create) · [`ExStream::open`](ExStream.md#open) · [예제](#examples)

## close

스트림을 닫고 자신이 만든 FIFO 파일을 삭제합니다.

**Synopsis**

```cpp
#include <extk2.h>

void close() noexcept override;
```

**Library**

`libec2` / `libex2`

**Description**

[ExStream::close](ExStream.md#close)와 같은 방식으로 스트림을 닫습니다. Windows에서 서버가 클라이언트를 기다리는 중이면 먼저 대기를 중단합니다. Linux에서는 이 스트림이 `create()`로 만든 FIFO 파일만 삭제합니다. 클라이언트 쪽에서 연결을 닫으면 FIFO 파일은 그대로 남습니다. 소멸자도 같은 순서로 정리합니다.

**Returns**

반환값이 없습니다.

**Classification**

입출력. 워치의 스레드에서 호출합니다.

**See also**

[`ExIoFifo::create`](#create) · [`ExStream::flushAndClose`](ExStream.md#flushandclose)

## path

FIFO 이름의 OS 경로를 반환합니다.

**Synopsis**

```cpp
#include <extk2.h>

static std::string path(const char* name);
const std::string& getPath() const noexcept;
```

**Arguments**

- `name` — FIFO 이름입니다.

**Library**

`libec2` / `libex2`

**Description**

`/`나 `\`가 없는 이름은 Linux에서 `/tmp/<name>`, Windows에서 `\\.\pipe\<name>`이 되므로 같은 이름을 두 플랫폼에서 쓸 수 있습니다. 그 밖의 이름은 그대로 사용합니다. `getPath()`는 마지막 `create()`나 `open()`의 경로를 반환합니다.

**Returns**

`path()`는 FIFO 경로를 반환합니다. `name`이 `nullptr`이거나 빈 문자열이면 빈 문자열을 반환합니다.

**Classification**

모든 스레드.

**See also**

[`ExIoFifo::create`](#create) · [`ExIoFifo::open`](#open)

## 파생 스트림 참고

`ExIoFifo`가 [ExStream의 확장 지점](ExStream.md#파생-스트림)을 사용하는 방식입니다.

**Synopsis**

```cpp
#include <extk2.h>

protected:
    int32 completeOpen() override;
private:
    uint32 onFifo(uint32 events);
```

**Arguments**

- `events` — 워치가 전달한 입출력 이벤트 비트 마스크입니다.

**Library**

`libec2` / `libex2`

**Description**

`create()`는 OS 핸들을 직접 열어 `begin()`에 전달합니다. Linux에서는 `pending`을 `false`로 전달하므로 스트림이 바로 `Open` 상태가 됩니다. Windows에서는 `Overlapped` 모델과 함께 `true`를 전달하고, 스트림의 공유 이벤트로 `ConnectNamedPipe()`를 시작합니다.

생성자는 [`setIoProc()`](ExIoHandle.md#파생-핸들)으로 `onFifo()`를 등록합니다. Windows에서 연결을 기다리는 동안 `onFifo()`는 이벤트를 초기화한 뒤 연결이 끝났는지 확인합니다. 연결이 끝나면 결과를 저장하고 `ExStream::onIo()`를 호출합니다. 이때 진행 중인 쓰기가 없으므로 스트림은 쓰기 가능 상태로 보고 `completeOpen()`으로 연결 결과를 확인합니다. Linux에서는 `onFifo()`가 `onIo()`만 호출합니다. `ExIoFifo` 소멸자는 FIFO에 필요한 정리 작업까지 마치도록 `close()`를 직접 호출합니다.

**Returns**

`completeOpen()`은 연결에 성공하면 `0`을, 실패하면 `errno` 오류 코드를 반환합니다. 스트림은 결과에 따라 `Opened` 또는 `Failed`를 전달합니다. `onFifo()`는 연결을 기다리는 동안 `Ex_Continue`를 반환하고, 그 밖에는 `onIo()`의 결과를 반환합니다.

**Classification**

입출력. 스트림이 속한 워치의 스레드에서 호출됩니다.

**See also**

[`ExStream` 파생 스트림](ExStream.md#파생-스트림) · [`ExIoHandle` 파생 핸들](ExIoHandle.md#파생-핸들)

## Examples

한 프로세스에서 FIFO를 만들고 클라이언트로 연 뒤, 클라이언트가 쓴 내용을 읽습니다. 같은 코드가 Windows에서는 명명된 파이프로 동작합니다.

이 예제에서는 양 끝에 별도 저장소를 제공합니다. `link()`와 `readAll()` 및 문자열 누적에는 동적 할당이 발생할 수 있습니다.

```cpp
#include <extk2.h>
#include <cstdio>
#include <string>

// FIFO에 쓴 내용을 모읍니다.
struct Logger {
    ExLife life;
    std::string text;
    ExWeakLife lifetime() const { return life.weak(); }

    uint32 onEvent(ExStream* stream, ExIoEvent* event) {
        if (event->type == ExIoEvent::Readable) {
            text += stream->readAll();
            if (text.find('\n') != std::string::npos) {
                std::printf("got: %s", text.c_str());
                ExQuitMainLoop();
            }
        }
        return Ex_Continue;
    }
};

int main() {
    ExWatch loop("fifo");
    if (!ExModule::init(&loop, "./fifo")) return 1;
    if (!loop.init(8, 0)) {
        ExModule::fini();
        return 1;
    }
    loop.enter();
    int result = 1;
    {
        // 여기서는 두 끝이 한 프로세스에 있지만, 보통은 프로세스가 둘입니다.
        ExStream::Storage<4096, 0> rx;
        ExStream::Storage<0, 4096> tx;
        auto input = rx.buffers();
        auto output = tx.buffers();
#ifdef WIN32
        ExStream::Async serverIo, clientIo;
        input.async = &serverIo;
        output.async = &clientIo;
#endif
        ExIoFifo server, client;
        Logger logger;
        if (server.prepareBuffers(input) && client.prepareBuffers(output) &&
            server.create(&loop, "extk-fifo-example") &&
            client.open(&loop, "extk-fifo-example")) {
            std::printf("path: %s\n", server.getPath().c_str());
            server.link(&logger, &Logger::onEvent);
            client.write("hello\n"); // Windows에서는 Opened까지 큐에 보관
            result = ExMainLoop();
        }
    } // server가 닫히면 FIFO 파일이 삭제됩니다
    loop.leave();
    loop.fini();
    ExModule::fini();
    return result;
}
```

프로그램은 `path: /tmp/extk-fifo-example`과 `got: hello`를 출력하고, 종료 전에 FIFO 파일을 삭제합니다.

[이 예제 빌드와 실행](README.md#독립-예제-실행) · [stream.cpp](../../../../libex2/exux/tests/stream.cpp) · [페이지 처음](#exiofifo-클래스) · [API 색인](README.md)
