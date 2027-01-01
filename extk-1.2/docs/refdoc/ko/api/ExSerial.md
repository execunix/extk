# ExSerial 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExSerial.md)

직렬 포트를 raw 모드로 엽니다. 포트를 연 뒤에는 `ExStream`의 읽기와 쓰기 함수로 바이트를 주고받습니다.

[libex2/excu/exserial.h](../../../../libex2/excu/exserial.h) · [libex2/excu/exserial.cpp](../../../../libex2/excu/exserial.cpp)

콘솔 앱은 `libec2`를 링크하고 다른 EXTK 헤더보다 `<excu2.h>`를 먼저 포함합니다. 아래 `ExMainLoop()` 예제는 `<extk2.h>`와 `libex2`를 사용합니다.

[`ExSerialConfig`](#exserialconfig) · [`open`](#open) · [`configure`](#configure)

`ExSerial`은 [ExStream](ExStream.md)을 상속합니다. 읽기, 쓰기, 닫기에 `ExStream`의 함수를 사용하므로 기존 스트림 코드를 직렬 포트에도 그대로 쓸 수 있습니다.

## ExSerialConfig

직렬 포트의 회선 설정입니다.

**Synopsis**

```cpp
#include <extk2.h>

struct ExSerialConfig {
    uint32 baud = 115200U;
    uint8 dataBits = 8U;
    char parity = 'N';
    uint8 stopBits = 1U;
    bool hardwareFlow = false;
};
```

**Library**

`libec2` / `libex2`

**Description**

기본 설정은 115200보, 데이터 8비트, 패리티 없음, 정지 1비트입니다. 하드웨어 흐름 제어는 꺼져 있습니다.

**Value**

| 멤버 | 값 |
| --- | --- |
| `baud` | 1200, 2400, 4800, 9600, 19200, 38400, 57600, 115200, 230400과 C 라이브러리가 정의한 460800~4000000. Windows에서는 드라이버가 받는 모든 속도입니다. |
| `dataBits` | 5~8 |
| `parity` | `'N'`(없음), `'E'`(짝수), `'O'`(홀수). 대소문자를 구분하지 않습니다. |
| `stopBits` | 1 또는 2 |
| `hardwareFlow` | `true`이면 RTS/CTS 흐름 제어를 사용합니다. |

**Classification**

입출력. 일반 값입니다.

**See also**

[`ExSerial::open`](#open) · [`ExSerial::configure`](#configure)

## open

직렬 포트를 열고 회선 설정을 적용합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool open(ExWatch* watch, const char* path, const ExSerialConfig& config = ExSerialConfig());
```

**Arguments**

- `watch` — 이벤트를 전달할 워치입니다. `nullptr`이면 `exWatchLast`를 사용합니다.
- `path` — `/dev/ttyUSB0`, `/dev/ttymxc1` 같은 장치 경로입니다. Windows에서는 `COM3` 같은 포트 이름이며, `\\`로 시작하지 않으면 앞에 `\\.\`를 붙입니다.
- `config` — 회선 설정입니다.

**Library**

`libec2` / `libex2`

**Description**

[ExStream::open](ExStream.md#open)처럼 장치를 읽기·쓰기로 열고, `config`를 적용한 뒤 드라이버 버퍼에 남은 바이트를 버립니다. 포트는 raw 모드로 동작합니다. 줄 편집, 에코, CR·LF 변환 없이 바이트를 그대로 전달합니다. 설정이 거부되면 포트를 닫습니다.

기본 입력과 출력은 각각 64 KiB이며 한 블록에 총 128 KiB를 할당합니다. 용량을 직접 정하려면 `open()` 전에 [ExStream::prepareBuffers](ExStream.md#preparebuffers)로 양방향을 준비합니다. Windows에서 소유자가 제공한 저장소를 쓸 때는 포트마다 별도의 `ExStream::Async`를 `Buffers::async`에 지정합니다. [버퍼 준비 예제](ExStream.md#examples)에서 설정 방법을 확인할 수 있습니다. 긴 Windows 장치 경로를 만들거나 변환할 때는 추가 할당이 발생할 수 있습니다.

Windows에서는 포트가 overlapped I/O를 사용합니다. `config`로 `DCB`를 설정하고, 읽기가 첫 바이트를 기다린 뒤 도착한 바이트를 반환하도록 `COMMTIMEOUTS`를 설정합니다. 약 49일 동안 아무것도 받지 못한 읽기는 0바이트를 반환하며, 스트림을 닫지 않고 다시 읽기를 시작합니다.

**Returns**

성공하면 `true`입니다. 실패하면 `false`를 반환하고 `getError()`에 `errno` 값을 남깁니다. `EINVAL`은 지원하지 않는 설정, `ENOTTY`는 터미널이 아닌 경로를 뜻합니다.

**Classification**

입출력. 워치의 스레드에서 호출합니다.

**See also**

[`ExSerial::configure`](#configure) · [`ExStream::write`](ExStream.md#write) · [`ExIoHandle::link`](ExIoHandle.md#link) · [예제](#examples)

## configure

열려 있는 포트의 회선 설정을 바꿉니다.

**Synopsis**

```cpp
#include <extk2.h>

bool configure(const ExSerialConfig& config);
```

**Arguments**

- `config` — 열린 직렬 포트에 적용할 전송 속도, 데이터 비트, 패리티, 정지 비트와 하드웨어 흐름 제어 설정입니다.

**Library**

`libec2` / `libex2`

**Description**

버퍼에 있는 바이트를 버리지 않고 설정을 즉시 적용합니다. 잘못된 설정은 현재 설정을 바꾸지 않으며 포트도 열린 상태로 둡니다.

**Returns**

성공하면 `true`입니다. 닫힌 포트는 `EBADF`, 지원하지 않는 설정은 `EINVAL`, 그 밖에는 드라이버의 오류와 함께 `false`를 반환합니다.

**Classification**

입출력. 포트가 속한 워치의 스레드에서 호출합니다.

**See also**

[`ExSerialConfig`](#exserialconfig) · [`ExSerial::open`](#open)

## Examples

`AT` 명령에 응답합니다. 하드웨어 없이 실행할 수 있도록 의사 터미널이 모뎀을 대신합니다. 장치에서는 `/dev/ttyUSB0` 같은 경로를 `open()`에 넘기면 됩니다.

Linux 예제는 방향마다 4 KiB를 제공합니다. `link()`, `readAll()`과 문자열 처리에는 동적 할당이 발생할 수 있습니다.

```cpp
#include <extk2.h>
#include <cstdio>
#include <fcntl.h>
#include <stdlib.h>
#include <string>
#include <unistd.h>

// 의사 터미널이 /dev/ttyUSB0의 모뎀을 대신합니다.
struct Modem {
    ExLife life;
    std::string line;
    ExWeakLife lifetime() const { return life.weak(); }

    uint32 onSerial(ExStream* port, ExIoEvent* event) {
        if (event->type != ExIoEvent::Readable) {
            return Ex_Continue;
        }
        line += port->readAll();
        if (line.find('\r') != std::string::npos) {
            std::printf("command: %s\n", line.substr(0, line.size() - 1).c_str());
            port->write("OK\r\n");
            ExQuitMainLoop();
        }
        return Ex_Continue;
    }
};

int main() {
    const int master = posix_openpt(O_RDWR | O_NOCTTY);
    if (master < 0 || grantpt(master) != 0 || unlockpt(master) != 0) {
        return 1;
    }
    ExWatch loop("serial");
    if (!ExModule::init(&loop, "./serial")) {
        close(master);
        return 1;
    }
    if (!loop.init(8, 0)) {
        ExModule::fini();
        close(master);
        return 1;
    }
    loop.enter();
    int result = 1;
    {
        ExStream::Storage<4096, 4096> storage;
        ExSerial port;
        ExSerialConfig config;
        config.baud = 9600U;
        Modem modem;
        if (port.prepareBuffers(storage.buffers()) &&
            port.open(&loop, ptsname(master), config)) {
            port.link(&modem, &Modem::onSerial);
            (void)write(master, "AT\r", 3);
            result = ExMainLoop();
            char reply[8] = {};
            if (read(master, reply, sizeof(reply) - 1) > 0) {
                std::printf("reply: %s", reply);
            }
        }
    }
    loop.leave();
    loop.fini();
    ExModule::fini();
    close(master);
    return result;
}
```

`command: AT`와 `reply: OK`를 출력합니다. raw 모드이므로 명령 끝의 CR이 그대로 남습니다.

[이 예제 빌드와 실행](README.md#독립-예제-실행) · [stream.cpp](../../../../libex2/exux/tests/stream.cpp) · [페이지 처음](#exserial-클래스) · [API 색인](README.md)
