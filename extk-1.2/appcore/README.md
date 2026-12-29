# appcore

[English](README.en.md)

appcore는 [libec2](../libex2/CORE.md)의 이벤트 처리와 통신을 검증하는 콘솔 앱입니다.
자체 시험에서는 서버와 클라이언트가 한 프로세스에서 통신합니다.
프로세스나 장치 사이의 통신을 시험하려면 서버와 클라이언트를 따로 실행합니다.
서버에 [appdemo](../docs/refdoc/ko/app/appdemo.md#appcore)를 연결하면 `libex2`로 만든
화면에서 송수신 건수와 왕복 시간을 확인할 수 있습니다.

[한국어 설명서](../docs/refdoc/ko/app/appcore.md) ·
[English manual](../docs/refdoc/en/app/appcore.md) ·
[상세 설계](SDD.md) · [TCP 왕복 코드 해설](../docs/refdoc/ko/app/appcore-01.md)

## 빌드와 자체 시험

### Windows 콘솔에서 바로 실행하기

Visual Studio 2022 또는 2026에서 C++ 데스크톱 개발 도구와 Windows SDK를 사용합니다.
`extk-1.2/`에서 [VS2022 솔루션](../build-vs2022/extk-1.2-x64.sln)이나
[VS2026 솔루션](../build-vs2026/extk-1.2-vs2026.sln)을 열어주세요.
`appcore`를 시작 프로젝트로 지정하고 플랫폼을 x64로 선택한 뒤 Ctrl+F5를 누릅니다.
`libec2`가 먼저 빌드되고 콘솔에 `appcore>`가 표시됩니다.

```text
selftest tcp
timer start 10 100
stats
halt
```

앞의 두 시험은 각각 `PASS`와 통계를 출력합니다.
`stats`로 마지막 결과를 다시 확인하고 `halt`로 종료합니다.

VS2026의 Developer PowerShell에서 `extk-1.2/`로 이동해 실행하는 예입니다.

```powershell
msbuild .\build-vs2026\extk-1.2-vs2026.sln /t:appcore /p:Configuration=Release /p:Platform=x64
.\build-vs2026\appcore\x64\Release\appcore.exe --selftest
```

VS2022에서는 `build-vs2022\extk-1.2-x64.sln`을 빌드하고 `build-vs2022`에서 실행합니다.
두 버전 모두 `Release`를 `Debug`로 바꾸면 디버그 구성을 사용합니다.
MSVC 빌드는 C++ 런타임을 정적으로 링크하며, GNU 링커의 할당 계측은 사용하지 않아
`alloc=unmeasured`로 표시합니다.

### GNU Make로 빌드하기

Linux x86-64에서 `extk-1.2/`로 이동해 실행합니다.
C++17과 POSIX 스레드를 지원하는 GCC가 필요합니다.
`make appcore`는 앱과 코어 정적 라이브러리를 빌드합니다.

```sh
make test-appcore
```

Windows의 MSYS2 셸에서는 `extk-1.2/`에서 다음 명령을 실행합니다.
`CONF_SDK=MSYS64`는 MSYS2의 `/mingw64/bin/`에서 GCC와 빌드 도구를 선택합니다.

```sh
make CONF_SDK=MSYS64 test-appcore
```

MSYS2를 `C:\home\bin\msys64`에 설치했다면 PowerShell에서도 `extk-1.2/`에서
다음 명령으로 자체 시험과 통합 시험을 실행할 수 있습니다.

```powershell
& C:\home\bin\msys64\usr\bin\make.exe CONF_SDK=MSYS64 test-appcore-full
```

### 시험 결과와 실행 파일

`--selftest`는 항목별 판정과 통계를 출력합니다.
Linux에서 12개 시험을 모두 통과하면 마지막 줄에 `SUMMARY pass=12 fail=0 skip=0`이 나옵니다.

| 항목 | 확인하는 동작 |
| --- | --- |
| `watch`, `callback`, `timer` | 이벤트와 큐 포화, 콜백 수명, 타이머 순서와 지연 |
| `post`, `batch` | 개별·일괄 게시 순서, 워커 배정과 완료 확인 |
| `stream`, `memory` | 분할 수신, 고정 버퍼 경계, 콜백 풀 고갈과 재사용 |
| `tcp`, `udp`, `local` | 프레임과 순번 검증, 누락 감지, TCP·로컬 소켓 재접속 |
| `fifo`, `serial` | 파이프와 직렬 포트의 요청·응답 |

`memory`에서 콜백 풀을 모두 사용하면 고갈 경고가 한 번 나올 수 있습니다.
Windows는 `local`과 가상 터미널을 사용하는 `serial` 자체 시험을 건너뜁니다.
Windows에서 기본 10개 시험을 통과하면 `SUMMARY pass=10 fail=0 skip=2`가 나옵니다.
서로 연결된 COM 포트가 있으면 Windows에서도 직렬 통신을 시험할 수 있습니다.
MSYS2에서 `make CONF_SDK=MSYS64 test-appcore-full`은 자체 시험에 이어
[TCP, UDP와 명명된 파이프](tests/win32.sh)로 클라이언트 두 개를 차례로 연결합니다.

| 환경 | 실행 파일 |
| --- | --- |
| Linux x86-64 | `out/dbg/appcore_linux_x64_a.bin` |
| Windows MINGW64 | `out/dbg/appcore_win32_x64_a.exe` |
| Windows VS2022 | `build-vs2022/appcore/x64/Debug/appcore.exe` |
| Windows VS2026 | `build-vs2026/appcore/x64/Debug/appcore.exe` |
| i.MX8 Linux | `out/dbg/appcore_linux_a64_a.bin` |

i.MX8용 실행 파일은 Linux 호스트의 별도 셸에서 `extk-1.2/`로 이동해 빌드합니다.

```sh
. /opt/fslc-xwayland/3.3/environment-setup-cortexa53-crypto-fslc-linux
make CONF_SDK=MX8 appcore
```

## 통신 시험

다음 예제는 Linux x86-64의 `extk-1.2/`에서 실행합니다.
첫 번째 터미널에서 서버를 시작합니다.

```sh
out/dbg/appcore_linux_x64_a.bin --server --port 5000
```

`READY tcp 5000`이 표시되면 두 번째 터미널에서 클라이언트를 실행합니다.
각 세션에서 100번 왕복한 뒤 한 번 재접속하므로 총 200건을 확인합니다.

```sh
out/dbg/appcore_linux_x64_a.bin --client 127.0.0.1:5000 --count 100 --reconnect 1
```

서버는 한 포트에서 TCP 연결을 동시에 최대 16개까지 처리합니다.
기본 설정에서는 `WatchNet` 스레드 하나가 `IoMux`로 연결 소켓을 함께 감시합니다.
16개가 모두 사용 중이면 새 연결만 닫고, 기존 연결이 끝나면 다른 연결을 받습니다.

같은 서버에 [appdemo](../docs/refdoc/ko/app/appdemo.md#appcore)를 연결하면
제목 위젯에 송수신 건수와 왕복 시간이 표시됩니다.

```sh
make CONF_X11=y appdemo
(cd appdemo && APPDEMO_CORE=127.0.0.1:5000 ../out/dbg/appdemo_x11_x64_exgl_a.bin)
```

서버는 Ctrl+C로 종료합니다.
다른 장치에서 연결할 때는 서버의 `--host`와 클라이언트 주소에 서버의 IP 주소를 지정합니다.

## 표준 입력으로 TCP 서버 제어하기

인자 없이 실행하면 표준 입력에서 명령을 한 줄씩 읽고 표준 출력으로 응답합니다.
Linux x86-64의 `extk-1.2/`에서 파이프로 명령을 전달해보면 됩니다.

```sh
printf 'tcp listen 0\nset 10 256\nstatus\nhalt\n' | out/dbg/appcore_linux_x64_a.bin
```

1. `tcp listen 0`은 운영체제가 지정한 포트를 `READY tcp <port>`로 알립니다.
2. `set 10 256`은 목표 전송률을 초당 10개, 본문 크기를 256바이트로 설정합니다.
   서버가 `SET tcp 10 256`을 출력하면 두 값이 적용된 것입니다.
3. `status`나 `stats`로 `pps=10 size=256`을 확인합니다.
4. `halt`로 서버와 프로그램을 종료합니다.

[`set` 명령](../docs/refdoc/ko/app/appcore.md#controls)은 대화 모드에서 `tcp listen <port>`로
시작한 건수 제한 없는 서버만 받습니다.
클라이언트가 전송 간격과 동시에 응답을 기다릴 요청 수를 조절합니다.
서버는 헤더를 제외한 본문 크기와 바이트 패턴을 검사합니다.

| 모드 | 표준 입력 | 채널당 목표 전송률 | 본문 크기 | 동시에 응답을 기다릴 요청 수 |
| --- | --- | --- | --- | --- |
| 일반 | `set <pps> <payload_bytes>` | 초당 1∼1,000개 | 1∼4,096바이트 | `appdemo`에서 1개 |
| 부하 시험 | `set <pps> <payload_bytes> <window>` | 초당 1∼10,000개 또는 0(무제한) | 1∼65,536바이트 | 1∼64개 |

예를 들어 `set 0 65536 64`를 보내면 `SET tcp 0 65536 64`가 표시됩니다.
`status`에서 `pps=0 size=65536 window=64`를 확인하면 됩니다.
다시 `set 10 256`을 보내면 일반 모드로 돌아갑니다.
명령줄 옵션 `--size`의 상한은 4,096바이트입니다.

[appdemo의 Connect 4](../docs/refdoc/ko/app/appdemo.md#connect-4)는 `appcore` 하나를 실행하고
전용 파이프로 설정을 보낸 뒤 같은 서버 포트에 TCP 소켓 네 개를 연결합니다.
설정을 바꾸면 네 채널 모두 이전 응답을 검증한 뒤 `appdemo`가 `set`을 한 번 보냅니다.
서버의 `SET tcp` 응답이 요청과 일치하면 네 채널이 새 설정으로 전송을 재개합니다.
설정을 바꿀 때 어느 한 채널이라도 초기화에 실패했거나 재접속 중이면 네 채널을 모두
중지합니다.
이전 세션에서 응답을 검증하지 못한 요청이 남아 있어도 마찬가지입니다.
`Disconnect`를 누른 뒤 `Connect 4`로 시작하면 됩니다.
[Stress Test](../docs/refdoc/ko/app/appdemo.md#stress-test)를 켜면 네 채널의 실제 수신량과
평균 왕복 시간을 화면에서 확인할 수 있습니다.
`Run appcore`는 자식 프로세스에 `selftest` 한 줄을 보내고 입력을 닫습니다.
단독 실행할 때는 기존의 `--server`와 `--selftest` 옵션을 사용할 수 있습니다.
[연동 구조와 4채널 처리 순서](SDD.md#52-표준-입력-명령과-4채널-통신)에서 두 앱의 역할을,
[설정 검증](SDD.md#53-설정-검증)에서 잘못된 설정과 요청을 보냈을 때의 응답을 확인하면 됩니다.

## 반복 시험과 회귀 검사

Windows에서도 표준 입력에 파일이나 파이프를 연결할 수 있습니다.
건수 제한 없이 실행 중인 서버에 `status`와 `stop`을 보낼 수 있습니다.
MSYS2 셸의 `extk-1.2/`에서 MSVC 실행 파일을 검사하려면 다음 명령을 실행합니다.
파일·파이프 입력과 TCP 설정 명령, TCP·UDP·명명된 파이프에서 두 클라이언트의 연속 접속을
확인합니다.

```sh
bash appcore/tests/win32.sh build-vs2026/appcore/x64/Release/appcore.exe
```

Linux x86-64의 `extk-1.2/`에서 실행합니다.
[설정 파일](appcore.ini)을 지정하면 명령줄에서 값을 덮어쓸 수 있습니다.
`--batch`는 한 줄에 한 명령씩 읽습니다.

```sh
out/dbg/appcore_linux_x64_a.bin --config appcore/appcore.ini --selftest tcp --count 20
printf 'timer start 10 100\npost batch 64 1000\n' | out/dbg/appcore_linux_x64_a.bin
make test-appcore-full
```

Linux에서 `make test-appcore-full`은 자체 시험에 이어 [통신과 장애 처리](tests/network.sh),
[파이프와 가상 직렬 포트](tests/device.sh), [부하와 명령 처리](tests/stress.sh)를 검사합니다.
[TCP 동시 접속 시험](tests/tcp_peers.py)은 Linux와 Windows 모두 Python 3을 사용합니다.
한 서버에 클라이언트 16개를 연결하고, 부하 시험에서는 네 연결로 64 KiB씩 송수신합니다.
Linux에서는 Bash와 GNU coreutils도 필요합니다.
`socat`이 없으면 두 프로세스를 연결하는 가상 직렬 포트 시험만 건너뜁니다.
UDP는 본문과 동시 요청 수가 크면 커널 수신 큐에서 패킷이 유실될 수 있습니다.
이 경우 `--size`나 `--window`를 낮춰 결과를 비교하면 됩니다.

## 두 빌드의 처리량과 지연 비교

[비교 도구](tests/compare.py)는 워치 간 개별·일괄 게시, 같은 워치의 일괄 게시와 TCP·UDP
자체 시험을 실행합니다.
Linux x86-64에서 같은 옵션으로 빌드한 할당 계측용 실행 파일 두 개를 준비해주세요.
`extk-1.2/`에서 기준 파일을 `out/baseline/`에 둔 뒤 다음 명령을 실행합니다.

```sh
make appcore RELEASE_BUILD=y OUTDIR="$PWD/out/candidate"
python3 appcore/tests/compare.py out/baseline/appcore_linux_x64_a.bin \
    out/candidate/appcore_linux_x64_a.bin --rounds 11 --csv out/pairs.csv
```

항목별로 두 빌드를 한 번씩 예비 실행한 뒤 순서를 번갈아 바꾸며 11쌍을 측정합니다.
실행별 결과는 새 CSV 파일에 쓰고 처리량과 p99 지연 상한의 중앙값은 표준 출력에 표시합니다.
송수신 건수가 목표와 다르거나 오류, 큐 초과, 할당 또는 해제가 있으면 비교를 중단합니다.
`alloc=unmeasured`로 표시되는 빌드는 비교할 수 없습니다.
