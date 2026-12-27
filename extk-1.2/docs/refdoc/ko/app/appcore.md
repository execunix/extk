# appcore

[앱 색인](README.md) · [API 색인](../api/README.md) · [실행 예제](#examples) · [English](../../en/app/appcore.md)

`appcore`는 `libec2`의 워치, 콜백, 타이머와 통신을 시험하는 콘솔 앱입니다. 서버와 클라이언트를 따로 실행하거나 한 프로세스에서 양쪽을 구동합니다. 서버에 [appdemo](appdemo.md#appcore)를 연결하면 통신 상태를 화면에서 확인할 수 있습니다.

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
| `tcp`, `local` | TCP 또는 Linux의 유닉스 도메인 소켓으로 요청과 응답을 확인합니다. 서버는 한 번에 연결 하나를 처리합니다. |
| `udp` | 데이터그램 하나에 프레임 하나를 보냅니다. 응답 순서가 달라도 순번별로 확인하며 누락된 응답은 제한 시간까지 기다립니다. |
| `fifo` | Linux의 FIFO 또는 Windows의 명명된 파이프로 요청과 응답을 주고받습니다. |
| `serial` | Linux 자체 시험은 가상 터미널 쌍을 사용합니다. 실제 통신은 연결된 두 포트에서 서버와 클라이언트를 따로 실행해 확인합니다. |

Windows에서는 `local`과 `serial` 자체 시험을 건너뜁니다. Windows의 `serial` 서버와 클라이언트에는 서로 연결된 COM 포트를 지정합니다.

## Options

| 옵션 | 동작과 기본값 |
| --- | --- |
| `--test TEST` | 위 표에서 시험을 선택합니다. `all`은 자체 시험에서만 사용합니다. |
| `--host IP`, `--port N` | 기본 숫자 주소는 `127.0.0.1`이고 기본 포트는 TCP 5000, UDP 5001입니다. 서버에서 `0`을 지정하면 운영체제가 포트를 정합니다. 클라이언트는 `--client [::1]:5000` 형식의 IPv6 주소도 받습니다. |
| `--path NAME` | `local`, `fifo`, `serial`의 서버와 클라이언트에서 소켓 경로, 파이프 기본 이름 또는 직렬 포트 이름을 지정합니다. 자체 시험에서는 생략합니다. |
| `--baud N` | 직렬 포트 속도입니다. 기본값은 115200 baud이며 장치가 지원하는 속도를 사용합니다. |
| `--count N` | 기본값은 100회, `timer`는 타이머마다 10회입니다. 서버는 누적 요청 수를 기준으로 하며 기본값 `0`은 계속 대기합니다. |
| `--size N` | 헤더를 제외한 본문 크기입니다. 1~4096바이트이며 기본값은 256입니다. |
| `--window N` | 동시에 응답을 기다릴 요청 수 또는 워커별 게시 묶음 크기입니다. 1~64이며 기본값은 `batch`에서 64, 나머지는 1입니다. `fifo`와 `serial`은 1만 지원합니다. |
| `--workers N` | `post`와 `batch`는 워커 0~8개를 사용하며 기본값은 2입니다. 0이면 Main Watch에 게시합니다. 통신 시험은 기본적으로 Main Watch에서 실행하고 1이면 워커 하나가 입출력을 맡습니다. |
| `--timers N` | `timer`에서 1~4096개를 등록합니다. 기본값은 1입니다. |
| `--interval MS` | 통신 요청 간격입니다. 기본값 0이면 가능한 즉시 보냅니다. `timer`에서는 반복 주기이며 기본값은 10ms이고 0을 허용하지 않습니다. |
| `--timeout MS`, `--deadline MS` | 통신 대기 시간은 기본 3000ms입니다. `--deadline`은 시험 전체의 제한 시간입니다. 생략하면 자체 시험과 클라이언트는 시험 조건에 따라 계산하고 서버에는 전체 제한 시간을 두지 않습니다. |
| `--reconnect N` | `tcp`와 `local`의 자체 시험 또는 클라이언트가 정상 완료 후 추가로 연결하는 횟수입니다. 세션마다 `--count`건을 보냅니다. |
| `--delay MS`, `--skip-every N` | `tcp`, `udp`, `local` 서버가 응답을 지연하거나 누적 요청 N건마다 한 번씩 응답을 생략합니다. |
| `--disconnect N` | `tcp`와 `local` 서버가 연결별로 N번째 요청에 응답하기 전에 연결을 닫습니다. 장애 옵션의 기본값 0은 동작을 끕니다. |
| `--config FILE` | 첫 옵션으로 지정합니다. 파일의 `key=value` 기본값을 읽은 뒤 명령줄 옵션을 적용합니다. |
| `--batch FILE`, `--help` | 각각 파일에서 한 줄에 한 명령씩 실행하거나 도움말을 표시합니다. |

## Controls

인자 없이 실행하면 표준 입력에서 명령을 읽습니다. `selftest tcp`, `timer start 10 100`, `post batch 16 1000`처럼 입력할 수 있습니다.
대화형 터미널에서 `status`나 `stats`로 현재 통계 또는 직전 결과를 확인합니다. `stop`은 실행 중인 시험을 중단하고 `halt` 또는 `quit`은 프로그램을 종료합니다.

## Results

`tx`와 `rx`는 송수신 건수입니다. 자체 왕복 시험에서는 클라이언트 쪽만 집계합니다. `tx_bytes`와 `rx_bytes`는 [헤더](../../../../appcore/src/protocol.h) 24바이트를 포함합니다.
`samples`는 표본 수입니다. 왕복 시험은 요청별로, `post`와 `batch`는 게시 묶음별로 측정합니다. `min_us`, `avg_us`, `max_us`는 최솟값, 평균과 최댓값이며 `p99_upper_us`는 99백분위 구간의 상한을 관측 최댓값으로 제한한 값입니다.
`timeout`, `errors`, `duplicates`, `gaps`에서 시간 초과, 오류, 중복과 순번 차이를 확인합니다. `alloc`과 `free`는 계측 구간의 할당과 해제 횟수입니다.

## Environment

`DISPLAY`와 렌더러가 필요하지 않습니다. [빌드 설정](../../../../appcore/Makefile)에서 `CHECK_ALLOC=n`을 지정하면 할당 계측을 끄고 `alloc=unmeasured`로 표시합니다.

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

아래 예제는 Linux x86-64의 `extk-1.2/`에서 실행합니다. [상위 Makefile](../../../../Makefile)의 `appcore` 대상은 `libec2`를 먼저 빌드합니다.

```sh
make appcore
out/dbg/appcore_linux_x64_a.bin --selftest
out/dbg/appcore_linux_x64_a.bin --selftest tcp --count 100 --window 4 --reconnect 1
```

마지막 명령은 두 세션에서 총 200건을 확인합니다. `make test-appcore`는 빌드와 전체 자체 시험을 함께 실행합니다.
`make test-appcore-full`은 자체 시험에 이어 Linux에서 통신 장애, 가상 직렬 포트와 부하 시험을 실행합니다. 가상 직렬 포트 두 개를 연결하려면 `socat`이 필요합니다. Windows의 MSYS2 MINGW64에서는 TCP, UDP와 명명된 파이프로 서버에 클라이언트 두 개를 차례로 연결합니다.

두 프로세스로 시험할 때는 첫 번째 터미널에서 서버를 시작해주세요.

```sh
out/dbg/appcore_linux_x64_a.bin --server --test tcp --port 5000 --count 20 --delay 10
```

`READY tcp 5000`이 나오면 두 번째 터미널에서 다음 명령을 실행해주세요. 응답을 10ms씩 지연하는 서버와 클라이언트가 20건을 처리하면 두 터미널 모두 `PASS tcp tx=20 rx=20`을 표시합니다.

```sh
out/dbg/appcore_linux_x64_a.bin --client 127.0.0.1:5000 --count 20 --window 4
```

화면에서 왕복 시간을 확인하려면 [appdemo 연동 예제](appdemo.md#appcore)에서 서버와 데모 실행 순서를 확인하면 됩니다.

## Classification

Linux와 Windows에서 실행하는 C++17 콘솔 시험 프로그램입니다. `libec2`를 정적으로 링크합니다.

## See also

[appcore 설계서](../../../../appcore/SDD.md) · [코어 빌드](../../../../libex2/CORE.md) · [명령 처리](../../../../appcore/src/command.cpp) · [ExWatch](../api/ExWatch.md) · [ExStream](../api/ExStream.md) · [ExSocket](../api/ExSocket.md) · [ExDatagram](../api/ExDatagram.md) · [ExSerial](../api/ExSerial.md)
