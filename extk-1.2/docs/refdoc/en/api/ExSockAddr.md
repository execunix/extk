# ExSockAddr class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExSockAddr.md)

Store one IPv4, IPv6, or local (Unix domain) socket address.

[libex2/excu/exsocket.h](../../../../libex2/excu/exsocket.h) · [libex2/excu/exsocket.cpp](../../../../libex2/excu/exsocket.cpp)

[`parse`](#parse) · [`resolve`](#resolve) · [`local`](#local) · [`loopback`](#loopback) · [`anyIPv4`](#anyipv4) · [`isValid`](#isvalid) · [`getFamily`](#getfamily) · [`getPort`](#getport) · [`toString`](#tostring) · [`data`](#data)

## parse

Create an address from a numeric host and a port.

**Synopsis**

```cpp
#include <extk2.h>

static ExSockAddr parse(const char* host, uint16 port);
```

**Arguments**

- `host` — Numeric IPv4 or IPv6 address string.
- `port` — Port number in host byte order.

**Library**

`libec2` / `libex2`

**Description**

Accepts IPv4 addresses such as `"10.0.0.1"` and IPv6 addresses such as `"::1"`. Use `resolve()` to look up a host name.

**Returns**

Returns the parsed address. Returns an invalid address if `host` is `nullptr` or is not a numeric address.

**Classification**

Value. Safe on any thread.

**See also**

[`ExSockAddr::resolve`](#resolve) · [`ExSockAddr::isValid`](#isvalid) · [Examples](#examples)

## resolve

Look up a host name and create an address.

**Synopsis**

```cpp
#include <extk2.h>

static ExSockAddr resolve(const char* host, uint16 port);
```

**Arguments**

- `host` — Host name or numeric IPv4 or IPv6 address.
- `port` — Port number in host byte order.

**Library**

`libec2` / `libex2`

**Description**

Numeric hosts are parsed directly. Other names are passed to `getaddrinfo()`, and the first IPv4 or IPv6 result is used. The lookup can block for seconds, so do not call it on a watch that must stay responsive, such as the Main Watch. Resolve on a worker thread or at startup.

**Returns**

The address, or an invalid address if the lookup fails.

**Classification**

Value. Blocking. Safe on any thread.

**See also**

[`ExSockAddr::parse`](#parse) · [`ExSocket::connect`](ExSocket.md#connect)

## local

Create a local (Unix domain) socket address.

**Synopsis**

```cpp
#include <extk2.h>

static ExSockAddr local(const char* path);
```

**Arguments**

- `path` — Nonempty local socket path. The path and its terminating null byte must fit in `sun_path`.

**Library**

`libec2` / `libex2`

**Description**

The path must fit the socket address, typically 107 bytes.

**Returns**

The address, or an invalid address if `path` is null, empty, or too long.

**Classification**

Value. Safe on any thread.

**See also**

[`ExServer::listen`](ExServer.md#listen)

## loopback

Create the IPv4 loopback address `127.0.0.1` with a port.

**Synopsis**

```cpp
#include <extk2.h>

static ExSockAddr loopback(uint16 port);
```

**Arguments**

- `port` — Port number in host byte order.

**Library**

`libec2` / `libex2`

**Description**

Pass port `0` to `listen()` or `open()` to let the OS choose a free port, then read it with `localAddress()`.

**Returns**

The address.

**Classification**

Value. Safe on any thread.

**See also**

[`ExServer::localAddress`](ExServer.md#localaddress) · [`ExSockAddr::anyIPv4`](#anyipv4)

## anyIPv4

Create the IPv4 wildcard address `0.0.0.0` with a port.

**Synopsis**

```cpp
#include <extk2.h>

static ExSockAddr anyIPv4(uint16 port);
```

**Arguments**

- `port` — Port number in host byte order.

**Library**

`libec2` / `libex2`

**Description**

A server bound to this address accepts connections on every IPv4 interface.

**Returns**

The address.

**Classification**

Value. Safe on any thread.

**See also**

[`ExServer::listen`](ExServer.md#listen)

## isValid

Check whether the object holds an address.

**Synopsis**

```cpp
#include <extk2.h>

bool isValid() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

A default-constructed address and the result of a failed `parse()`, `resolve()`, or `local()` are invalid.

**Returns**

`true` if the object holds an address.

**Classification**

Value. Safe on any thread.

**See also**

[`ExSockAddr::parse`](#parse)

## getFamily

Return the address family.

**Synopsis**

```cpp
#include <extk2.h>

enum Family : int32 {
    Invalid,
    IPv4,
    IPv6,
    Local,
};

Family getFamily() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

The enumeration keeps the OS socket headers out of `<extk2.h>`.

**Returns**

The family, or `Invalid` for an invalid address.

**Classification**

Value. Safe on any thread.

**See also**

[`ExSockAddr::getPort`](#getport)

## getPort

Return the port number.

**Synopsis**

```cpp
#include <extk2.h>

uint16 getPort() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

The port is returned in host byte order.

**Returns**

The port, or `0` for a local or invalid address.

**Classification**

Value. Safe on any thread.

**See also**

[`ExSockAddr::toString`](#tostring)

## toString

Format the address for logs and messages.

**Synopsis**

```cpp
#include <extk2.h>

std::string toString() const;
```

**Library**

`libec2` / `libex2`

**Description**

IPv4 addresses take the form `127.0.0.1:80`, IPv6 addresses `[::1]:80`, and local addresses `unix:/path`.

**Returns**

The text, or an empty string for an invalid address.

**Classification**

Value. Safe on any thread.

**See also**

[`ExSocket::peerAddress`](ExSocket.md#peeraddress) · [Examples](#examples)

## data

Access the raw socket address for OS calls.

**Synopsis**

```cpp
#include <extk2.h>

static constexpr uint32 Capacity = 128U;

const void* data() const noexcept;
void* data() noexcept;
uint32 size() const noexcept;
void setSize(uint32 size) noexcept;
```

**Arguments**

- `size` — Address length in bytes for `setSize()`. The method caps the length at `Capacity`.

**Library**

`libec2` / `libex2`

**Description**

`data()` points to a `sockaddr` of `size()` bytes, aligned for any socket address type. To fill the object from an OS call such as `getsockname()`, pass `data()` with `Capacity` and then call `setSize()` with the returned length. `setSize()` limits the length to `Capacity`.

**Returns**

`data()` returns the storage, and `size()` returns the address length, `0` for an invalid address.

**Classification**

Value. Safe on any thread.

**See also**

[`ExSockAddr::isValid`](#isvalid)

## Examples

Create and print addresses without opening a socket.

```cpp
#include <extk2.h>
#include <cstdio>

int main() {
    const ExSockAddr v4 = ExSockAddr::parse("192.168.0.10", 502);
    const ExSockAddr v6 = ExSockAddr::parse("::1", 8080);
    const ExSockAddr local = ExSockAddr::local("/tmp/extk.sock");
    const ExSockAddr bad = ExSockAddr::parse("example.com", 80); // numeric only
    std::printf("%s %s %s\n", v4.toString().c_str(), v6.toString().c_str(),
                local.toString().c_str());
    std::printf("port=%u ipv6=%d valid=%d\n", v4.getPort(),
                v6.getFamily() == ExSockAddr::IPv6, bad.isValid());
    return 0;
}
```

The program prints `192.168.0.10:502 [::1]:8080 unix:/tmp/extk.sock` and then `port=502 ipv6=1 valid=0`.

[Build and run this example](README.md#run-standalone-examples) · [stream.cpp](../../../../libex2/exux/tests/stream.cpp) · [Back to top](#exsockaddr-class) · [API index](README.md)
