# appcore

[앱 색인](README.md) · [API 색인](../api/README.md) · [실행 예제](#examples) · [English](../../en/app/appcore.md)

`appcore`는 `libec2`의 워치, 콜백, 타이머와 통신 기능을 시험하는 콘솔 앱입니다. 서버와 클라이언트를 한 프로세스에서 함께 실행하거나 별도 프로세스로 나눠 실행할 수 있습니다. [appdemo](appdemo.md#appcore)를 서버에 연결하면 화면에서 통신 통계를 볼 수 있습니다.

## 구현 따라가기

| 코드 해설 | 주요 함수 |
| --- | --- |
| [01 · TCP 요청 한 건의 왕복](appcore-01.md) | `Network::sendRequests()` · `frame()` · `drainReplies()` · `receiveReply()` |

## Synopsis

```text
appcore
appcore [--config FILE] --selftest [all|TEST] [OPTIONS]
appcore [--config FILE] --server [--test TEST] [OPTIONS]
appcore [--config FILE] --client [HOST:PORT] [--test TEST] [OPTIONS]
appcore --batch FILE
appcore --help
```

## Description

`--selftest`는 전체 시험을 실행하고 항목별 판정과 `SUMMARY`를 출력합니다. `--selftest tcp`처럼 이름을 지정하면 한 항목만 실행합니다.
`--server`와 `--client`의 기본 시험은 `tcp`입니다. 두 역할은 `tcp`, `udp`, `local`, `fifo`, `serial`에서 사용할 수 있습니다.

![appcore의 자체 시험과 통신 구성](img/appcore.svg)

[원본 보기](img/appcore.svg)

| 시험 | 확인하는 동작 |
| --- | --- |
| `watch` | 64칸 게시 큐가 가득 차면 묶음 전체를 거절합니다. 이벤트 누적과 재등록도 확인합니다. |
| `callback` | 수명이 끝난 객체의 연결과 타이머를 해제하고 콜백의 우선순위와 자동 제거를 확인합니다. |
| `timer` | 타이머별 만료 순서, 호출 횟수와 예약 시각부터의 지연을 확인합니다. |
| `post`, `batch` | 워커에 항목별로 또는 묶음으로 게시하고 처리 순서와 부하 반납을 확인합니다. |
| `stream` | TCP 루프백에서 짧은 쓰기와 분할 수신 후 프레임 복원을 확인합니다. |
| `memory` | 외부 버퍼 교체, 원형 큐 경계, 콜백 풀 고갈과 재사용을 확인합니다. 고갈 시험에서 경고 한 건이 나올 수 있습니다. |
| `tcp` | TCP 서버는 한 포트에서 동시에 최대 16개 연결을 처리합니다. |
| `local` | Linux의 유닉스 도메인 소켓 서버는 한 번에 연결 하나를 처리합니다. |
| `udp` | 데이터그램 하나에 프레임 하나를 보냅니다. 응답 순서가 달라도 순번별로 확인하며 누락된 응답은 제한 시간까지 기다립니다. |
| `fifo` | Linux의 FIFO 또는 Windows의 명명된 파이프로 요청과 응답을 주고받습니다. |
| `serial` | Linux 자체 시험은 가상 터미널 쌍을 사용합니다. 실제 통신은 연결된 두 포트에서 서버와 클라이언트를 따로 실행해 확인합니다. |

Windows에서는 `local`과 `serial` 자체 시험을 건너뜁니다. Windows의 `serial` 서버와 클라이언트에는 서로 연결된 COM 포트를 지정합니다.

### TCP 동시 접속

기본 설정으로 [TCP 서버](../../../../appcore/src/test/network.cpp)를 실행하면 [WatchNet](../../../../appcore/src/testcase.h)이 수신 대기 소켓과 `accept()`로 받은 연결 소켓을 하나의 `IoMux`에서 감시합니다. `IoMux`의 64칸에는 깨우기 이벤트와 수신 대기 소켓이 포함됩니다. 연결 한도 16개는 수락한 소켓만 셉니다. 16개가 모두 사용 중이면 새 연결만 닫습니다. 기존 연결이 끝나면 빈자리를 다시 사용합니다.

[실행기](../../../../appcore/src/runner.cpp)는 Main Watch와 네트워크 워커에 각각 [ExWatch::Storage](../api/ExWatch.md#init)를 제공합니다. `--workers 0`이면 Main Watch가 직접 소켓을 처리합니다. 연결별 스트림 버퍼는 별도로 준비합니다.

서버는 연결별로 프레임을 복원하고 세션과 순번을 확인합니다. `--count`는 모든 연결의 요청 수를 합산한 값에 적용합니다. 서버의 `reconnects`는 사용했던 자리에 새 연결을 받은 횟수입니다. 건수 제한이 없는 서버는 잘못된 프레임을 보낸 소켓만 닫고 나머지 연결을 유지합니다.

## Options

| 옵션 | 동작과 기본값 |
| --- | --- |
| `--test TEST` | 위 표에서 시험을 선택합니다. `all`은 자체 시험에서만 사용합니다. |
| `--host IP`, `--port N` | 기본 IP 주소는 `127.0.0.1`이고 기본 포트는 TCP 5000, UDP 5001입니다. 서버 포트에 `0`을 지정하면 운영체제가 포트를 정합니다. 클라이언트는 `--client [::1]:5000` 형식의 IPv6 주소도 받습니다. |
| `--path NAME` | `local`, `fifo`, `serial`의 서버와 클라이언트에서 소켓 경로, 파이프 기본 이름 또는 직렬 포트 이름을 지정합니다. 자체 시험에서는 생략합니다. |
| `--baud N` | 직렬 포트 속도입니다. 기본값은 115200 baud이며 장치가 지원하는 속도를 사용합니다. |
| `--count N` | 기본 반복 횟수는 100회이며 `timer`에서는 타이머당 10회입니다. 서버는 모든 세션에서 받은 요청 수를 합산합니다. 서버의 기본값은 `0`으로, 요청 수를 제한하지 않습니다. |
| `--size N` | 헤더를 제외한 본문 크기입니다. 1~4096바이트이며 기본값은 256바이트입니다. |
| `--window N` | 동시에 응답을 기다릴 요청 수 또는 워커별 게시 묶음 크기입니다. 1~64이며 기본값은 `batch`에서 64, 나머지는 1입니다. `fifo`와 `serial`은 1만 지원합니다. |
| `--workers N` | `post`와 `batch`는 워커 0~8개를 사용하며 기본값은 2입니다. 0이면 Main Watch에 게시합니다. 통신 시험은 0이면 Main Watch에서, 1이면 별도 워커 하나에서 입출력을 처리합니다. TCP 서버의 기본값은 1이고 나머지 통신 시험은 0입니다. |
| `--timers N` | `timer` 시험에 등록할 타이머 수입니다. 범위는 1~4096개이며 기본값은 1개입니다. |
| `--interval MS` | 통신 요청 간격입니다. 기본값은 0으로, 다음 요청을 보내기 전에 따로 기다리지 않습니다. `timer`에서는 반복 주기를 지정합니다. 기본값은 10 ms이며 0은 허용하지 않습니다. |
| `--timeout MS`, `--deadline MS` | 통신 대기 시간의 기본값은 3000 ms입니다. `--deadline`은 시험 전체의 제한 시간입니다. 생략하면 자체 시험과 클라이언트에서는 시험 조건에 따라 제한 시간을 계산합니다. 서버에서는 전체 시간을 제한하지 않습니다. |
| `--reconnect N` | `tcp` 또는 `local` 자체 시험과 클라이언트에서 세션이 정상적으로 끝난 뒤 다시 연결할 횟수를 지정합니다. 세션마다 요청을 `--count`건 보냅니다. |
| `--delay MS`, `--skip-every N` | `tcp`, `udp`, `local` 서버가 응답을 지연하거나 요청 N건마다 한 번씩 응답을 생략합니다. 요청 수는 세션이 바뀌어도 누적됩니다. |
| `--disconnect N` | `tcp`와 `local` 서버가 연결별로 N번째 요청에 응답하기 전에 연결을 닫습니다. 장애 옵션의 기본값 0은 동작을 끕니다. |
| `--config FILE` | 첫 옵션으로 지정합니다. 파일의 `key=value` 기본값을 읽은 뒤 명령줄 옵션을 적용합니다. |
| `--batch FILE`, `--help` | 각각 파일에서 한 줄에 한 명령씩 실행하거나 도움말을 표시합니다. |

실행기는 콘솔 입력을 확인하는 타이머와 시험 기한을 관리하는 타이머를 따로 둡니다.
요청이나 응답을 쓰기 직전에도 기한을 확인합니다.
기한이 지났으면 전송을 중단하고 `FAIL`과 `test deadline expired`를 출력합니다.
이미 스트림에 넘긴 데이터는 기한이 지난 뒤에도 도착할 수 있습니다.

## Controls

인자 없이 실행하면 표준 입력에 연결한 터미널이나 파이프에서 명령을 한 줄씩 읽고 표준 출력으로 응답합니다. `selftest tcp`, `timer start 10 100`, `post batch 16 1000`처럼 입력할 수 있습니다.
터미널에서는 `status`나 `stats`로 실행 중인 시험의 통계나 직전 결과를 확인합니다. `stop`은 실행 중인 시험을 중단하고 `halt` 또는 `quit`은 프로그램을 종료합니다.

파이프나 파일에서 표준 입력을 읽을 때는 `tcp listen 0`처럼 건수 제한이 없는 서버를 실행하는 동안에만 [`checkConsole()`](../../../../appcore/src/appcore.cpp)이 제어 명령을 처리합니다. 그 밖의 시험에서는 시험이 끝난 뒤 다음 명령을 읽습니다. 예를 들어 `timer start 10 5`, `status`, `stop`을 한 줄씩 보내면 타이머가 다섯 번 동작한 뒤 `status`가 시험 결과를 다시 출력하고 `stop`은 `Idle`을 출력합니다.

### TCP 서버 제어

`appcore`를 인자 없이 실행한 뒤 표준 입력으로 `tcp listen <port>`를 보내면 요청 수를 제한하지 않는 TCP 서버가 시작됩니다. 이 모드에서만 [`set` 명령](../../../../appcore/src/command.cpp)으로 통신 설정을 바꿀 수 있습니다. `--server`와 `--selftest`는 명령줄에서 직접 실행할 때 사용합니다.

| 표준 입력 | 동작과 표준 출력 |
| --- | --- |
| `tcp listen 0` | `127.0.0.1`에서 운영체제가 배정한 포트로 연결을 기다리고 `READY tcp <port>`를 출력합니다. |
| `set <pps> <payload_bytes>` | 초당 목표 패킷 수(1∼1,000)와 헤더를 제외한 본문 크기(1∼4,096바이트)를 저장하고 `SET tcp <pps> <payload_bytes>`를 출력합니다. |
| `set <pps> <payload_bytes> <window>` | TCP 부하 시험의 목표 전송률(초당 1∼10,000개, 0은 무제한), 본문 크기(1∼65,536바이트)와 동시에 응답을 기다릴 요청 수(1∼64개)를 저장하고 `SET tcp <pps> <payload_bytes> <window>`를 출력합니다. |
| `status`, `stats` | 서버 통계에 설정한 목표 전송률 `pps`와 본문 크기 `size`를 표시합니다. 부하 시험에서는 `window`도 표시합니다. |
| `stop`, `halt` | `stop`은 서버를 멈추고 다음 명령을 기다립니다. `halt`는 프로그램을 종료합니다. |

`set` 명령의 형식이 잘못되거나 값이 허용 범위를 벗어나면 서버는 `ERROR`를 출력하고 이전 설정을 유지합니다. 설정은 모든 연결에 적용합니다. 요청 본문의 크기가 설정과 다르면 [서버](../../../../appcore/src/test/network.cpp)는 그 연결만 닫습니다. 각 클라이언트가 전송 간격과 동시에 응답을 기다릴 요청 수를 조절합니다. 두 인자만 보내면 일반 모드로 돌아갑니다. 명령줄 옵션 `--size`의 상한은 4,096바이트입니다.

`tcp listen 0`으로 시작한 서버는 표준 입력이 EOF에 도달하면 종료합니다. Linux에서 [FIFO를 서버의 표준 입력에 연결](../../../../appcore/tests/network.sh)하면 다음 명령을 보낼 때까지 쓰기 쪽을 열어 두어야 합니다. 고정 포트로 시작한 서버는 종료 명령을 보내거나 직접 중지해주세요.

[Connect 4](appdemo.md#connect-4)는 `appcore` 하나를 인자 없이 시작하고 전용 파이프로 제어 명령을 보냅니다. 시험 요청과 응답은 TCP 연결 네 개로 주고받습니다. [Run appcore](appdemo.md#run-appcore)는 별도 프로세스에 `selftest` 한 줄을 보내고 표준 입력을 닫은 뒤 전체 자체 시험의 판정과 `SUMMARY`를 읽습니다.

### 4채널 처리 순서

아래 그림에서는 운영체제가 [Connect 4](appdemo.md#connect-4)로 시작한 서버에 포트 `45659`를 배정했습니다. 포트 번호는 실행할 때마다 달라질 수 있습니다. `READY tcp 45659`는 서버가 연결을 기다린다는 뜻입니다. `appdemo`는 기본 설정을 보내고 `SET tcp 10 256`을 확인한 뒤 같은 포트에 소켓 네 개를 연결합니다.

![서버 하나의 시작과 최초 설정 확인, 네 채널의 TCP 요청과 응답, 공통 설정 변경과 종료 순서](img/appdemo-appcore-sequence.svg)

[순서도 원본 보기](img/appdemo-appcore-sequence.svg) · [4채널 연동 구조](appdemo.md#4채널-연동-구조)

기본값으로 연결한 뒤 `Setup` → `TCP`에서 `Packet size`의 `+`를 한 번 눌러주세요. [appdemo](../../../../appdemo/src/view/wgtchannels.cpp)는 네 채널에서 새 요청을 보류합니다. 이전 요청의 응답을 네 채널 모두 검증한 뒤 `set 10 512`를 한 번 보냅니다. `SET tcp 10 512`를 받으면 네 연결을 유지한 채 본문 크기를 512바이트로 바꿔 전송을 재개합니다.

`Setup` → [Stress Test](appdemo.md#stress-test)에서 부하 시험을 켜고 `In flight per channel`을 64로 설정해주세요. `TCP` 탭에서 `Target rate`를 `Unlimited`로, `Packet size`를 `65536`으로 바꾸면 최종 명령은 `set 0 65536 64`입니다. 서버가 `SET tcp 0 65536 64`를 보내면 네 채널에서 각각 최대 64건의 응답을 동시에 기다릴 수 있습니다.

`appdemo`는 `READY`를 최대 10초, `SET`을 최대 3초 동안 기다립니다. 응답 시간이 초과되거나 `ERROR`를 받거나 확인한 설정값이 다르면 [네 채널을 모두 중지](../../../../appdemo/src/coretest.cpp)합니다.

### 미확인 요청과 응답 기한

[RequestWindow](../../../../appcore/src/protocol.h)는 최대 64건을 기록합니다. 가장 오래된 미확인 요청의 송신 시각에 `--timeout`을 더해 응답 기한을 정합니다. [통신 시험](../../../../appcore/src/test/network.cpp)은 남은 시간을 [startUs()](../api/ExTimer.md#startus)로 예약하고 콜백에서 기한을 다시 확인합니다.

`--window 2`로 두 건을 보냈을 때 두 번째 응답이 먼저 도착하면 TCP와 `local` 시험은 순서 오류로 실패합니다. UDP 시험은 `gaps`를 늘리고 두 번째 응답을 기록하지만 첫 응답을 확인할 때까지 두 칸을 모두 유지합니다. 뒤의 응답이 먼저 도착해도 첫 요청의 기한은 연장되지 않습니다.

## Results

`tx`와 `rx`는 송수신 건수입니다. 자체 왕복 시험에서는 클라이언트 쪽만 집계합니다. `tx_bytes`와 `rx_bytes`는 [헤더](../../../../appcore/src/protocol.h) 24바이트를 포함합니다.
서버의 `rx_MiB_s`는 시험 시작부터 헤더를 포함해 수신한 요청의 초당 평균 크기입니다. `appdemo`의 `RX MiB/s`는 최근 측정 구간에 네 채널에서 검증한 응답 본문의 초당 수신량입니다.
`samples`는 표본 수입니다. 왕복 시험은 요청별로, `post`와 `batch`는 게시 묶음별로 측정합니다. `min_us`, `avg_us`, `max_us`는 최솟값, 평균과 최댓값이며 `p99_upper_us`는 99백분위 구간의 상한을 관측 최댓값으로 제한한 값입니다.
`timeout`, `errors`, `duplicates`, `gaps`에서 시간 초과, 오류, 중복과 순번 차이를 확인합니다. `alloc`과 `free`는 계측 구간의 할당과 해제 횟수입니다.
`post`와 `batch`는 모든 워커가 준비된 뒤 첫 게시부터 할당을 계측합니다.
워커 시작 시간은 전체 경과 시간인 `elapsed_us`에 포함합니다.

## Environment

`DISPLAY`와 렌더러가 필요하지 않습니다. [빌드 설정](../../../../appcore/Makefile)에서 `CHECK_ALLOC=n`을 지정하면 할당 계측을 끄고 `alloc=unmeasured`로 표시합니다.

Windows에서는 Visual Studio 2022·2026 솔루션의 `appcore` 프로젝트를 x64로 빌드할 수 있습니다. `libec2.lib`와 C++ 런타임을 정적으로 링크합니다. MSVC 빌드는 GNU 링커의 할당 계측을 사용하지 않아 `alloc=unmeasured`로 표시합니다.

## Files

설정 파일은 `count=100`처럼 옵션에서 앞의 `--`를 떼고 값을 적습니다. 빈 줄과 `#`으로 시작하는 주석 줄은 건너뜁니다. [예제 설정](../../../../appcore/appcore.ini)은 `--config appcore/appcore.ini`를 지정할 때 읽습니다.
일괄 실행 파일에서는 공백으로 인자를 구분합니다. `--batch FILE`은 파일의 명령을 순서대로 실행하고, `--selftest batch`는 [postBatch()](../api/ExWatch.md#post)를 시험합니다.
`fifo`는 기본 이름 뒤에 요청용 `.req`와 응답용 `.rsp`를 붙입니다. Linux에서 디렉터리가 없는 이름은 `/tmp/` 아래에 만듭니다. `local` 서버는 지정한 경로에 파일이 있으면 그 파일을 그대로 두고 시작에 실패합니다.

## Exit status

| 코드 | 의미 |
| --- | --- |
| `0` | 성공했습니다. 전체 자체 시험에서는 건너뛴 항목이 있어도 실패가 없으면 0입니다. |
| `1` | 초기화나 시험이 실패했습니다. |
| `2` | 명령이나 옵션이 잘못되었거나 입력 파일을 읽을 수 없습니다. |
| `77` | 지정한 단일 시험을 건너뛰었습니다. |
| `130` | 명령줄 시험을 중단했습니다. |

## Examples

Windows PowerShell의 `extk-1.2/`에서 Visual Studio 2026의 Release 실행 파일로 자체 시험을 실행합니다. Visual Studio 2022를 사용했다면 경로의 `build-vs2026`을 `build-vs2022`로 바꿔주세요.

```powershell
.\build-vs2026\appcore\x64\Release\appcore.exe --selftest
```

아래 예제는 Linux x86-64의 `extk-1.2/`에서 실행합니다. [상위 Makefile](../../../../Makefile)의 `appcore` 대상은 `libec2`를 먼저 빌드합니다.

```sh
make appcore
out/dbg/appcore_linux_x64_a.bin --selftest
out/dbg/appcore_linux_x64_a.bin --selftest tcp --count 100 --window 4 --reconnect 1
```

마지막 명령은 두 세션에서 총 200건을 확인합니다. `make test-appcore`는 빌드와 전체 자체 시험을 함께 실행합니다.

`make test-appcore-full`은 자체 시험에 이어 Linux에서 통신 장애, 가상 직렬 포트와 부하 시험을 실행합니다. 가상 직렬 포트 두 개를 연결하려면 `socat`이 필요합니다. Windows의 MSYS2 MINGW64에서는 TCP, UDP와 명명된 파이프로 서버에 클라이언트 두 개를 차례로 연결합니다. 두 플랫폼에서 [TCP 동시 접속 시험](../../../../appcore/tests/tcp_peers.py)은 Python 3으로 서버 하나에 연결 16개를 열고, 부하 시험에서는 네 연결로 64 KiB씩 송수신합니다.

계측을 켠 Linux 실행 파일 두 개를 비교하려면 [compare.py](../../../../appcore/tests/compare.py)에 기준 파일과 변경한 파일 순으로 경로를 넘기고 `--csv`로 새 파일을 지정합니다. 스크립트는 예열 뒤 실행 순서를 바꾸어 가며 처리량과 `p99_upper_us`의 중앙값을 비교합니다. 송수신 수가 다르거나 오류, 큐 초과, 할당 또는 해제가 기록되면 중단합니다.

두 프로세스로 시험할 때는 첫 번째 터미널에서 서버를 시작해주세요.

```sh
out/dbg/appcore_linux_x64_a.bin --server --test tcp --port 5000 --count 20 --delay 10
```

`READY tcp 5000`이 나오면 두 번째 터미널에서 다음 명령을 실행해주세요. 서버는 요청을 처리한 뒤 최소 10 ms를 기다렸다가 응답합니다. 요청별 대기 시간은 서로 겹칠 수 있습니다. 서버와 클라이언트가 요청 20건을 처리하면 두 터미널에 모두 `PASS tcp tx=20 rx=20`이 표시됩니다.

```sh
out/dbg/appcore_linux_x64_a.bin --client 127.0.0.1:5000 --count 20 --window 4
```

### 표준 입력으로 TCP 서버 설정하기

Linux x86-64의 `extk-1.2/`에서 아래 명령을 실행해주세요. `READY tcp`와 포트 번호가 표시되고, 이어서 `SET tcp 10 256`과 `pps=10 size=256`이 포함된 상태 정보가 표시됩니다.

```sh
printf 'tcp listen 0\nset 10 256\nstatus\nhalt\n' | out/dbg/appcore_linux_x64_a.bin
```

같은 환경에서 부하 시험 설정을 보낸 뒤 일반 모드로 돌아가려면 아래 명령을 실행해주세요. 첫 번째 `status`에는 `pps=0 size=65536 window=64`가, 두 번째에는 `pps=10 size=256`이 표시됩니다.

```sh
printf '%s\n' 'tcp listen 0' 'set 0 65536 64' status 'set 10 256' status halt |
    out/dbg/appcore_linux_x64_a.bin
```

두 예제는 서버의 제어 명령을 확인합니다. 실제 데이터 송수신은 [4채널 예제](appdemo.md#connect-4)에서 확인하면 됩니다.

화면에서 왕복 시간을 확인하려면 [appdemo 연동 예제](appdemo.md#appcore)에서 서버와 데모 실행 순서를 확인하면 됩니다.

## Classification

Linux와 Windows에서 실행하는 C++17 콘솔 시험 프로그램입니다. `libec2`를 정적으로 링크합니다.

## See also

[appcore 설계서](../../../../appcore/SDD.md) · [코어 빌드](../../../../libex2/CORE.md) · [명령 처리](../../../../appcore/src/command.cpp) · [ExWatch](../api/ExWatch.md) · [ExStream](../api/ExStream.md) · [ExSocket](../api/ExSocket.md) · [ExDatagram](../api/ExDatagram.md) · [ExSerial](../api/ExSerial.md)
