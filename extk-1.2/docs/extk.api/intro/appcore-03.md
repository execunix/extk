# [appcore-03] libec2 API로 UDP 클라이언트 만들기

[English](en/appcore-03.md)

[전체 목록](README.md) · 게시글 07 · [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=7) · [블로그 원문](https://www.execunix.net/2026/12/extk-mkcore-confsdk-confx11y-extk-12.html) · [이전 글](appcore-02.md) · [다음 글](appcore-04.md)

## 개요

이번에는 `appcore`를 서버로 쓰고 클라이언트를 직접 만들어봅니다. 클라이언트는 본문이 16바이트인 요청을 한 번 보냅니다. 1초 안에 올바른 응답이 오면 `PASS UDP reply (16-byte payload)`를 출력합니다. 응답이 없으면 `UDP timeout`을 출력하고 종료합니다.

예제의 통신과 시간 처리는 [libec2](../../../libex2/CORE.md)가 맡습니다. 서버가 알아볼 수 있는 요청을 만들기 위해 `appcore`의 [protocol.h](../../../appcore/src/protocol.h)를 함께 사용합니다. `core::Header`에 시험용 헤더 값을 담고 `core::encode()`로 전송할 프레임을 만듭니다.

**핵심 요약**

- `ExWatch::init(8, 0)`으로 현재 스레드에서 UDP 입력과 타이머 만료를 함께 처리할 수 있습니다.
- `sendTo()`가 반환한 길이로 송신 성공 여부를 판단합니다. `Readable` 콜백에서는 `receiveFrom()`으로 받은 응답의 출발지 주소와 내용을 확인합니다.
- 응답과 타이머 콜백이 같은 만료 시각을 기준으로 판단하므로 뒤늦게 도착한 응답을 성공으로 집계하지 않습니다.

**목차**

1. [API 호출 순서](#1-api-호출-순서)
2. [요청 한 건을 보내는 전체 코드](#2-요청-한-건을-보내는-전체-코드)
3. [수신과 시간 초과 판정](#3-수신과-시간-초과-판정)
4. [정상 응답과 응답 생략 비교하기](#4-정상-응답과-응답-생략-비교하기)
5. [다른 통신 방식에 적용하기](#5-다른-통신-방식에-적용하기)

## 1. API 호출 순서

응답을 받을 객체와 타이머를 먼저 준비한 뒤 요청을 보냅니다. `watch.process()`를 호출하면 Main Watch가 운영체제에서 통지한 입력과 만료된 타이머를 처리합니다. 응답을 기다리는 동안 앱 코드에서 소켓을 반복해서 읽을 필요가 없습니다.

| 단계 | 호출 | 확인할 사항 |
| --- | --- | --- |
| 프로세스 등록 | `ExModule::init()` | `main()`에서 만든 `ExWatch`를 Main Watch로 등록합니다. |
| Main Watch 준비 | [init()](../../refdoc/ko/api/ExWatch.md#init) · [enter()](../../refdoc/ko/api/ExWatch.md#enter) | 첫 인자 8은 내부 감시 항목을 포함한 입출력 감시 용량입니다. 두 번째 인자가 0이면 현재 스레드를 사용합니다. |
| 수신 준비 | [linkFramerDirect()](../../refdoc/ko/api/ExStream.md#linkframer) · [linkDirect()](../../refdoc/ko/api/ExIoHandle.md#link) · [open()](../../refdoc/ko/api/ExDatagram.md#open) | 데이터그램을 구분할 함수와 이벤트를 받을 함수를 연결한 다음 로컬 주소에 바인드합니다. |
| 송신 | [ExTimer::start()](../../refdoc/ko/api/ExTimer.md#start) · [sendTo()](../../refdoc/ko/api/ExDatagram.md#sendto) | 만료 시각을 기록하고 타이머를 시작합니다. 보낸 길이는 헤더를 포함해 40바이트여야 합니다. |
| 완료 | [receiveFrom()](../../refdoc/ko/api/ExDatagram.md#receivefrom) · [setHalt()](../../refdoc/ko/api/ExWatch.md#sethalt) | 응답이나 시간 초과로 결과를 정하면 소켓을 닫고 루프 종료를 요청합니다. |
| 정리 | [leave()](../../refdoc/ko/api/ExWatch.md#leave) · [fini()](../../refdoc/ko/api/ExWatch.md#fini) · `ExModule::fini()` | Main Watch에 등록한 객체부터 정리하고 마지막에 프로세스 등록을 해제합니다. |

## 2. 요청 한 건을 보내는 전체 코드

[04편](appcore-04.md)에서 `appcore`를 빌드한 뒤 다음 코드를 `extk-1.2/out/udp_once.cpp`에 저장해주세요. `<excu2.h>`를 첫 EXTK 헤더로 포함합니다. `protocol.h`는 컴파일할 때 `-Iappcore/src`로 찾습니다.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <excu2.h>
#include "protocol.h"
#include <cstdio>
#include <cstring>

struct UdpOnce {
    ExWatch& watch;
    ExDatagram udp;
    ExTimer timer;
    const ExSockAddr server = ExSockAddr::loopback(5001);
    core::Header request{core::Kind::Request, 16, 1, 1, 0};
    uint64 deadline = 0;
    int status = 1;

    explicit UdpOnce(ExWatch& owner) : watch(owner) {}

    uint32 finish(int code, const char* message) {
        status = code;
        std::puts(message);
        udp.close();
        watch.setHalt();
        return Ex_Continue;
    }

    uint32 frame(ExStream*, ExIoPacket* packet) {
        packet->length = packet->available; // One frame per datagram.
        return Ex_Continue;
    }

    uint32 onIo(ExDatagram*, const ExIoEvent* event) {
        if (event->type != ExIoEvent::Readable) return finish(1, "UDP error");
        if (core::measurementTick() >= deadline) return finish(2, "UDP timeout");
        uint8_t data[core::MaxFrame];
        core::Header reply{};
        ExSockAddr from;
        const size_t n = event->size;
        if (n != core::HeaderSize + request.size ||
            udp.receiveFrom(data, sizeof data, &from) != static_cast<int64>(n) ||
            from.size() != server.size() || std::memcmp(from.data(), server.data(), from.size()) ||
            !core::decode(data, n, reply) || !core::verify(data, n, reply) ||
            reply.kind != core::Kind::Reply || reply.size != request.size ||
            reply.seq != request.seq || reply.session != request.session ||
            reply.stamp != request.stamp)
            return finish(1, "Invalid UDP reply");
        return finish(0, "PASS UDP reply (16-byte payload)");
    }

    uint32 onTimer(ExTimer*, ExCbInfo*) {
        const uint32 left = core::remainingMs(deadline, core::measurementTick());
        if (!left) return finish(2, "UDP timeout");
        timer.start(left); // ExTimer can wake before the exact deadline.
        return Ex_Continue;
    }

    int run() {
        if (!udp.linkFramerDirect(this, &UdpOnce::frame) ||
            !udp.linkDirect(this, &UdpOnce::onIo) ||
            !udp.open(&watch, ExSockAddr::loopback(0))) return 1;
        timer.init(&watch, this, &UdpOnce::onTimer);
        request.stamp = core::measurementTick();
        deadline = request.stamp + 1000000;
        timer.start(1000);
        uint8_t data[core::MaxFrame];
        const size_t n = core::encode(data, request);
        if (!timer.isActive() || !n || udp.sendTo(data, n, server) != static_cast<int64>(n))
            return 1;
        watch.process();
        return status;
    }
};

int main(int argc, char** argv) {
    ExWatch watch("Main");
    if (!ExModule::init(&watch, argc > 0 ? argv[0] : "")) return 1;
    int result = 1;
    if (watch.init(8, 0) && watch.enter()) {
        result = UdpOnce(watch).run(); // Destroy the timer and socket before leave().
        if (!watch.leave()) result = 1;
    }
    if (!watch.fini()) result = 1;
    ExModule::fini();
    return result;
}
```

`ExSockAddr::loopback(5001)`은 서버가 대기하는 주소입니다. 반면 `udp.open()`에 넘긴 `loopback(0)`은 클라이언트가 사용할 로컬 포트를 운영체제에 맡깁니다. 같은 PC에서 실행해도 두 프로그램이 같은 포트를 차지하지 않습니다.

`linkDirect()`와 `linkFramerDirect()`에 전달한 `this`는 콜백을 실행할 때까지 유효해야 합니다. 위 코드에서 임시 객체 `UdpOnce(watch)`는 `run()`이 반환된 문장의 끝에서 소멸합니다. 그 안의 타이머와 소켓도 `watch.leave()`를 호출하기 전에 정리됩니다. 이 코드를 별도 워커에서 실행하도록 바꾸면 워커가 끝날 때까지 콜백 수신 객체와 저장소를 유지해야 합니다.

## 3. 수신과 시간 초과 판정

![요청을 보낸 뒤 Readable 콜백과 타이머 콜백이 같은 만료 시각을 검사합니다. 정상 응답은 0, 잘못된 응답은 1, 시간 초과는 2를 반환합니다.](img/appcore-03-01-udp-callbacks.svg)

### 3.1. 응답의 출처와 내용

UDP에서는 데이터그램 경계가 유지됩니다. `frame()`은 이번 데이터그램에 들어온 바이트 전체를 한 프레임으로 지정합니다. `onIo()`에서 이벤트 종류가 `Readable`이면 다음 순서로 검사합니다.

1. `event->size`가 예상한 40바이트인지 확인합니다.
2. `receiveFrom()`으로 데이터를 꺼내고 송신자 주소와 포트를 서버 주소와 대조합니다.
3. `decode()`로 헤더를 읽고 `verify()`로 길이와 본문 패턴을 검사합니다.
4. 응답 종류가 `Reply`인지, 본문 크기와 순번, 세션 번호, 요청 시각이 송신 값과 같은지 확인합니다.

`receiveFrom()`은 현재 전달 중인 데이터그램을 꺼냅니다. 수신 버퍼가 작으면 담지 못한 부분을 버립니다. 이 예제에서는 [최대 프레임](../../../appcore/src/protocol.h) 크기의 배열을 사용합니다. 요청을 그대로 돌려보내는 단순 에코 서버는 4단계에서 `Request`와 `Reply`가 달라 `Invalid UDP reply`가 나옵니다.

### 3.2. 두 콜백이 같은 시각을 확인하는 이유

`core::measurementTick()`의 단위는 µs이고 `timer.start()`의 인자는 ms입니다. 그래서 `deadline`에는 요청 시각에 1,000,000을 더하고 타이머에는 1,000을 전달합니다.

타이머가 목표 시각보다 조금 일찍 호출되면 `remainingMs()`가 남은 시간을 밀리초 단위로 올림합니다. `onTimer()`는 그만큼 더 기다립니다. 만료 시각이 지난 뒤에는 소켓 콜백이 먼저 호출될 수도 있습니다. 이때도 `onIo()`가 같은 `deadline`을 확인해 `UDP timeout`을 출력하고 종료 상태를 2로 기록합니다.

`finish()`의 `Ex_Continue`는 콜백이 Main Watch에 돌려주는 값입니다. 프로세스의 종료 상태는 `status`에 기록하고 `run()`을 거쳐 `main()`에서 반환합니다.

### 3.3. 입출력을 기다리는 동안의 잠금 순서

`main()`에서 `watch.enter()`를 한 번 호출해 잠금을 잡고 `watch.process()`를 실행합니다. 바로 전달할 입출력 이벤트가 없으면 Main Watch는 뮤텍스를 풀고 운영체제의 대기 함수를 호출합니다. 대기에서 돌아오면 뮤텍스를 다시 잡고 콜백을 실행합니다.

![Linux에서는 Main Watch의 잠금을 풀고 대기한 뒤 다시 잡습니다. Windows에서는 snapshot을 먼저 잠그고 Main Watch의 잠금을 풉니다. 대기 후에는 snapshot을 풀고 Main Watch를 다시 잠급니다.](img/appcore-03-02-io-locks.svg)

[Linux의 invoke()](../../../libex2/excu/exwatch.cpp)는 대기에서 돌아오면 등록이 여전히 유효한지 확인합니다. [Windows의 waitReady()](../../../libex2/excu/exwatch_w32.cpp)는 별도 잠금 `snapshot`(`SRWLOCK`)으로 대기 중인 핸들 목록을 보호합니다.

Windows에서 한 스레드가 대기하는 동안 다른 스레드가 `ioDel()`로 등록을 지울 때는 잠금을 푸는 순서가 중요합니다. `ioDel()`을 호출한 스레드는 Main Watch의 뮤텍스를 잡고 대기 스레드를 깨운 뒤 `snapshot`이 풀리기를 기다립니다. 대기 스레드가 **`snapshot`을 먼저 풀고 Main Watch의 뮤텍스를 다시 잡아야** 두 스레드가 서로 기다리지 않습니다. 그 사이에 같은 칸을 다른 핸들이 사용하면 등록 세대 번호가 달라져 이전 이벤트를 건너뜁니다.

이 예제의 `onIo()`와 `onTimer()`는 모두 Main Watch의 뮤텍스를 잡은 상태에서 실행됩니다. 콜백 안에서 다른 콜백이 끝날 때까지 기다리면 같은 스레드가 후속 이벤트를 처리할 수 없습니다.

## 4. 정상 응답과 응답 생략 비교하기

Linux x86-64에서 두 터미널 모두 `extk-1.2/`로 이동해주세요. [04편의 예제 빌드](appcore-04.md#3-udp-예제-컴파일과-링크)를 마쳤다면 첫 번째 터미널에서 다음 명령으로 서버를 시작합니다.

```sh
out/dbg/appcore_linux_x64_a.bin --server --test udp --port 5001 --count 1
```

`READY udp 5001`이 나오면 두 번째 터미널에서 클라이언트를 실행합니다. `echo $?`는 바로 앞 프로그램의 종료 상태를 표시합니다.

```sh
out/udp_once
echo $?
```

서버가 요청 한 건을 처리하면 양쪽 프로그램이 종료됩니다. 같은 순서로 시험하되 이번에는 첫 번째 터미널의 서버 명령에 `--skip-every 1`을 추가해주세요.

```sh
out/dbg/appcore_linux_x64_a.bin --server --test udp --port 5001 --count 1 --skip-every 1
```

다시 `READY`를 확인하고 두 번째 터미널에서 `out/udp_once`와 `echo $?`를 실행하면 됩니다.

| 서버 조건 | 서버가 기록한 건수 | 예제 클라이언트의 출력 | 종료 상태 |
| --- | --- | --- | --- |
| 정상 응답 | `tx=1 rx=1` | `PASS UDP reply (16-byte payload)` | 0 |
| 모든 응답 생략 | `tx=0 rx=1` | `UDP timeout` | 2 |

위 종료 상태는 이 글에서 작성한 `udp_once`가 정한 값입니다. [appcore의 종료 상태](../../refdoc/ko/app/appcore.md#exit-status)에서 2는 명령이나 입력 파일 오류를 뜻합니다. 두 프로그램을 셸에서 자동으로 시험할 때는 각각의 기준을 적용해주세요.

## 5. 다른 통신 방식에 적용하기

`sendTo()`는 데이터그램을 즉시 보내고 성공하면 바이트 수를 반환합니다. 송신에 실패해 `-1`을 반환하면 예제도 실패로 끝납니다. 송신 대기열이 필요하면 [appcore의 네트워크 시험](../../../appcore/src/test/network.cpp)처럼 `setPeer()`로 목적지를 정하고 `write()`로 송신을 요청할 수 있습니다. 이때는 출력 큐가 가득 찬 상황과 `Drained` 통지를 모두 처리해야 합니다.

TCP나 직렬 포트에서는 수신한 바이트 수만으로 메시지 경계를 알 수 없습니다. [02편의 프레임 복원](appcore-02.md#3-tcp-스트림에서-두-프레임-구분하기)처럼 헤더 길이만큼 모일 때까지 기다리고 본문 길이를 검사한 뒤 전체 프레임 크기를 지정합니다. [직렬 통신 예제](../../../appcore/src/test/device.cpp)에서도 같은 헤더를 사용합니다.

## 마치며

UDP 응답은 내용과 도착 시각을 모두 확인해야 합니다. 소켓 콜백과 타이머 콜백이 같은 만료 시각을 기준으로 삼으면 어느 쪽이 먼저 실행되더라도 늦은 응답을 가려낼 수 있습니다. 요청마다 제한 시간이 있는 장치 프로그램에도 이 방식을 적용할 수 있습니다.

다음 글에서는 Linux와 Windows에서 코어와 시험 프로그램을 빌드하고, 방금 작성한 예제를 같은 정적 라이브러리와 링크합니다. 읽어 주셔서 감사합니다.

## 참고

- [ExDatagram](../../refdoc/ko/api/ExDatagram.md) · [ExStream](../../refdoc/ko/api/ExStream.md) · [ExTimer](../../refdoc/ko/api/ExTimer.md)
- [ExCallback의 구조와 호출 순서](libec2-02.md)
- [Main Watch 초기화와 실행 구간](../../../libex2/CORE.md#초기화와-실행-구간-분리)
- [appcore의 통신 프레임](../../../appcore/src/protocol.h)
