# ExSockAddr 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExSockAddr.md)

IPv4 주소, IPv6 주소 또는 로컬 소켓 주소(Unix 도메인) 하나를 저장합니다.

[libex2/excu/exsocket.h](../../../../libex2/excu/exsocket.h) · [libex2/excu/exsocket.cpp](../../../../libex2/excu/exsocket.cpp)

[`parse`](#parse) · [`resolve`](#resolve) · [`local`](#local) · [`loopback`](#loopback) · [`anyIPv4`](#anyipv4) · [`isValid`](#isvalid) · [`getFamily`](#getfamily) · [`getPort`](#getport) · [`toString`](#tostring) · [`data`](#data)

## parse

숫자 형식의 호스트와 포트로 주소를 만듭니다.

**Synopsis**

```cpp
#include <extk2.h>

static ExSockAddr parse(const char* host, uint16 port);
```

**Arguments**

- `host` — IPv4 또는 IPv6 주소를 숫자로 표기한 문자열입니다.
- `port` — 호스트 바이트 순서의 포트 번호입니다.

**Library**

`libec2` / `libex2`

**Description**

`"10.0.0.1"` 같은 IPv4 주소와 `"::1"` 같은 IPv6 주소를 받습니다. 호스트 이름으로 주소를 찾으려면 `resolve()`를 사용합니다.

**Returns**

변환한 주소를 반환합니다. `host`가 `nullptr`이거나 숫자로 표기한 주소가 아니면 유효하지 않은 주소를 반환합니다.

**Classification**

값. 어느 스레드에서나 사용할 수 있습니다.

**See also**

[`ExSockAddr::resolve`](#resolve) · [`ExSockAddr::isValid`](#isvalid) · [예제](#examples)

## resolve

호스트 이름을 조회해 주소를 만듭니다.

**Synopsis**

```cpp
#include <extk2.h>

static ExSockAddr resolve(const char* host, uint16 port);
```

**Arguments**

- `host` — 호스트 이름 또는 숫자로 표기한 IPv4·IPv6 주소입니다.
- `port` — 호스트 바이트 순서의 포트 번호입니다.

**Library**

`libec2` / `libex2`

**Description**

숫자 형식은 바로 변환합니다. 그 밖의 이름은 `getaddrinfo()`로 조회해 첫 번째 IPv4 또는 IPv6 결과를 사용합니다. 조회에 몇 초가 걸릴 수 있으므로 Main Watch처럼 응답을 유지해야 하는 워치에서는 호출하지 않습니다. 작업 스레드나 시작 단계에서 조회합니다.

**Returns**

주소를 반환합니다. 조회에 실패하면 유효하지 않은 주소를 반환합니다.

**Classification**

값. 블로킹 함수입니다. 어느 스레드에서나 사용할 수 있습니다.

**See also**

[`ExSockAddr::parse`](#parse) · [`ExSocket::connect`](ExSocket.md#connect)

## local

로컬(Unix 도메인) 소켓 주소를 만듭니다.

**Synopsis**

```cpp
#include <extk2.h>

static ExSockAddr local(const char* path);
```

**Arguments**

- `path` — 비어 있지 않은 로컬 소켓 경로입니다. 끝의 널 문자를 포함해 `sun_path`에 들어가야 합니다.

**Library**

`libec2` / `libex2`

**Description**

경로는 소켓 주소에 들어가는 길이여야 하며, 보통 107바이트까지입니다.

**Returns**

주소를 반환합니다. `path`가 null이거나 비어 있거나 너무 길면 유효하지 않은 주소를 반환합니다.

**Classification**

값. 어느 스레드에서나 사용할 수 있습니다.

**See also**

[`ExServer::listen`](ExServer.md#listen)

## loopback

IPv4 루프백 주소 `127.0.0.1`과 포트로 주소를 만듭니다.

**Synopsis**

```cpp
#include <extk2.h>

static ExSockAddr loopback(uint16 port);
```

**Arguments**

- `port` — 호스트 바이트 순서의 포트 번호입니다.

**Library**

`libec2` / `libex2`

**Description**

`listen()`이나 `open()`에 포트 `0`을 넘기면 OS가 빈 포트를 고릅니다. 고른 포트는 `localAddress()`로 확인합니다.

**Returns**

주소를 반환합니다.

**Classification**

값. 어느 스레드에서나 사용할 수 있습니다.

**See also**

[`ExServer::localAddress`](ExServer.md#localaddress) · [`ExSockAddr::anyIPv4`](#anyipv4)

## anyIPv4

IPv4 와일드카드 주소 `0.0.0.0`과 포트로 주소를 만듭니다.

**Synopsis**

```cpp
#include <extk2.h>

static ExSockAddr anyIPv4(uint16 port);
```

**Arguments**

- `port` — 호스트 바이트 순서의 포트 번호입니다.

**Library**

`libec2` / `libex2`

**Description**

이 주소로 연 서버는 모든 IPv4 인터페이스에서 연결을 받습니다.

**Returns**

주소를 반환합니다.

**Classification**

값. 어느 스레드에서나 사용할 수 있습니다.

**See also**

[`ExServer::listen`](ExServer.md#listen)

## isValid

주소를 담고 있는지 확인합니다.

**Synopsis**

```cpp
#include <extk2.h>

bool isValid() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

기본 생성한 주소와 `parse()`, `resolve()`, `local()`이 실패해 반환한 주소는 유효하지 않습니다.

**Returns**

주소를 담고 있으면 `true`입니다.

**Classification**

값. 어느 스레드에서나 사용할 수 있습니다.

**See also**

[`ExSockAddr::parse`](#parse)

## getFamily

주소 체계를 반환합니다.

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

열거형을 사용해 OS 소켓 헤더가 `<extk2.h>`에 노출되지 않게 합니다.

**Returns**

주소 체계를 반환합니다. 유효하지 않은 주소는 `Invalid`입니다.

**Classification**

값. 어느 스레드에서나 사용할 수 있습니다.

**See also**

[`ExSockAddr::getPort`](#getport)

## getPort

포트 번호를 반환합니다.

**Synopsis**

```cpp
#include <extk2.h>

uint16 getPort() const noexcept;
```

**Library**

`libec2` / `libex2`

**Description**

호스트 바이트 순서로 반환합니다.

**Returns**

포트를 반환합니다. 로컬 주소와 유효하지 않은 주소는 `0`입니다.

**Classification**

값. 어느 스레드에서나 사용할 수 있습니다.

**See also**

[`ExSockAddr::toString`](#tostring)

## toString

로그와 메시지에 쓸 문자열로 바꿉니다.

**Synopsis**

```cpp
#include <extk2.h>

std::string toString() const;
```

**Library**

`libec2` / `libex2`

**Description**

IPv4는 `127.0.0.1:80`, IPv6는 `[::1]:80`, 로컬 주소는 `unix:/path` 형식입니다.

**Returns**

문자열을 반환합니다. 유효하지 않은 주소는 빈 문자열입니다.

**Classification**

값. 어느 스레드에서나 사용할 수 있습니다.

**See also**

[`ExSocket::peerAddress`](ExSocket.md#peeraddress) · [예제](#examples)

## data

OS 호출에 넘길 원래의 소켓 주소에 접근합니다.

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

- `size` — `setSize()`로 지정할 주소 길이입니다. 바이트 단위이며 `Capacity`를 넘으면 `Capacity`로 제한합니다.

**Library**

`libec2` / `libex2`

**Description**

`data()`는 `size()`바이트의 `sockaddr`를 가리키며, 어떤 소켓 주소 타입에도 맞게 정렬돼 있습니다. `getsockname()` 같은 OS 호출로 값을 채울 때는 `data()`와 `Capacity`를 넘긴 뒤 돌려받은 길이로 `setSize()`를 호출합니다. `setSize()`는 길이를 `Capacity` 이내로 제한합니다.

**Returns**

`data()`는 저장 공간을, `size()`는 주소 길이를 반환합니다. 유효하지 않은 주소의 길이는 `0`입니다.

**Classification**

값. 어느 스레드에서나 사용할 수 있습니다.

**See also**

[`ExSockAddr::isValid`](#isvalid)

## Examples

소켓을 열지 않고 주소를 만들어 출력합니다.

```cpp
#include <extk2.h>
#include <cstdio>

int main() {
    const ExSockAddr v4 = ExSockAddr::parse("192.168.0.10", 502);
    const ExSockAddr v6 = ExSockAddr::parse("::1", 8080);
    const ExSockAddr local = ExSockAddr::local("/tmp/extk.sock");
    const ExSockAddr bad = ExSockAddr::parse("example.com", 80); // 숫자 형식만 받습니다.
    std::printf("%s %s %s\n", v4.toString().c_str(), v6.toString().c_str(),
                local.toString().c_str());
    std::printf("port=%u ipv6=%d valid=%d\n", v4.getPort(),
                v6.getFamily() == ExSockAddr::IPv6, bad.isValid());
    return 0;
}
```

`192.168.0.10:502 [::1]:8080 unix:/tmp/extk.sock`과 `port=502 ipv6=1 valid=0`을 출력합니다.

[이 예제 빌드와 실행](README.md#독립-예제-실행) · [stream.cpp](../../../../libex2/exux/tests/stream.cpp) · [페이지 처음](#exsockaddr-클래스) · [API 색인](README.md)
