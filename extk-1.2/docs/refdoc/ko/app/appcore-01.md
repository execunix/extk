# appcore 01 · TCP 요청 한 건의 왕복

[appcore](appcore.md) · [앱 색인](README.md) · [English](../../en/app/appcore-01.md)

## 개요

`appcore`로 TCP 요청 한 건을 보내면 결과에 `tx=1 rx=1`과 `samples=1`이 표시됩니다. 각 값이 언제 증가하는지 코드에서 확인합니다. 서버와 클라이언트가 한 프로세스에서 실행되므로 별도 장치나 GUI가 필요하지 않습니다.

**핵심 요약**

- 자체 시험에서는 Main Watch 하나가 TCP 연결의 양 끝을 모두 처리합니다. 송수신 건수는 클라이언트에서만 집계합니다.
- 수신 측은 24바이트 헤더에서 본문 길이를 읽고 프레임 전체가 도착할 때까지 기다립니다. 쓰기 횟수와 수신 건수는 다를 수 있습니다.
- 클라이언트는 세션, 순번, 시각과 본문을 검증한 응답만 왕복 시간 표본으로 기록합니다.

## 실습 결과 읽기

Linux x86-64의 `extk-1.2/`에서 다음 명령을 실행해주세요.

```sh
make appcore
out/dbg/appcore_linux_x64_a.bin --selftest tcp --count 1 --size 256
```

성공하면 `PASS tcp tx=1 rx=1 tx_bytes=280 rx_bytes=280`으로 시작하는 줄이 나옵니다. 본문 256바이트와 헤더 24바이트를 합한 값이 280입니다. 같은 줄에서 `samples=1`, `timeout=0`, `errors=0`을 확인하면 됩니다.

## 연결에서 응답까지

[진입점](../../../../appcore/src/appcore.cpp)은 `ExInitProcess()`로 Main Watch를 등록합니다. [실행기](../../../../appcore/src/runner.cpp)는 현재 스레드에서 워치를 초기화하고 [runNetwork()](../../../../appcore/src/test/network.cpp)를 호출합니다.

| 단계 | 처리 |
| --- | --- |
| 1. 연결 | `Network::listen()`이 루프백 주소의 포트 0으로 수신을 시작합니다. `connect()`가 운영체제에서 지정한 포트에 연결하고 서버는 `accept()`로 연결을 받습니다. |
| 2. 송신 | 클라이언트가 `Opened`를 받으면 `sendRequests()`가 첫 요청의 헤더 중 12바이트만 먼저 보냅니다. |
| 3. 수신 | 서버의 `frame()`이 불완전한 헤더를 확인하면 타이머가 나머지 전송을 예약합니다. 헤더가 완성되면 프레임 길이를 280으로 지정하고 [ExStream](../api/ExStream.md)이 전체 프레임을 받은 뒤 `Readable`을 전달합니다. |
| 4. 응답 | `request()`가 순번을 확인하고 `drainReplies()`가 응답을 보냅니다. [프레임 형식](../../../../appcore/src/protocol.h)에서 요청 종류만 응답으로 바뀝니다. |
| 5. 검증 | `receiveReply()`가 요청과 응답을 대조하고 클라이언트의 현재 시각에서 요청 시각을 빼서 [왕복 시간](../../../../appcore/src/stats.cpp)을 기록합니다. |

[RequestWindow](../../../../appcore/src/protocol.h)는 응답의 세션, 순번, 본문 크기와 송신 시각을 미확인 요청과 대조합니다. 재접속 뒤에는 순번이 다시 1부터 시작해도 이전 세션의 응답을 거부합니다. [appdemo의 CoreClient](../../../../appdemo/src/coreclient.h)도 같은 검사를 거칩니다.

마지막 응답을 확인하면 클라이언트가 소켓을 닫습니다. 서버에서 `Closed`를 확인하면 `nextSession()`이 자체 시험을 마칩니다. 실행기는 워치 정리를 마치고 결과를 출력합니다.

[appdemo의 4채널 통신](appdemo.md#connect-4)에서는 서버 프로세스 하나가 같은 포트에서 연결 네 개를 받습니다. 서버의 [WatchNet](appcore.md#tcp-동시-접속)이 소켓 네 개를 `IoMux`에 등록하고 [`set` 명령](appcore.md#controls)으로 받은 본문 크기를 모든 연결에 적용합니다. 예를 들어 서버가 `SET tcp 10 256`을 출력한 뒤에는 [`request()`](../../../../appcore/src/test/network.cpp)가 순번을 확인하기 전에 본문 크기가 256바이트인지 검사합니다. 헤더를 포함한 프레임 크기는 위 자체 시험과 같은 280바이트입니다.

## 한 번에 두 건 보내기

같은 Linux x86-64 환경에서 `extk-1.2/`로 이동한 뒤 응답을 동시에 기다릴 수 있는 요청 수를 2건으로 늘려보면 됩니다.

```sh
out/dbg/appcore_linux_x64_a.bin --selftest tcp --count 2 --size 256 --window 2
```

첫 요청의 나머지 268바이트와 두 번째 요청 280바이트를 한 번의 `write()`로 보냅니다. TCP가 데이터를 어떻게 나눠 전달하더라도 서버는 두 프레임을 구분해야 합니다. `tx=2 rx=2`와 `tx_bytes=560 rx_bytes=560`이 나오면 두 요청의 응답까지 확인한 것입니다.

## 마치며

자체 시험에서는 TCP가 데이터를 나누거나 합쳐서 전달해도 서버가 프레임을 구분하고 클라이언트가 각 응답을 검증하는지 확인할 수 있습니다. 서버가 응답을 늦출 때 왕복 시간이 어떻게 달라지는지는 [두 프로세스 실행 예제](appcore.md#examples)에서 확인하면 됩니다. 읽어 주셔서 감사합니다.

[앱 색인](README.md) · [앱 목차](appcore.md) · [앱 색인](README.md)
