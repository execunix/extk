# ExSerial class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExSerial.md)

Open a serial port in raw mode, then use the `ExStream` read and write functions to exchange bytes.

[libex2/excu/exserial.h](../../../../libex2/excu/exserial.h) · [libex2/excu/exserial.cpp](../../../../libex2/excu/exserial.cpp)

For a console app, link `libec2` and include `<excu2.h>` before other EXTK headers. The example using `ExMainLoop()` below uses `<extk2.h>` and `libex2`.

[`ExSerialConfig`](#exserialconfig) · [`open`](#open) · [`configure`](#configure)

`ExSerial` inherits the read, write, and close functions from [ExStream](ExStream.md). Existing `ExStream` code can use a serial port without changes.

## ExSerialConfig

Describe the line settings of a serial port.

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

The defaults are 115200 baud, 8 data bits, no parity, and 1 stop bit. Hardware flow control is off.

**Value**

| Member | Values |
| --- | --- |
| `baud` | 1200, 2400, 4800, 9600, 19200, 38400, 57600, 115200, 230400, and the rates from 460800 to 4000000 that the C library defines. On Windows any rate the driver accepts. |
| `dataBits` | 5 to 8 |
| `parity` | `'N'` (none), `'E'` (even), or `'O'` (odd), in either case |
| `stopBits` | 1 or 2 |
| `hardwareFlow` | `true` enables RTS/CTS flow control |

**Classification**

I/O. A plain value.

**See also**

[`ExSerial::open`](#open) · [`ExSerial::configure`](#configure)

## open

Open a serial port and apply the line settings.

**Synopsis**

```cpp
#include <extk2.h>

bool open(ExWatch* watch, const char* path, const ExSerialConfig& config = ExSerialConfig());
```

**Arguments**

- `watch` — Watch that dispatches the events. `nullptr` selects `exWatchLast`.
- `path` — Device path such as `/dev/ttyUSB0` or `/dev/ttymxc1`. On Windows, a port name such as `COM3`; `\\.\` is prepended unless the name starts with `\\`.
- `config` — Line settings.

**Library**

`libec2` / `libex2`

**Description**

Opens the device for reading and writing as [ExStream::open](ExStream.md#open) does, applies `config`, and discards bytes left in the driver buffers. The port uses raw mode: bytes pass unchanged without line editing, echo, or CR and LF translation. If the settings are rejected, the port is closed.

The default rings use 64 KiB each in one 128 KiB block. To choose capacities, call [ExStream::prepareBuffers](ExStream.md#preparebuffers) for both directions before `open()`. With caller storage on Windows, supply a separate `ExStream::Async` in `Buffers::async` for each port, as in the [buffer example](ExStream.md#examples). Building or converting a long Windows device path can allocate.

On Windows the port uses overlapped I/O. The function sets `DCB` from `config` and `COMMTIMEOUTS` so that a read waits for the first byte and then returns what has arrived. A read that sees nothing for about 49 days returns 0 bytes and is posted again instead of closing the stream.

**Returns**

`true` on success. Returns `false` with the `errno` value in `getError()`; `EINVAL` means an unsupported setting and `ENOTTY` means the path is not a terminal.

**Classification**

I/O. Call on the thread of the watch.

**See also**

[`ExSerial::configure`](#configure) · [`ExStream::write`](ExStream.md#write) · [`ExIoHandle::link`](ExIoHandle.md#link) · [Examples](#examples)

## configure

Change the line settings of an open port.

**Synopsis**

```cpp
#include <extk2.h>

bool configure(const ExSerialConfig& config);
```

**Arguments**

- `config` — Baud rate, data bits, parity, stop bits, and hardware flow control settings for the open serial port.

**Library**

`libec2` / `libex2`

**Description**

Applies the settings at once without discarding buffered bytes. Invalid settings leave the current settings unchanged and keep the port open.

**Returns**

`true` on success. Returns `false` with `EBADF` for a closed port, `EINVAL` for an unsupported setting, or the error from the driver.

**Classification**

I/O. Call on the thread of the port's watch.

**See also**

[`ExSerialConfig`](#exserialconfig) · [`ExSerial::open`](#open)

## Examples

Answer an `AT` command. A pseudo terminal stands in for the modem so that the program runs without hardware; on a device, pass a path such as `/dev/ttyUSB0` to `open()`.

This Linux example supplies 4 KiB in each direction. Calls to `link()`, `readAll()`, and string operations can allocate.

```cpp
#include <extk2.h>
#include <cstdio>
#include <fcntl.h>
#include <stdlib.h>
#include <string>
#include <unistd.h>

// A pseudo terminal stands in for a modem on /dev/ttyUSB0.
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

The program prints `command: AT` and `reply: OK`. Raw mode keeps the carriage return that ends the command.

[Build and run this example](README.md#run-standalone-examples) · [stream.cpp](../../../../libex2/exux/tests/stream.cpp) · [Back to top](#exserial-class) · [API index](README.md)
