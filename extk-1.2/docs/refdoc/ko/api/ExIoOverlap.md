# ExIoOverlap 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExIoOverlap.md)

완료 기반 입출력으로 읽기와 쓰기를 한 건씩 동시에 진행할 수 있습니다. 호출 스레드는 작업이 끝날 때까지 기다리지 않아도 됩니다.

[libex2/excu/exoverlap.h](../../../../libex2/excu/exoverlap.h) · [libex2/excu/exoverlap.cpp](../../../../libex2/excu/exoverlap.cpp)

[`ExIoOverlap`](#exiooverlap) · [`Port`](#port) · [`wake`](#wake) · [`read`](#read) · [`write`](#write) · [`cancel`](#cancel) · [`isReading`](#isreading) · [`ExIoOverlapWin32`](#exiooverlapwin32)

## ExIoOverlap

포트 위에 엔진을 만듭니다.

**Synopsis**

```cpp
#include <extk2.h>

explicit ExIoOverlap(Port& port) noexcept;
~ExIoOverlap() noexcept;

static constexpr size_t Chunk = 16U * 1024U;
static constexpr int32 EndOfStream = -1;
enum Op : uint8 { Read = 0, Write = 1 };
```

**Arguments**

- `port` — 작업을 시작하는 OS 쪽입니다. 엔진보다 오래 살아 있어야 합니다.

**Library**

`libec2` / `libex2`

**Description**

[ExStream](ExStream.md#adopt)은 Windows의 파일, 파이프, 직렬 포트에 이 엔진을 사용합니다. 엔진은 완료 기반 입출력을 비차단 `read()`와 `write()`로 제공합니다. 읽기와 쓰기는 동시에 하나씩 진행할 수 있고, 각각 별도의 `Chunk`바이트 임시 버퍼를 사용합니다. 운영체제가 이 버퍼를 사용하는 동안에도 호출자는 자신의 버퍼를 옮길 수 있습니다. 파일 오프셋은 작업마다 전송한 바이트 수만큼 늘어납니다. 파이프와 장치는 오프셋을 무시합니다.

엔진은 OS 객체를 갖지 않습니다. [Port](#port)가 작업을 시작하고 끝난 결과를 알려주므로, 같은 로직이 [ExIoOverlapWin32](#exiooverlapwin32)를 통한 Win32 overlapped I/O에서도, 어느 플랫폼의 테스트에서든 가짜 포트에서도 동작합니다. 두 작업은 이벤트 하나를 함께 쓰며, 어느 쪽이 끝나든 포트가 이 이벤트를 설정합니다. 소유자의 워치가 이 이벤트를 기다렸다가 [wake()](#wake)를 호출합니다.

소멸자는 진행 중인 작업을 멈추지 않습니다. 핸들을 닫기 전에 [cancel()](#cancel)을 호출해주세요. 엔진은 한 스레드에서만 사용합니다.

**Returns**

반환값이 없습니다.

**Classification**

입출력. 소유자 워치의 스레드에서 사용합니다.

**See also**

[`ExIoOverlap::Port`](#port) · [`ExStream`](ExStream.md) · [`ExIoHandle::getModel`](ExIoHandle.md#getmodel) · [사용 예제](#examples)

## Port

운영체제별 입출력 작업을 구현하는 인터페이스입니다.

**Synopsis**

```cpp
#include <extk2.h>

class ExIoOverlap::Port {
public:
    virtual ~Port() noexcept;
    virtual int32 start(Op op, void* buffer, size_t size, uint64 offset) noexcept = 0;
    virtual bool finished(Op op) noexcept = 0;
    virtual int32 result(Op op, size_t& count) noexcept = 0;
    virtual void cancel() noexcept = 0;
    virtual void signal() noexcept = 0;
    virtual void unsignal() noexcept = 0;
    virtual void wait() noexcept = 0;
};
```

**Arguments**

- `op` — 시작하거나 결과를 확인할 작업입니다. `Read` 또는 `Write`를 지정합니다.
- `buffer` — 읽은 데이터를 담거나 쓸 데이터를 제공하는 버퍼입니다.
- `size` — 한 번에 요청할 바이트 수입니다.
- `offset` — 파일에서 작업을 시작할 바이트 위치입니다.
- `count` — 작업에서 전송한 바이트 수를 `result()`가 기록하는 출력 변수입니다.

**Library**

`libec2` / `libex2`

**Description**

작업 결과는 `0`, `EndOfStream` 또는 `errno` 값입니다. 읽기에서 `EndOfStream`은 파이프가 닫혔거나 파일 끝에 도달했다는 뜻입니다. 쓰기에서 `EndOfStream`을 받으면 엔진은 `EPIPE`로 처리합니다.

- `start()`는 `buffer`에서 `op` 작업을 시작합니다. 작업이 진행 중이거나 이미 끝났으면 `0`을 반환합니다. 두 상태는 `finished()`로 구분합니다. 시작과 동시에 실패하면 실패 결과를 반환합니다. `ReadFile()`이나 `WriteFile()`처럼 작업을 시작할 때 공유 이벤트를 재설정할 수 있습니다.
- `finished()`는 시작한 작업이 끝나면 `true`입니다.
- `result()`는 끝난 작업의 결과를 반환하고, 옮긴 바이트 수를 `count`에 넣습니다.
- `cancel()`은 진행 중인 모든 작업을 멈추도록 OS에 요청합니다. 엔진은 두 작업이 모두 끝날 때까지 `unsignal()`과 `wait()`를 호출합니다.
- `signal()`과 `unsignal()`은 공유 이벤트를 설정하고 리셋합니다. `wait()`는 이벤트가 설정되거나 잠시 시간이 지날 때까지 기다립니다.

**Returns**

`start()`와 `result()`는 작업 결과를 반환합니다. `finished()`는 작업이 끝났으면 `true`, 진행 중이면 `false`를 반환합니다. 나머지 함수는 반환값이 없습니다.

**Classification**

입출력. 엔진이 자신의 스레드에서 호출합니다.

**See also**

[`ExIoOverlapWin32`](#exiooverlapwin32) · [`ExIoOverlap::cancel`](#cancel) · [사용 예제](#examples)

## wake

공유 이벤트에 대응합니다.

**Synopsis**

```cpp
#include <extk2.h>

int32 wake() noexcept;
void collect() noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

워치가 공유 이벤트를 알리면 `wake()`를 호출합니다. `wake()`는 이벤트를 리셋하고, 끝난 작업의 결과를 거두고, 짧게 끝난 쓰기의 나머지를 다시 보냅니다. 그다음 준비된 일을 모두 처리합니다. 진행 중인 읽기가 없으면 읽고, 진행 중인 쓰기가 없으면 씁니다. [ExStream::onOverlapped()](ExStream.md#파생-스트림)는 이를 위해 `onReady()`에 `EPOLLIN`과 `EPOLLOUT`을 전달합니다.

`collect()`는 이벤트를 건드리지 않고 결과만 거둡니다. `read()`와 `write()`가 이를 호출합니다. `wake()` 밖에서 거둔 결과가 있으면 다음 작업을 시작할 때 이벤트를 다시 설정합니다. 그래서 소유자는 기다리는 입력이나 자리를 비운 쓰기를 놓치지 않습니다.

**Returns**

`wake()`는 `0`을 반환하고, 쓰기가 실패했으면 그 `errno` 값을 반환합니다. 쓰기가 실패한 뒤에는 출력을 순서대로 이어갈 수 없으므로 핸들을 닫아주세요.

**Classification**

입출력. 소유자 워치의 스레드에서 사용합니다.

**See also**

[`ExIoOverlap::read`](#read) · [`ExIoOverlap::write`](#write) · [`ExIoOverlap::isReading`](#isreading)

## read

블로킹 없이 입력을 꺼냅니다.

**Synopsis**

```cpp
#include <extk2.h>

int64 read(void* buffer, size_t size) noexcept;
void setZeroReadEof(bool on) noexcept;
```

**Arguments**

- `buffer` — `size` 바이트 이상을 받을 버퍼입니다.
- `size` — 복사할 최대 바이트 수입니다.

**Library**

`libec2` / `libex2`

**Description**

마지막 읽기에서 받은 데이터를 모두 전달하면 다음 읽기를 요청합니다. 기본적으로 0바이트를 읽으면 스트림이 끝납니다. Windows 직렬 포트처럼 읽기 시간이 초과되면 0바이트를 반환하는 장치에서는 `setZeroReadEof(false)`로 다음 읽기를 계속 요청할 수 있습니다. 한 번의 호출에서 이런 결과가 반복되면 엔진은 이벤트를 설정하고 `-EAGAIN`을 반환합니다. 워치는 이 이벤트를 받고 콜백을 다시 호출합니다.

**Returns**

바이트 수를 반환합니다. 스트림이 끝났으면 `0`, 읽기가 진행 중이면 `-EAGAIN`, 읽기가 실패했으면 음수로 바꾼 `errno` 값을 반환합니다. 오류 뒤에도 읽기는 계속됩니다.

**Classification**

입출력. 소유자 워치의 스레드에서 사용합니다.

**See also**

[`ExIoOverlap::wake`](#wake) · [`ExStream::read`](ExStream.md#read)

## write

블로킹 없이 출력을 보냅니다.

**Synopsis**

```cpp
#include <extk2.h>

int64 write(const void* data, size_t size) noexcept;
```

**Arguments**

- `data` — 쓸 바이트입니다.
- `size` — 바이트 수입니다. 최대 `Chunk` 바이트를 받습니다.

**Library**

`libec2` / `libex2`

**Description**

최대 `Chunk` 바이트를 스테이징 버퍼에 복사해 보냅니다. 쓰기가 짧게 끝나면 나머지를 보관했다가 다음 `wake()`나 `write()`에서 새 데이터보다 먼저 보냅니다. 장치가 데이터를 받지 않아 쓰기를 무한히 반복하는 일을 막기 위해, 0바이트로 끝난 쓰기는 `EIO`로 처리합니다.

**Returns**

받은 바이트 수를 반환합니다. `size`가 0이면 `0`을, 쓰기가 진행 중이거나 나머지가 남아 있으면 `-EAGAIN`을, 앞서 실패했거나 바로 실패하면 음수로 바꾼 `errno` 값을 반환합니다. 나중에 일어난 실패는 `wake()`나 다음 `write()`가 알려 줍니다.

**Classification**

입출력. 소유자 워치의 스레드에서 사용합니다.

**See also**

[`ExIoOverlap::hasOutput`](#isreading) · [`ExStream::write`](ExStream.md#write)

## cancel

진행 중인 작업을 멈춥니다.

**Synopsis**

```cpp
#include <extk2.h>

void cancel() noexcept;
void reset() noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

`cancel()`은 진행 중인 작업을 멈추도록 포트에 요청하고, OS가 스테이징 버퍼를 놓을 때까지 기다린 뒤, 파일 오프셋과 스트림 끝을 포함한 모든 상태를 지웁니다. 핸들을 닫기 전에 호출해주세요. 진행 중인 작업이 없으면 OS에 요청하지 않습니다.

`reset()`은 OS에 요청하지 않고 상태만 지웁니다. 이미 닫혔거나 사용한 적 없는 핸들에만 사용해주세요.

**Returns**

반환값이 없습니다.

**Classification**

입출력. OS가 취소를 마치는 동안 잠시 블로킹될 수 있습니다.

**See also**

[`ExIoOverlap::Port`](#port) · [`ExStream::close`](ExStream.md#close)

## isReading

진행 중인 작업을 확인합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool isReading() const noexcept;
bool isWriting() const noexcept;
bool hasOutput() const noexcept;
Port& getPort() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

`isReading()`과 `isWriting()`은 읽기나 쓰기가 진행 중인지 알려 줍니다. `hasOutput()`은 짧게 끝난 쓰기의 나머지가 남아 있을 때도 `true`입니다. [ExStream](ExStream.md#flushandclose)은 `Drained`를 보내기 전과 `flushAndClose()`가 닫기 전에 이를 기다립니다.

**Returns**

상태를 반환하거나, 엔진을 만들 때 받은 포트를 반환합니다.

**Classification**

입출력. 소유자 워치의 스레드에서 사용합니다.

**See also**

[`ExIoOverlap::wake`](#wake)

## ExIoOverlapWin32

Windows 핸들 위에서 엔진을 실행합니다.

**Synopsis**

```cpp
#include <extk2.h>

#ifdef WIN32
class ExIoOverlapWin32 final : public ExIoOverlap::Port {
public:
    ExIoOverlapWin32() noexcept;
    void bind(ExIoFd handle, ExIoFd event) noexcept;
};
#endif
```

**Arguments**

- `handle` — `FILE_FLAG_OVERLAPPED`로 연 파일, 파이프, 장치 핸들입니다.
- `event` — 두 `OVERLAPPED` 구조체가 함께 신호하는 수동 리셋 이벤트입니다.

**Library**

`libec2` / `libex2`, Windows 전용입니다.

**Description**

`ReadFile()`과 `WriteFile()`로 읽기와 쓰기를 시작하고 `GetOverlappedResult()`로 결과를 거둡니다. 읽기에서 받은 `ERROR_HANDLE_EOF`와 `ERROR_BROKEN_PIPE`는 `EndOfStream`이 되고, 다른 오류는 `errno` 값이 됩니다. `cancel()`은 포트 자신의 두 작업에만 `CancelIoEx()`를 호출하므로, 같은 명명된 파이프에서 대기 중인 연결은 그대로 둡니다. `bind()`는 진행 중인 작업이 없을 때 호출해주세요. ExStream은 `attach()`가 이벤트를 만든 뒤에 포트를 바인딩합니다.

**Returns**

반환값이 없습니다.

**Classification**

입출력. Windows 전용입니다.

**See also**

[`ExIoOverlap::Port`](#port) · [`ExIoFifo`](ExIoFifo.md)

## Examples

이 예제의 메모리 기반 포트는 각 작업을 시작과 동시에 완료합니다. 엔진은 이 포트에서 문자열을 8바이트씩 읽어 다시 씁니다.

```cpp
#include <extk2.h>
#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <string>

// 모든 작업이 시작하자마자 끝납니다.
struct MemoryPort final : ExIoOverlap::Port {
    std::string source;  // 읽기가 반환할 데이터
    std::string sink;    // 쓰기가 저장한 데이터
    size_t moved[2] = {};

    int32 start(ExIoOverlap::Op op, void* buffer, size_t size, uint64 offset) noexcept override {
        if (op == ExIoOverlap::Read) {
            if (offset >= source.size()) {
                return ExIoOverlap::EndOfStream;
            }
            moved[op] = std::min<size_t>(size, source.size() - offset);
            std::memcpy(buffer, source.data() + offset, moved[op]);
        } else {
            sink.append(static_cast<const char*>(buffer), size);
            moved[op] = size;
        }
        return 0;
    }
    bool finished(ExIoOverlap::Op) noexcept override { return true; }
    int32 result(ExIoOverlap::Op op, size_t& count) noexcept override {
        count = moved[op];
        return 0;
    }
    void cancel() noexcept override {}
    void signal() noexcept override {}
    void unsignal() noexcept override {}
    void wait() noexcept override {}
};

int main() {
    MemoryPort port;
    port.source = "hello, overlapped";
    ExIoOverlap io(port);
    std::string text;
    char buffer[8];
    for (;;) {
        const int64 n = io.read(buffer, sizeof(buffer));
        if (n > 0) {
            text.append(buffer, static_cast<size_t>(n));
        } else if (n == 0) {
            break; // 스트림의 끝
        } else if (n == -EAGAIN) {
            (void)io.wake(); // 워치라면 이벤트에서 호출합니다
        } else {
            return 1;
        }
    }
    std::printf("read \"%s\"\n", text.c_str());
    (void)io.write(text.data(), text.size());
    const int32 error = io.wake();
    std::printf("wrote %zu bytes, error %d, output %d\n", port.sink.size(),
                static_cast<int>(error), io.hasOutput() ? 1 : 0);
    return 0;
}
```

프로그램은 `read "hello, overlapped"`와 `wrote 17 bytes, error 0, output 0`을 출력합니다.

[overlap.cpp](../../../../libex2/exux/tests/overlap.cpp) · [페이지 처음](#exiooverlap-클래스) · [API 색인](README.md)
