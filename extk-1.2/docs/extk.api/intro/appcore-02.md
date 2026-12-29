# [appcore-02] Main Watch와 통신 시험의 구조

[English](en/appcore-02.md)

[전체 목록](README.md) · 게시글 06 · [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=6) · [블로그 원문](https://www.execunix.net/2026/12/exwidget-stl-extk-12.html) · [이전 글](appcore-01.md) · [다음 글](appcore-03.md)

## 개요

[01편](appcore-01.md)의 TCP 자체 시험에서 클라이언트는 먼저 12바이트만 씁니다. 헤더의 절반입니다. 서버가 나머지를 기다리는 동안 같은 스레드에서 클라이언트가 다음 송신을 준비합니다. 한 스레드가 양쪽 일을 어떻게 처리할까요?

이 글에서는 명령 한 줄이 시험 조건으로 바뀌는 지점부터 시작해, 어느 스레드에서 어떤 콜백이 실행되고 결과가 언제 확정되는지 살펴봅니다.

**핵심 요약**

- Main Watch는 `main()`을 실행 중인 메인 스레드에 연결됩니다. `WatchNet` 같은 워커는 초기화할 때 각자 새 스레드를 만듭니다.
- TCP 수신 측은 헤더에서 프레임 길이를 구합니다. 한 번에 도착한 데이터에 두 요청이 섞여 있어도 각각의 본문을 검증할 수 있습니다.
- `samples`가 세는 단위는 시험마다 다릅니다. TCP에서는 응답 한 건, 일괄 게시에서는 완료한 묶음 하나가 표본 한 건입니다.

**목차**

1. [명령 한 줄이 시험이 되기까지](#1-명령-한-줄이-시험이-되기까지)
2. [소켓과 타이머를 맡는 스레드](#2-소켓과-타이머를-맡는-스레드)
3. [TCP 스트림에서 두 프레임 구분하기](#3-tcp-스트림에서-두-프레임-구분하기)
4. [워커가 작업을 마쳤다는 신호](#4-워커가-작업을-마쳤다는-신호)
5. [시간과 오류를 기록하는 기준](#5-시간과-오류를-기록하는-기준)

## 1. 명령 한 줄이 시험이 되기까지

Linux x86-64의 `extk-1.2/`에서 [빌드한 실행 파일](appcore-04.md#1-linux에서-빌드하기)에 두 명령을 차례로 전달해보면 됩니다.

```sh
printf 'selftest tcp --size 16 --count 2 --window 2\npost batch 64 129\nhalt\n' |
    out/dbg/appcore_linux_x64_a.bin
```

`PASS tcp`와 `PASS batch`가 한 줄씩 출력됩니다. 하나의 프로세스에서 두 시험을 실행해도 두 번째 시험의 `tx`와 `rx`는 0에서 다시 시작합니다.

| 단계 | 소스와 함수 | 상태가 유지되는 범위 |
| --- | --- | --- |
| 시작 | [appcore.cpp의 main()](../../../appcore/src/appcore.cpp) | `ExWatch mainWatch`를 만들고 `ExInitProcess()`로 등록합니다. 프로세스가 끝날 때까지 이 객체를 유지합니다. |
| 명령 해석 | [command.cpp의 parse()](../../../appcore/src/command.cpp) | 인자와 기본값을 [Options](../../../appcore/src/testcase.h)에 담습니다. 전체 자체 시험이면 항목별로 조건을 만듭니다. |
| 시험 시작 | [runner.cpp의 execute()](../../../appcore/src/runner.cpp) | `main.init(mainStorage, 0)`과 `main.enter()`를 호출하고 새 `Stats`와 `Run`을 만듭니다. |
| 처리 | [network.cpp](../../../appcore/src/test/network.cpp) · [watch.cpp](../../../appcore/src/test/watch.cpp) | 각 시험이 소켓, 타이머 또는 게시용 저장소를 준비합니다. 기본 TCP 자체 시험은 Main Watch에서, `tcp listen`은 `WatchNet`에서 `Run::process()`를 실행합니다. |
| 결과 출력 | [runner.cpp의 execute()와 summary()](../../../appcore/src/runner.cpp) | 워커가 있으면 종료를 기다립니다. Main Watch에서 `leave()`와 `fini()`를 마친 뒤 판정과 통계를 출력합니다. |
| 종료 | [appcore.cpp의 main()](../../../appcore/src/appcore.cpp) | `halt`로 명령 입력을 끝내고 `ExFiniProcess()`로 프로세스 등록을 해제합니다. |

인자를 붙인 실행, 대화형 입력, `--batch FILE`은 같은 명령 해석기를 사용합니다. 위의 `post batch 64 129`는 `--selftest batch --window 64 --count 129`로 바뀝니다. `--batch FILE`의 `batch`는 여러 명령을 차례로 읽는 실행 방식이고, `--selftest batch`의 `batch`는 `postBatch()`를 검증하는 시험 이름입니다.

인자 없이 실행한 `appcore`에서 `tcp listen <port>`로 서버를 시작하면 표준 입력으로 설정을 바꿀 수 있습니다. 같은 디렉터리에서 아래 명령을 실행해보면 됩니다.

```sh
printf 'tcp listen 0\nset 10 256\nstats\nhalt\n' | out/dbg/appcore_linux_x64_a.bin
```

먼저 `READY tcp` 뒤에 운영체제가 배정한 포트 번호가 나옵니다. [checkConsole()](../../../appcore/src/appcore.cpp)이 `set 10 256`을 읽으면 [setTraffic()](../../../appcore/src/command.cpp)이 초당 목표 패킷 수와 본문 크기를 확인해 저장합니다. `SET tcp 10 256` 다음에 `stats`의 결과로 `pps=10 size=256`이 표시됩니다. [4채널 통신](../../refdoc/ko/app/appdemo.md#connect-4)에서 `appdemo`는 `SET tcp`의 두 값이 보낸 값과 일치하면 요청 간격과 본문 크기를 적용합니다. `stats`는 콘솔에서 설정을 직접 확인할 때 사용합니다.

## 2. 소켓과 타이머를 맡는 스레드

### 2.1. Main Watch와 추가 Watch의 차이

`appcore`가 시작되면 이미 메인 스레드가 `main()`을 실행하고 있습니다. [ExInitProcess()](../../../libex2/excu/exthread.cpp)는 이 스레드의 ID를 `mainWatch`에 기록하고, 스레드 로컬 저장소에 `mainWatch`의 주소를 등록합니다. 이때부터 메인 스레드에서 `ExThread::self()`를 호출하면 Main Watch를 가리킵니다.

[ExWatch::init()](../../../libex2/excu/exwatch.cpp)의 두 번째 인자는 새 스레드에 할당할 스택 크기입니다. `appcore`는 Main Watch와 뒤이어 만드는 워커를 다음과 같이 초기화합니다.

| 구분 | Main Watch | 네트워크 워커 `WatchNet` |
| --- | --- | --- |
| 스레드 연결 | `ExInitProcess(&mainWatch, …)`로 기존 메인 스레드에 연결합니다. | [execute()](../../../appcore/src/runner.cpp)가 [WatchNet](../../../appcore/src/testcase.h) 인스턴스를 만듭니다. |
| 초기화 | `main.init(mainStorage, 0)`으로 메인 스레드에서 입출력과 타이머를 준비합니다. | `worker->init(workerStorage, 4U * 1024U * 1024U)`으로 스택 크기를 4 MiB로 지정해 새 스레드를 시작합니다. |
| 실행 | 메인 스레드에서 `main.enter()`로 잠금을 잡고 이벤트 루프를 실행합니다. | 새 스레드가 `ExWatch::proc()`에 진입해 잠금을 잡고 `IoWorker::process()`를 호출합니다. |
| 종료 | 시험마다 `leave()`와 `fini()`로 정리합니다. 메인 스레드와의 연결은 `ExFiniProcess()`에서 해제합니다. | `worker->fini()`가 스레드의 종료를 기다린 뒤 입출력 자원을 정리합니다. |

`mainStorage`와 `workerStorage`는 각각 별도의 `ExWatch::Storage<WatchNet::IoCapacity>`입니다. 메인 스레드는 시험마다 정적 저장소를 재사용합니다. 워커는 `execute()`가 끝나기 전에 저장소 사용을 마칩니다.

`ExWatch` 객체를 만드는 시점과 스레드를 시작하는 시점은 다릅니다. [일괄 게시 시험](../../../appcore/src/test/watch.cpp)에서 호출하는 `lane.worker.init(8)`도 두 번째 인자에 [기본 스택 크기](../../../libex2/excu/exwatch.h)를 사용하므로 워커마다 새 스레드가 하나씩 생깁니다.

### 2.2. 네 소켓을 처리하는 한 스레드

[Connect 4](../../refdoc/ko/app/appdemo.md#connect-4)를 누르면 `appdemo`가 `appcore` 한 개를 실행하고 표준 입력으로 `tcp listen 0`을 한 번 보냅니다. `appdemo`의 [WatchNet](../../../appdemo/src/watchnet.h)은 `READY tcp`로 받은 같은 포트에 소켓 네 개를 연결합니다.

`appcore`의 [Network::accept()](../../../appcore/src/test/network.cpp)는 연결마다 빈 `Peer`를 하나 골라 [ExServer::accept()](../../../libex2/excu/exsocket.cpp)를 호출합니다. 수락한 네 소켓은 모두 서버 쪽 `WatchNet`의 `IoMux`에 등록됩니다. 이 스레드 하나가 준비된 소켓의 콜백을 차례로 실행합니다. 각 소켓은 수신 중인 헤더, 세션 번호, 순번과 응답 대기열을 따로 관리합니다. 수신 대기 소켓은 별도로 유지합니다.

[WatchNet의 두 상수](../../../appcore/src/testcase.h)는 용도가 다릅니다. `IoCapacity`는 이벤트를 감시할 공간 64칸을 정합니다. 여기에는 깨우기 이벤트와 수신 대기 소켓도 들어갑니다. `MaxTcpPeers`는 동시에 수락해 유지할 TCP 연결 수를 정합니다. 현재 값은 16개이고, `Connect 4`에서 이 중 네 자리를 사용합니다.

### 2.3. 시험별 스레드 배정

기본 TCP 자체 시험에서는 Main Watch에 수신 대기 소켓, 클라이언트 소켓, 서버가 수락한 소켓과 타이머를 등록합니다.

콜백은 준비된 바이트를 처리하고 이벤트 루프로 돌아갑니다. 헤더가 모자란 상태에서 같은 콜백이 나머지가 올 때까지 기다리면 그 스레드가 클라이언트의 송신 타이머를 처리할 수 없습니다. 프레임이 완성되기 전에는 [프레임 길이를 판별하는 콜백](../../refdoc/ko/api/ExStream.md#linkframer)이 다음 입력을 기다리도록 제어를 돌려줍니다.

| 실행 조건 | Main Watch | 워커 |
| --- | --- | --- |
| `--selftest tcp` | 접속, 송신, 응답, 검증을 모두 처리합니다. | 사용하지 않습니다. |
| `--selftest tcp --workers 1` | 워커가 완료를 알릴 때까지 이벤트 루프를 실행합니다. | 한 워커가 양쪽 소켓과 타이머를 모두 맡습니다. |
| `tcp listen 0` | `WatchNet`이 종료를 알릴 때까지 이벤트 루프를 실행합니다. | `WatchNet` 하나가 수신 대기 소켓과 모든 연결 소켓을 처리합니다. |
| `--selftest batch --workers 2` | 작업을 배정하고 완료 통지를 받습니다. | 워커 둘이 각자 받은 묶음을 순서대로 처리합니다. |

`--server --test tcp`도 기본값은 워커 한 개입니다. `--workers 0`을 지정하면 Main Watch가 서버 소켓을 맡습니다. `--selftest tcp --workers 1`에서는 클라이언트와 서버가 같은 워커에 있습니다. 실제로 서로 다른 프로세스에 나누려면 [01편의 서버·클라이언트 구성](appcore-01.md#3-상대편을-고르는-방법)을 사용하면 됩니다.

## 3. TCP 스트림에서 두 프레임 구분하기

[Network::sendRequests()](../../../appcore/src/test/network.cpp)는 TCP 자체 시험의 첫 요청에서 24바이트 헤더의 앞 12바이트만 먼저 씁니다. 서버가 불완전한 헤더를 확인한 뒤에야 나머지 전송을 예약합니다. 두 번 연속으로 쓰면 운영체제가 하나로 합쳐 전달할 수 있기 때문입니다.

![첫 쓰기에서 헤더 앞 12바이트를 전송합니다. 두 번째 쓰기에서 첫 요청의 나머지 28바이트와 다음 요청 40바이트를 보냅니다. 서버가 구분한 프레임은 각각 40바이트입니다.](img/appcore-02-01-tcp-frames.svg)

### 3.1. 헤더에서 길이 읽기

[protocol.h](../../../appcore/src/protocol.h)의 `encode()`와 `decode()`는 정수를 상위 바이트부터 기록하고 읽습니다. 아래 오프셋은 프레임 첫 바이트를 0으로 셉니다.

| 오프셋 | 크기 | 용도 |
| --- | --- | --- |
| 0~1 | 2바이트 | 식별 문자 `EX` |
| 2 | 1바이트 | 버전 1 |
| 3 | 1바이트 | 요청 1, 응답 2 |
| 4~7 | 4바이트 | 본문 길이 1~4,096바이트, [TCP 부하 시험](../../refdoc/ko/app/appdemo.md#stress-test)에서는 최대 65,536바이트 |
| 8~11 | 4바이트 | 세션 안에서 1부터 증가하는 순번 |
| 12~15 | 4바이트 | 세션 번호 |
| 16~23 | 8바이트 | 요청자가 기록한 단조 시각(µs) |


콘솔 부하 시험에서는 본문만으로 입력 원형 버퍼 전체를 차지하는 64 KiB 요청도 받습니다. 이 모드에서는 서버가 24바이트 헤더를 먼저 소비하고 헤더 값을 보관한 채 본문을 기다립니다.
`Network::frame()`은 헤더 전체가 들어오면 `peek()`로 내용을 꺼내 봅니다. 이때 입력 위치는 그대로입니다. 헤더가 유효하면 `packet->length`에 헤더와 본문을 합친 길이를 적습니다. 본문이 16바이트일 때 `ExStream`은 40바이트가 모인 다음에 `Readable`을 전달합니다.

### 3.2. 쓰기 두 번과 프레임 두 건

첫 요청에서 남은 양은 헤더 뒷부분 12바이트와 본문 16바이트를 합친 28바이트입니다. `--window 2`이고 요청 간격이 0이면 여기에 두 번째 요청 40바이트를 붙여 한 번에 68바이트를 씁니다.

수신 버퍼에 총 80바이트가 모였다면 `Network::read()`가 앞 40바이트를 읽은 뒤 다음 헤더가 맨 앞에 남습니다. 두 번째 요청의 일부만 도착했다면 나머지가 들어올 때까지 그 부분을 보관합니다. 어느 경우에도 첫 요청은 40번째 바이트에서 끝납니다.

### 3.3. 응답 확인과 재접속

`Network::request()`는 요청을 확인하고 종류를 응답으로 바꿔 대기열에 넣습니다. `drainReplies()`는 보낼 시각이 된 응답을 인코딩해 전송합니다. 본문은 세션 번호, 순번과 바이트 위치로 계산한 패턴입니다. 양쪽에서 이 패턴을 검사하므로 길이는 맞아도 값이 달라진 프레임을 가려낼 수 있습니다.

클라이언트와 `appdemo`는 [`RequestWindow`](../../../appcore/src/protocol.h)를 함께 사용합니다. 전송을 수락한 요청마다 64칸 중 한 칸을 씁니다. `acknowledge()`는 세션, 순번, 본문 길이, 요청 시각과 기한을 검사합니다. TCP는 응답 순서를 지켜야 합니다. UDP에서는 뒤의 응답이 먼저 와도 앞의 빈 순번을 채울 때까지 그 칸을 유지합니다. 나중 응답이 가장 오래된 요청의 기한을 늦출 수 없습니다. 재접속하면 세션이 바뀌므로 순번이 같아도 이전 연결의 응답을 새 요청의 결과로 받지 않습니다.

![본문이 16바이트인 요청과 응답은 각각 40바이트입니다. 클라이언트가 Ticket에 기록한 시각과 응답의 요청 시각을 대조하고 경과 시간을 표본으로 기록합니다.](img/appcore-02-02-tcp-roundtrip.svg)

그림의 두 열은 클라이언트와 서버 소켓을 구분합니다. 기본 자체 시험에서는 Main Watch가 양쪽 콜백을 모두 실행합니다. 서버가 요청 시각을 그대로 돌려주므로 클라이언트는 자신의 시계만으로 왕복 시간을 구할 수 있습니다. [receiveReply()](../../../appcore/src/test/network.cpp)가 기한 안에 응답을 확인하면 `rx`를 늘리고 [Stats::sample()](../../../appcore/src/stats.cpp)에 경과 시간을 마이크로초 단위로 넘깁니다.

Linux x86-64의 `extk-1.2/`에서 같은 작업을 한 세션 더 실행해보면 됩니다.

```sh
out/dbg/appcore_linux_x64_a.bin --selftest tcp --size 16 --count 2 --window 2 --reconnect 1
```

새 연결의 순번은 1부터 다시 시작합니다. 누적 결과는 `tx=4 rx=4`, `tx_bytes=160 rx_bytes=160`, `reconnects=1`입니다. 첫 헤더를 나누는 시험은 최초 연결에서 한 번만 실행합니다.

## 4. 워커가 작업을 마쳤다는 신호

첫 절의 일괄 게시 결과에는 `tx=129 rx=129`와 `samples=3`이 함께 나옵니다. [Exchange::send()](../../../appcore/src/test/watch.cpp)가 129건을 64건, 64건, 1건으로 나눠 세 묶음을 만들었기 때문입니다.

### 4.1. 작업 배열을 다시 쓰는 시점

![워커 A와 B에 64건씩 게시한 뒤 B의 완료 통지가 먼저 도착한 예입니다. B에 마지막 한 건을 게시하면 세 묶음으로 총 129건을 처리합니다.](img/appcore-02-03-batch.svg)

`post`와 `batch`의 기본 워커 수는 둘입니다. 그림에서 A와 B는 처음 두 묶음을 받은 순서로 붙인 이름입니다. A의 완료 통지를 먼저 처리하면 마지막 값 128은 A의 배열에 씁니다.

1. Main Watch가 [ExWatchGroup::acquire()](../../refdoc/ko/api/ExWatch.md#exwatchgroup)로 워커를 고르고 그 워커의 작업 비용을 1만큼 늘립니다.
2. 워커별 배열에 값을 채우고 [postBatch()](../../refdoc/ko/api/ExWatch.md#post)로 콜백과 데이터 주소를 게시합니다. 큐의 빈칸이 모자라면 묶음 전체를 거절합니다.
3. 워커는 순서대로 값을 검사합니다. 마지막 항목까지 확인한 뒤 Main Watch에 완료 통지를 한 건 게시합니다.
4. `onReceipt()`가 완료 통지를 받으면 비용을 반납하고 표본 한 건을 기록합니다. 그때부터 그 워커의 배열을 다음 묶음에 쓸 수 있습니다.

`postBatch()`가 성공한 직후 송신자가 배열을 덮어쓰면 수신자가 바뀐 값을 읽을 수 있습니다. `appcore`가 워커마다 별도 배열을 두고 완료 통지를 기다리는 이유입니다.

### 4.2. Main Watch와 워커의 뮤텍스 잠금 순서

Main Watch와 워커는 각각 자기 [ExMutex](../../../libex2/excu/exwatch.h)를 사용합니다. 아래 그림은 워커가 대기할 때 Main Watch가 작업 한 묶음을 게시하는 과정입니다. 각 스레드의 동작을 위에서 아래로 따라가면 됩니다. 가로 화살표는 큐를 통해 전달되는 작업과 완료 통지를 나타냅니다. `leave()`와 `enter()` 사이의 운영체제별 동작은 [03편의 입출력 대기 순서](appcore-03.md#33-입출력을-기다리는-동안의-잠금-순서)에서 확인하면 됩니다.

![Main Watch는 자기 잠금을 유지한 채 워커 큐에 게시합니다. 워커는 자기 잠금을 다시 잡고 작업을 검사한 뒤 완료 통지를 게시합니다. Main Watch는 자기 잠금을 다시 잡고 통지를 처리합니다.](img/appcore-02-04-lock-order.svg)

[postBatch()와 post()](../../../libex2/excu/exwatch.cpp)는 수신 워치의 뮤텍스를 잡지 않습니다. 큐에 필요한 칸을 원자 연산으로 확보하고 콜백과 데이터 주소를 기록한 뒤 수신 측에 알립니다. 수신 스레드가 이미 실행 중이면 게시 함수가 반환되기 전에 콜백을 시작할 수도 있습니다.

[drainPosts()](../../../libex2/excu/exwatch.cpp)는 큐에서 항목을 복사하고 **콜백을 부르기 전에 큐의 칸을 반환합니다.** 워커는 복사한 주소로 `Lane::values`의 값을 읽습니다. [onReceipt()](../../../appcore/src/test/watch.cpp)가 마지막 항목까지 처리됐는지 확인해야 배열을 다시 쓸 수 있습니다. 이때 `group.release()`가 줄이는 값은 워커에 배정한 작업 비용입니다.

시험을 중단해 완료 통지를 받지 못해도 `Exchange::run()`은 워커의 `fini()`로 스레드가 끝날 때까지 기다린 뒤 배열을 정리합니다. 워커는 Main Watch의 뮤텍스를 잡지 않고 종료할 수 있습니다. 종료 경로를 변경할 때는 `join()`을 호출한 쪽이 워커의 종료에 필요한 잠금을 쥐고 있지 않은지 확인해주세요.

## 5. 시간과 오류를 기록하는 기준

[Stats::sample()](../../../appcore/src/stats.cpp)은 표본마다 최솟값, 누적 시간, 최댓값과 구간별 개수를 갱신합니다. `p99_upper_us`는 99백분위 표본이 속한 구간의 상한과 관측 최댓값 중 작은 값입니다. 모든 표본을 저장하지 않아도 긴 시험에서 지연 분포를 살펴볼 수 있습니다.

| 시험 | 시간 표본 한 건 | 건수와 비교하는 방법 |
| --- | --- | --- |
| `tcp`, `udp` 클라이언트 | 요청을 만든 시각부터 응답을 검증할 때까지 | 모든 응답을 확인하면 `samples`와 `rx`가 같습니다. |
| `post`, `batch` | 한 묶음의 게시 시작부터 완료 통지를 받을 때까지 | `rx`는 항목 수이고 `samples`는 묶음 수입니다. |
| `timer` | 예약한 만료 시각부터 콜백에 들어올 때까지 | `--timers 3 --count 5`이면 표본은 15건입니다. |

`--timeout`은 접속이나 응답처럼 개별 통신을 기다리는 시간에 적용합니다. `--deadline`은 한 시험 전체에 적용합니다. 둘 다 단위는 ms입니다. 시간 초과가 발생하면 `timeout`과 `errors`가 함께 증가할 수 있으므로 두 값을 더해 실패 건수로 해석하면 같은 사건을 두 번 세게 됩니다.

## 마치며

TCP에서는 헤더에서 계산한 프레임 길이만큼 데이터가 모여야 요청 한 건을 복원할 수 있습니다. 일괄 게시에서는 워커가 완료를 알려야 그 묶음의 저장소를 다시 쓸 수 있습니다. 두 시험 모두 한 번의 입출력이나 게시가 끝난 뒤에도 데이터를 보관해야 하는 이유가 여기에 있습니다.

다음 글에서는 `ExWatch`, `ExDatagram`과 `ExTimer`로 직접 클라이언트를 만들어 `appcore` 서버의 응답을 확인합니다. 읽어 주셔서 감사합니다.

## 참고

- [appcore 상세 설계서](../../../appcore/SDD.md)
- [TCP 요청 한 건의 왕복 코드 해설](../../refdoc/ko/app/appcore-01.md)
- [ExWatch 이벤트 루프와 플랫폼별 대기](libec2-03.md) · [ExTimer와 ExEvCnt로 작업 스레드 연결하기](libec2-04.md)
