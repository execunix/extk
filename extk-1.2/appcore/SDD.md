# appcore 소프트웨어 상세 설계서

[English](SDD.en.md)

[통합 설계](../docs/devnote/22_Integrated_Design.md) ·
[appdemo 상세 설계](../appdemo/SDD.md) · [회귀 시험](#7-회귀-시험)

## 1. 목적과 구성

appcore는 [libec2](../libex2/CORE.md)의 이벤트 처리와 통신 동작을 시험하는 콘솔 앱입니다.
자체 시험에서는 서버와 클라이언트를 한 프로세스에서 실행합니다.
서버와 클라이언트를 따로 실행하면 두 프로세스가 주고받는 프레임을 같은 방식으로 검증합니다.
시험 결과에는 항목별 판정, 송수신 건수, 지연 시간, 오류 건수가 표시됩니다.

[앱 Makefile](Makefile)은 [코어 빌드 규칙](../libex2/core.mk)으로 만든 `libec2`를 정적으로
링크합니다.
Visual Studio 2022·2026에서도 [공통 빌드 설정](../mkcore/msvc/core-project.props)을 사용해
`appcore.exe`를 콘솔 앱으로 만들고 `libec2.lib`와 Winsock을 링크합니다.
모든 모듈은 `EX_CORE_ONLY`를 정의하고 [excu2.h](../libex2/excu/excu2.h)를 사용합니다.
앱과 라이브러리의 `ExWatch` 메모리 배치에 영향을 주는 빌드 옵션은 같아야 합니다.

앱과 [appdemo](../appdemo/src/coreclient.h)는 [protocol.h](src/protocol.h)의 `SelfTests`,
프레임 형식과 `RequestWindow`를 공유합니다.
`appdemo`는 [extk2.h](../libex2/extk/extk2.h)와 `libex2`를 사용합니다.
두 실행 파일은 각자 하나의 코어를 링크하고 파이프와 소켓으로 통신합니다.
GUI의 모달 루프와 위젯은 콘솔 시험에 필요하지 않습니다.

## 2. 실행과 소유권

[진입점](src/appcore.cpp)은 프로세스에 Main Watch를 등록합니다.
[명령 처리기](src/command.cpp)는 명령줄, 대화형 입력, 일괄 실행 파일의 명령을
[Options](src/testcase.h)로 변환합니다.
[실행기](src/runner.cpp)는 시험마다 Main Watch를 초기화하고 새 `Run`과 `Stats`를 만듭니다.
시험을 마치면 워커를 종료하고 Main Watch의 자원을 반납한 뒤 결과를 출력합니다.

| 시험 | 실행 위치와 책임 |
| --- | --- |
| `watch` | 별도 `ExThread`가 게시를 마친 뒤 Main Watch가 큐와 이벤트를 처리합니다. |
| `callback`, `timer`, `stream`, `memory` | Main Watch에서 실행합니다. |
| `post`, `batch` | Main Watch가 워커 1~8개에 작업을 배정합니다. 기본값은 2개이며 0이면 자신에게 게시합니다. |
| TCP 서버 | [WatchNet](src/testcase.h)이 한 스레드에서 수신 대기 소켓과 연결 소켓을 감시합니다. 명령줄에서 `--workers 0`을 지정하면 Main Watch가 입출력을 처리합니다. |
| TCP 자체 시험·클라이언트, `udp`, `local`, `fifo`, `serial` | 기본값은 Main Watch입니다. `--workers 1`이면 워커 하나가 시험의 모든 입출력을 담당합니다. |

실행기는 Main Watch에 정적 [`ExWatch::Storage<64>`](../docs/refdoc/ko/api/ExWatch.md#init)를
연결합니다.
네트워크·장치 시험에 별도 워커를 쓰면 워커 전용 저장소를 연결합니다.
각 저장소에는 내부 이벤트를 포함한 I/O 슬롯 64개와 게시 큐 64칸이 있습니다.
저장소는 다른 워치와 동시에 공유할 수 없고 `fini()`가 성공할 때까지 주소를 유지해야 합니다.
`post`와 `batch` 시험의 워커는 기존 `init(8)`로 I/O 슬롯 8개와 게시 큐 64칸을
계측 전에 할당합니다.

입출력 핸들과 타이머는 소유 워치에서 사용하고 그 워치를 정리하기 전에 해제합니다.
`post()`와 `postBatch()`는 콜백과 데이터의 주소만 복사합니다.
송신자는 수신자가 처리를 마쳤는지 확인한 뒤에만 데이터를 재사용합니다.
종료할 때는 작업 스레드가 끝날 때까지 기다립니다.
통계는 시험을 담당하는 스레드에서만 갱신합니다.

네트워크·장치 워커를 쓰면 [IoWorker::process()](src/runner.cpp)가 시험을 마친 뒤
`main.setHalt()`로 Main Watch의 루프를 끝냅니다.
실행기는 워커의 `fini()`가 끝난 뒤 통계를 읽습니다.
판정이 없거나 워커 또는 Main Watch 정리가 실패하면 정상 통신을 마쳤더라도 실패로
기록합니다.

## 3. 코어와 저장소 시험

[watch.cpp](src/test/watch.cpp)는 메시지 순서, 타이머 만료와 콜백 수명을 검증합니다.
생산자 스레드는 [ExEvCnt](../libex2/excu/exthread.h)에 `setEvent(2)`와 `signal()`을 호출합니다.
Main Watch에서 `getEvent(&n)`으로 누적값 3을 읽고 신호가 해제됐는지 확인합니다.
반복 시험에서는 `ioMod()`로 감시 대상을 다시 등록한 뒤 이전 콜백이 `Ex_Remove`를 반환해도
새 등록이 유지되는지 확인합니다.
[stream.cpp](src/test/stream.cpp)는 고정 크기 저장소와 부분 쓰기를 검증합니다.

| 시험 | 검증 기준 | 시간 표본 한 건의 의미 |
| --- | --- | --- |
| `watch` | 64칸 큐에서 묶음 전체 거절, 순서 유지, 이벤트 누적과 재등록을 확인합니다. | 개별 표본 없이 전체 시간을 집계합니다. |
| `callback` | 수명 만료로 연결과 타이머가 해제되는지 확인한 뒤 우선순위와 자동 제거를 반복 검사합니다. | 콜백 등록과 목록 호출 한 번입니다. |
| `timer` | 최대 4,096개를 등록하고 만료 순서와 타이머별 호출 횟수를 확인합니다. | 예약한 만료 시각부터 콜백 진입까지의 지연입니다. |
| `post`, `batch` | 워커별 작업 순서와 부하 반납을 확인합니다. | 묶음 게시를 시작한 뒤 마지막 항목의 확인 응답을 받을 때까지입니다. |
| `stream` | TCP 루프백에서 헤더 중간 또는 마지막 바이트 앞에서 쓰기를 멈추고 수신 측이 앞부분을 확인하면 나머지를 보냅니다. | 단방향 프레임 생성부터 수신 검증까지입니다. |
| `memory` | 두 배열의 교체와 겹침 거부, 원형 큐의 경계 복사, 콜백 풀 고갈과 재사용을 확인합니다. | 저장소 교체와 원형 큐 복사 한 차례입니다. |

`watch`의 `tx`와 `rx`는 각각 이벤트 발행 횟수와 처리 횟수입니다.
큐 포화는 따로 검사합니다.
`timer`의 목표 횟수는 `--count`와 `--timers`의 곱입니다.
`post`는 항목마다 게시하고 `batch`는 묶음을 한 번에 게시합니다.
두 시험 모두 `--window`개 이하를 한 묶음으로 보냅니다.
각 워커는 `hookStartup`에서 Main Watch에 준비 완료를 알립니다.
Main Watch는 모든 워커의 알림을 받은 뒤 할당 계측과 첫 게시를 시작합니다.
`--workers 0`이면 준비 알림을 기다리지 않고 Main Watch에 바로 게시합니다.
워커를 준비하는 시간은 `elapsed_us`에 포함하며 묶음별 왕복 시간에서는 제외합니다.
[ExWatchGroup](../libex2/excu/exwatch.cpp)은 작업 중인 묶음 하나를 비용 1로 계산합니다.
워커마다 한 묶음만 처리하므로 `tx`와 `rx`는 항목 수이고 `samples`는 완료한 묶음 수입니다.

## 4. 통신 프레임과 시험 범위

[프레임](src/protocol.h)은 24바이트 헤더와 본문으로 구성합니다.
본문은 기본적으로 1∼4,096바이트이며 [TCP 부하 시험](#54-tcp-부하-시험)에서는
65,536바이트까지 허용합니다.
여러 바이트를 차지하는 정수는 상위 바이트부터 전송합니다.

| 오프셋 | 길이 | 값 |
| --- | --- | --- |
| 0 | 2 B | 식별자 `EX` |
| 2 | 1 B | 버전 1 |
| 3 | 1 B | 요청 1 또는 응답 2 |
| 4 | 4 B | 헤더를 제외한 본문 길이 |
| 8 | 4 B | 세션에서 1부터 증가하는 순번 |
| 12 | 4 B | 세션 번호 |
| 16 | 8 B | 요청자가 기록한 단조 시각(µs) |

서버는 세션 번호, 순번과 본문 위치로 계산한 바이트 패턴을 검증합니다.
응답에는 요청의 순번, 세션 번호와 시각을 그대로 넣습니다.
클라이언트는 자신의 시계로 왕복 시간을 구하므로 두 장치의 시각을 맞출 필요가 없습니다.
스트림은 헤더를 먼저 확인하고 본문이 모두 도착하면 한 프레임을 전달합니다.
UDP는 데이터그램 하나에 프레임 하나가 들어 있어야 합니다.

네트워크 클라이언트와 appdemo는 [RequestWindow](src/protocol.h)로 응답을 추적합니다.
각 클라이언트는 세션마다 최대 64건의 전송 시각, 본문 크기와 응답 여부를 고정 배열에 기록합니다.
모든 응답의 본문을 검사한 뒤 세션, 순번, 전송 시각과 크기를 요청과 대조합니다.
스트림은 순서가 다른 응답을 거부합니다.
UDP는 뒤의 응답이 먼저 와도 받아 두지만 앞선 응답이 올 때까지 그 자리를 재사용하지 않습니다.
UDP 응답 순서가 바뀌면 `gaps`가 증가합니다.
빠진 응답을 나중에 받아 모두 검증하면 시험은 통과할 수 있습니다.
`appcore`는 중복 응답을 받으면 `duplicates`를 1 늘리고 시험을 실패로 판정합니다.
뒤의 응답이 먼저 와도 가장 오래된 미확인 요청의 기한은 연장되지 않습니다.
응답을 다 받기 전에 연결을 바꾸려면 `abandon()`으로 미확인 건수를 확인하고
`begin()`으로 새 세션을 시작합니다.

한 워치가 연결별 요청 기록을 관리합니다.
전송 계층이 요청 전체를 받아들이면 `record()`가 순번을 기록합니다.
`acknowledge()`는 가장 오래된 미확인 요청의 기한에 도달한 응답도 `Expired`로 판정합니다.
[수신 처리기](src/test/network.cpp)는 응답 검증을 통과한 뒤에만 `client.refresh()`를
호출합니다.
[ExStream](../libex2/excu/exstream.h)의 입출력 대기 시간과 앱이 유효한 응답을 기다리는
시간은 별도로 관리합니다.

예를 들어 UDP 요청 1∼3을 보낸 뒤 2번 응답만 받으면 `occupied()`는 3입니다.
이때 연결을 바꾸면 `abandon()`이 돌려주는 미응답 건수는 2입니다.
연결을 유지하고 1번 응답까지 받으면 `confirmed()`는 2가 되고 3번 자리만 남습니다.
점유한 자리가 있거나 제한 시간이 0이면 `begin()`은 새 세션을 시작하지 않습니다.

| 모듈 | 시험 범위와 제한 |
| --- | --- |
| [network.cpp](src/test/network.cpp) | TCP 서버는 한 포트에서 연결을 최대 16개까지, Linux 로컬 소켓 서버는 한 번에 하나씩 처리합니다. UDP는 응답 순서가 바뀌어도 연속으로 확인한 순번까지 추적합니다. |
| [device.cpp](src/test/device.cpp) | FIFO는 요청과 응답에 서로 다른 경로를 사용합니다. FIFO와 직렬 포트는 한 번에 요청 하나만 보냅니다. |

[TCP 서버](src/test/network.cpp)는 `ExServer`로 수신을 대기합니다.
`accept()`로 받은 연결마다 `ExSocket` 하나를 같은 `WatchNet`의 `IoMux`에 등록합니다.
[WatchNet::IoCapacity](src/testcase.h)는 내부 이벤트와 수신 대기 소켓을 포함한 64칸입니다.
`WatchNet::MaxTcpPeers`는 수락한 연결 수만 제한하며 현재 값은 16개입니다.
모든 자리를 사용 중이면 새 연결만 닫습니다.
기존 소켓을 닫으면 그 자리에 새 소켓을 등록할 수 있습니다.
서버에서 `reconnects`는 이미 사용했던 자리에 새 연결을 받은 횟수입니다.

프레임 복원 상태, 세션, 순번과 응답 대기열은 소켓별로 관리합니다.
수신 대기 전에 서버가 한 번에 확보한 저장소를 연결별 입력·출력 버퍼로 나눠 씁니다.
일반 TCP 서버는 입력과 출력에 최대 프레임 두 개 분량인 8,240바이트씩 배정합니다.
부하 시험을 켤 수 있는 콘솔 서버는 입력에 65,536바이트, 출력에 65,560바이트를 배정합니다.
지연 응답마다 목적지 주소를 보관하는 배열은 UDP 서버에만 필요합니다.
서버의 `--count`는 모든 연결에서 받은 요청 수를 합산합니다.
건수 제한이 없는 TCP 서버는 잘못된 프레임을 보낸 연결만 닫고 다른 연결을 유지합니다.

네트워크 서버는 응답 지연과 주기적 응답 생략을 시험할 수 있습니다.
TCP와 로컬 소켓에서는 지정한 순번에서 연결을 끊을 수도 있습니다.
`--reconnect`는 정상적으로 시험을 마친 뒤 추가로 연결하는 횟수입니다.
`--timeout`은 통신의 대기 시간에, `--deadline`은 시험 전체에 적용하며 단위는 ms입니다.
[명령 처리기](src/command.cpp)는 `--deadline`을 생략하면 서버의 전체 실행 시간을 제한하지
않습니다.
클라이언트와 자체 시험에서는 요청 수, 재접속 횟수, 전송 간격과 대기 시간을 반영해 시험별
기한을 정합니다.
기한이 있으면 실행기는 콘솔 입력을 확인하는 20ms 주기와 별도로 만료 타이머를 설정합니다.
타이머가 일찍 호출되면 단조 시계로 남은 시간을 계산해 다시 설정합니다.
재연결과 요청·응답 쓰기 직전에도 시험 기한을 확인합니다.
기한이 지나면 새 전송을 중단하며 이미 스트림에 넘긴 데이터는 회수하지 않습니다.

[Run::remaining()](src/runner.cpp)은 전체 기한을 64비트 밀리초로 관리합니다.
남은 시간이 `UINT32_MAX`밀리초보다 길면 타이머를 여러 번 나눠 예약합니다.
마지막 응답 뒤 `Run::pass()`에서도 중단 요청과 기한 만료를 확인한 뒤 판정을 확정합니다.

Linux 직렬 포트 자체 시험은 가상 터미널 쌍을 사용합니다.
실제 전송 속도와 배선은 장치에서 별도로 확인해야 합니다.
Windows에서는 로컬 소켓 시험과 직렬 포트 자체 시험을 건너뜁니다.
[ExSocket](../libex2/excu/exsocket.cpp)은 자식 프로세스에 상속되지 않는 소켓을 `WSASocketW`로
만들고 `WSA_FLAG_OVERLAPPED`를 유지합니다.
[ExStream](../libex2/excu/exstream.cpp)은 `WSAEventSelect`로 준비 상태를 감시합니다.
직렬 포트는 COM 포트 쌍으로 서버와 클라이언트를 따로 실행해 시험합니다.

## 5. appdemo 연동

직접 시작한 서버의 상태는 [제목 위젯](#51-제목-위젯의-tcp-연결)에서 확인합니다.
`appdemo`가 서버를 시작하고 종료하는 과정은 [4채널 통신](#52-표준-입력-명령과-4채널-통신)에,
실행 중 설정을 바꾸고 오류를 확인하는 방법은 [설정 검증](#53-설정-검증)에 정리했습니다.

### 5.1 제목 위젯의 TCP 연결

appcore를 TCP 서버로 실행하고 appdemo의 `APPDEMO_CORE`에 서버 주소와 포트를 지정하면
메인 윈도우의 제목 위젯에 연결 상태, 송수신 건수, 왕복 시간과 오류 수가 표시됩니다.
환경 변수를 지정하지 않으면 제목 위젯에 표시할 연결만 생략합니다.
[통신 시험](README.md#통신-시험)에서 서버와 `appdemo`를 따로 실행하는 순서를 확인하면 됩니다.

[WatchApp](../appdemo/src/watch.cpp)은 Main Watch에서
[CoreClient](../appdemo/src/coreclient.h)의 소켓과 타이머를 관리합니다.
연결이 열리면 새 세션에서 256바이트 본문을 보내고 응답을 확인한 뒤 100ms 후에
다음 요청을 보냅니다.
연결이나 응답 대기 시간이 3초를 넘거나 응답 검증에 실패하면 소켓을 닫고 1초 후에
다시 연결합니다.
재연결할 때 순번은 1부터 시작하며 송수신 건수와 오류 수는 유지합니다.

GUI 스레드의 [WndMain::presentFrame()](../appdemo/src/view/wndmain.cpp)은
애니메이션 상태와 최신 통신 상태 문자열을 같은 잠금 안에서 복사합니다.
잠금을 해제한 뒤 문자열이 바뀌었을 때 제목 위젯에 다시 그리기를 요청합니다.

### 5.2 표준 입력 명령과 4채널 통신

[appdemo의 두 버튼](../appdemo/SDD.md#55-appcore-자체-시험)은 `appcore`를 인자 없이 실행합니다.
[CoreTest](../appdemo/src/coretest.cpp)는 자식 프로세스마다 전용 파이프를 연결해
표준 입력으로 한 줄씩 명령을 보내고 표준 출력에서 결과를 읽습니다.
`Run appcore`는 `selftest`를 보내고 쓰기 쪽을 닫습니다.
`appcore`는 항목별 판정과 `SUMMARY`를 출력하고 입력이 끝나면 종료합니다.

[Connect 4](../docs/refdoc/ko/app/appdemo.md#connect-4)는 서버 프로세스 하나를 시작합니다.
`appdemo`의 [WatchNet](../appdemo/src/watchnet.h)은 TCP 소켓 네 개를 같은 포트에 연결합니다.
`appcore`의 [WatchNet](src/testcase.h)은 수락한 소켓 네 개를 한 스레드에서 처리합니다.
각 앱은 자기 프로세스의 `IoMux`에 소켓을 등록합니다.

![공통 제어 파이프와 두 앱의 WatchNet이 처리하는 네 TCP 연결](../docs/refdoc/ko/app/img/appdemo-appcore.svg)

[연동 구조 원본 보기](../docs/refdoc/ko/app/img/appdemo-appcore.svg)

서버는 표준 입력의 명령을 한 줄씩 처리하고 표준 출력에 처리 결과를 기록합니다.
TCP 소켓으로는 [24바이트 헤더와 본문](#4-통신-프레임과-시험-범위)으로 구성한 프레임을
주고받습니다.
다음 표에서 `status`와 `stats`는 서버를 직접 제어할 때 설정을 조회하는 명령입니다.

| 단계 | 표준 입력 | 표준 출력과 동작 |
| --- | --- | --- |
| 수신 대기 | `tcp listen 0` | `127.0.0.1`에서 운영체제가 배정한 포트를 `READY tcp <port>`로 알립니다. |
| 일반 모드 | `set <pps> <payload_bytes>` | 목표 전송률과 본문 크기를 저장한 뒤 `SET tcp <pps> <payload_bytes>`를 출력합니다. |
| 부하 시험 | `set <pps> <payload_bytes> <window>` | 동시에 응답을 기다릴 요청 수도 저장하고 `SET tcp <pps> <payload_bytes> <window>`를 출력합니다. |
| 통계 조회 | `status` 또는 `stats` | 설정 후에는 `pps`와 `size`를 표시합니다. 부하 시험에서는 `window`도 표시합니다. |
| 종료 | `halt` | 서버를 중지하고 프로세스를 종료합니다. |

![서버 하나와 네 채널의 설정 변경 순서](../docs/refdoc/ko/app/img/appdemo-appcore-sequence.svg)

[4채널 처리 순서 원본 보기](../docs/refdoc/ko/app/img/appdemo-appcore-sequence.svg)

`READY tcp <port>`는 서버가 연결을 받을 준비가 됐다는 뜻입니다.
`appdemo`는 `set`으로 보낸 모든 값이 `SET tcp`와 일치하면 그 포트로 네 연결을 엽니다.
전송 중 설정을 바꿀 때는 기존 연결을 유지하고 네 채널에서 새 요청을 잠시 보류합니다.

네 [CoreClient](../appdemo/src/coreclient.h)가 이미 보낸 요청의 응답을 모두 검증한 뒤
[WgtChannels](../appdemo/src/view/wgtchannels.cpp)가 `CoreTest`로 `set`을 한 번 보냅니다.
확인 응답이 일치하면 네 채널이 새 전송 간격과 크기로 요청을 보냅니다.
[WatchNet](../appdemo/src/watchnet.h)은 응답을 기다리는 동안 `Pending`을 반환합니다.
네 채널이 모두 `Verified`일 때만 새 설정을 보냅니다.
초기화 실패, 재시도 또는 이전 세션의 미확인 요청이 있으면 `Aborted`를 반환합니다.
이때 `WgtChannels`는 `set`을 보내지 않고 네 채널을 모두 중지합니다.

`tcp listen 0`으로 시작한 서버는 제어 파이프가 EOF에 도달하면 `halt` 없이도 종료합니다.
고정 포트의 서버는 표준 입력이 닫혀도 계속 실행합니다.

### 5.3 설정 검증

[checkConsole()](src/appcore.cpp)은 대화 모드에서 `tcp listen <port>`로 시작한
건수 제한 없는 TCP 서버에만 설정 변경을 허용합니다.
[setTraffic()](src/command.cpp)은 일반 모드에서 초당 목표 패킷 수(1∼1,000)와
본문 크기(1∼4,096바이트)를 검사합니다.
셋째 인자를 지정하면 부하 시험의 범위를 적용합니다.
모든 값이 유효할 때만 `Run::targetPps`, `Run::expectedSize`와 `Run::trafficWindow`를
함께 갱신합니다.
서버의 `pps`는 목표 전송률이고 [appdemo 터미널](../appdemo/SDD.md#57-설정-변경과-채널-상태-확인)의
`pps`는 실제 수신량입니다.

Linux x86-64의 `extk-1.2/`에서 `make appcore`로 빌드한 뒤 다음 명령을 실행해주세요.
정상 설정에 이어 본문 크기가 0인 명령을 보내 거절 응답과 기존 설정을 확인합니다.

```sh
printf '%s\n' 'tcp listen 0' 'set 10 256' 'set 50 512' 'set 20 0' status halt |
    out/dbg/appcore_linux_x64_a.bin
```

| 확인할 상황 | 서버의 출력과 동작 |
| --- | --- |
| 정상 설정 | `SET tcp 10 256`에 이어 `SET tcp 50 512`를 출력합니다. 이후 요청의 본문은 512바이트여야 합니다. |
| 잘못된 설정 | `set 20 0`에 `ERROR`를 출력합니다. 이어지는 `status` 결과에서 이전 값 `pps=50 size=512`를 확인합니다. |
| TCP 요청의 크기 불일치 | [서버](src/test/network.cpp)가 본문 크기를 확인하고 설정과 다르면 요청을 보낸 소켓만 닫습니다. 나머지 연결은 유지합니다. |

위 명령은 제어 응답을 확인합니다.
TCP 요청 크기 불일치는 아래의 통신 시험에서 별도 클라이언트로 재현합니다.

Linux용 [통신 시험](tests/network.sh)은 `mkfifo`로 만든 FIFO를 서버의 표준 입력에 연결합니다.
쓰기 쪽을 열어 둔 채로 설정의 경곗값과 잘못된 입력, 설정 확인 후 본문 크기 불일치를
검사합니다.
[Windows 시험](tests/win32.sh)은 파일과 파이프로 전달한 제어 명령을 확인합니다.
두 플랫폼의 [TCP 동시 접속 시험](tests/tcp_peers.py)은 서버 한 개에 연결 16개를 열고
연결마다 세션과 순번, 지연 응답을 확인합니다.
재접속한 클라이언트에 이전 세션의 응답을 보내면 같은 순번이라도 거부하는지 검사합니다.
이어서 네 연결에 나눠 보낸 64 KiB 본문, 오류가 난 연결의 분리와 재접속을 확인합니다.

### 5.4 TCP 부하 시험

`appdemo`의 [Stress Test](../docs/refdoc/ko/app/appdemo.md#stress-test)를 켜면 채널당
목표 전송률을 초당 10,000개까지 높이거나 제한을 해제할 수 있습니다.
`set 0 65536 64`에서 `0`은 전송률 제한 해제, `65536`은 본문 크기(바이트),
`64`는 채널마다 동시에 응답을 기다릴 요청 수의 상한입니다.
요청 수는 1∼64개로 지정하며 클라이언트가 제한합니다.
일반 모드로 돌아가면 `appdemo`는 이전에 사용한 두 설정값을 보내고,
서버는 `Run::trafficWindow`를 0으로 되돌립니다.

최대 프레임은 헤더를 더한 65,560바이트로 [ExStream](../libex2/excu/exstream.h)의
입력 버퍼 65,536바이트보다 큽니다.
[Network::frame()](src/test/network.cpp)은 헤더를 따로 보관하고 `packet->skip`으로
헤더를 소비해 본문 전체가 입력 버퍼에 들어갈 수 있게 합니다.
서버는 본문을 검증한 뒤 바로 응답할 수 있으면 같은 본문에 응답 헤더만 씁니다.
출력 버퍼가 부족하면 연결마다 요청 순서대로 헤더를 최대 64개까지 보관합니다.
`Drained`를 받으면 `drainReplies()`가 헤더의 세션과 순번으로 본문을 복원해 전송합니다.
프레임이 한 번에 쓸 수 있는 크기를 넘으면 헤더와 본문을 나눠 씁니다.

## 6. 결과 해석

[실행기](src/runner.cpp)는 성공, 실패, 건너뜀, 중단을 각각 `PASS`, `FAIL`, `SKIP`,
`STOP`으로 표시합니다.
단일 시험의 종료 코드는 판정 순서대로 0, 1, 77, 130입니다.
여러 항목을 실행하는 [자체 시험](src/appcore.cpp)은 중단되면 즉시 130을 반환합니다.
끝까지 실행하면 `SUMMARY`를 한 번 출력하고 실패한 항목이 있으면 1, 없으면 0을 반환합니다.
[CoreReport](../appdemo/src/corereport.h)는 12개 항목의 중복·누락, 판정별 합계와 종료 코드를
대조합니다.
Windows에서만 `local`과 `serial`의 `SKIP`을 허용합니다.

[통계 모듈](src/stats.cpp)은 표본을 고정 크기 히스토그램에 모읍니다.
appcore와 appdemo는 [measurementTick()](src/protocol.h)으로 통신 시간을 측정합니다.
Linux에서는 `ExGetTickCount()`, Windows에서는 `std::chrono::steady_clock`을 사용하며
측정 단위는 µs입니다.
타이머 지연은 만료 시각을 정할 때와 같은 `ExGetTickCount()`로 측정합니다.
Windows에서 이 시계는 `QueryPerformanceCounter()`를 사용합니다.
두 시계의 기준 시각이 다를 수 있어 [네트워크 시험](src/test/network.cpp)은 응답 기한에서
현재 측정 시각을 뺀 값으로 [ExTimer::startUs()](../docs/refdoc/ko/api/ExTimer.md#startus)를
호출합니다.
Windows의 워치 대기 시간은 밀리초 단위로 올리므로 실제 실행 시각은 늦어질 수 있습니다.

- 통신 시험의 `tx_bytes`와 `rx_bytes`는 헤더를 포함합니다.
  자체 왕복 시험은 요청자 쪽에서만 집계합니다.
  `rx_per_s`와 `rx_MiB_s`는 시험 경과 시간으로 계산한 초당 수신 건수와 수신량입니다.
  부하 시험에서 서버의 `rx_MiB_s`는 헤더를 포함한 요청의 평균 수신량입니다.
  `appdemo`의 `RX MiB/s`는 최근 측정 구간에 네 채널이 검증한 응답 본문만 합산합니다.
- `min_us`, `avg_us`, `max_us`는 표본의 최솟값, 평균과 최댓값입니다.
  `p99_upper_us`는 99백분위 표본이 속한 구간의 상한을 관측 최댓값으로 제한한 값입니다.
- `peak_pending`은 게시 시험에서 아직 확인하지 않은 항목 수의 최댓값입니다.
  스트림과 소켓 시험에서는 출력 큐에 쌓인 바이트 수의 최댓값입니다.
- `alloc`과 `free`는 계측 구간에서 실행 파일과 정적 라이브러리가 호출한 할당과 해제 횟수입니다.
  네트워크와 장치 시험은 `Run::process()`가 `watch.process()`를 호출하는 동안만 계측합니다.
  서버 버퍼, 연결 수명 객체와 타이머 배열을 준비하는 단계는 각 시험의 계측에서 제외합니다.
  `alloc=0 free=0`은 프로세스 전체나 동적 라이브러리 내부의 할당까지 보장하지 않습니다.
  실행 중 오류가 생기면 고정된 진단 문자열을 참조하고 계측을 마친 뒤 결과를 출력합니다.
  MSVC로 빌드하거나 GNU Make에서 `CHECK_ALLOC=n`을 지정하면 `alloc=unmeasured`로 표시합니다.
- `memory`는 콜백 풀 두 칸을 모두 채워 세 번째 등록이 실패하는지 확인합니다.
  이때 출력되는 `WARN ExCallbackPool appcore-memory`는 고갈 시험에서 예상한 경고입니다.

## 7. 회귀 시험

Linux x86-64의 `extk-1.2/`에서 `make test-appcore-full`을 실행하면 자체 시험에 이어
[통신](tests/network.sh), [장치](tests/device.sh), [부하](tests/stress.sh) 시험을 실행합니다.

| 시험 조건 | 기대 결과 |
| --- | --- |
| TCP 소켓 재사용 | [tcp_peers.py](tests/tcp_peers.py)가 이전 세션의 순번이 같은 응답을 보내도 클라이언트가 거부합니다. |
| 전송 간격 12ms, 전체 기한 5ms | `tcp`, `udp`, `stream`, `fifo`, `serial` 모두 두 번째 요청을 보내지 않고 `timeout=1 errors=1`로 종료합니다. |
| `post`와 `batch`, 워커 0개와 2개, 전체 기한 20ms | 큐가 계속 차 있어도 기한 만료를 처리합니다. 할당 계측을 켠 경우 `alloc=0 free=0`을 확인합니다. |

[compare.py](tests/compare.py)는 같은 호스트에서 두 실행 파일의 실행 순서를 번갈아
바꾸고 첫 측정 쌍을 제외합니다.
송수신 건수가 목표와 같고 오류, 넘침, 할당과 해제가 모두 0인 결과만 비교합니다.
요약값은 초당 수신 건수와 `p99_upper_us`의 중앙값입니다.
