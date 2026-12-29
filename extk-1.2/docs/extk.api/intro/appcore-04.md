# [appcore-04] Linux와 Windows에서 libec2와 appcore 빌드하기

[English](en/appcore-04.md)

[전체 목록](README.md) · 게시글 08 · [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=8) · [블로그 원문](https://www.execunix.net/2026/12/appdemo2-guide.html) · [이전 글](appcore-03.md) · [다음 글](libex2-01.md)

## 개요

Linux에서는 `appcore_linux_x64_a.bin`을 실행합니다. Windows 콘솔에서는 Visual Studio로 빌드한 `appcore.exe` 또는 MSYS2로 빌드한 `appcore_win32_x64_a.exe`를 실행합니다. 모두 대상 운영체제에 맞는 `libec2`를 정적으로 링크하므로 화면 장치 없이 자체 시험을 실행할 수 있습니다.

이 글에서는 코어와 시험 프로그램을 빌드하고 [03편의 UDP 클라이언트](appcore-03.md#2-요청-한-건을-보내는-전체-코드)를 직접 링크합니다. 마지막에는 두 프로세스의 통신을 점검하고 `appdemo`의 제목 위젯에서 왕복 시간을 확인합니다.

**핵심 요약**

- `make appcore`를 실행하면 [상위 Makefile](../../../Makefile)이 코어 정적 라이브러리부터 빌드합니다.
- Windows에서는 Visual Studio의 `appcore` 프로젝트를 빌드하거나 MSYS2에서 `CONF_SDK=MSYS64`로 MinGW-w64의 64비트 GCC를 선택합니다.
- `test-core`는 라이브러리의 회귀 시험을 실행합니다. `test-appcore-full`은 앱의 자체 시험에 이어 운영체제별 통신 시험을 실행합니다.

**목차**

1. [Linux에서 빌드하기](#1-linux에서-빌드하기)
2. [Windows에서 빌드하기](#2-windows에서-빌드하기)
3. [UDP 예제 컴파일과 링크](#3-udp-예제-컴파일과-링크)
4. [시험 결과 확인하기](#4-시험-결과-확인하기)
5. [릴리스와 교차 빌드](#5-릴리스와-교차-빌드)
6. [appdemo에서 왕복 시간 확인하기](#6-appdemo에서-왕복-시간-확인하기)

## 1. Linux에서 빌드하기

x86-64 Linux 호스트에서 C++17과 POSIX 스레드를 지원하는 GCC, GNU Make와 기본 셸 도구를 준비해주세요. 이 글의 모든 빌드 명령은 프로젝트 루트 `extk-1.2/`에서 실행합니다. Linux 호스트에서는 `CONF_SDK`를 생략합니다.

기본 빌드는 메모리 할당 횟수를 측정하기 위해 [watch_alloc.h](../../../appdemo/tests/watch_alloc.h)를 사용합니다. 소스 일부만 복사해 빌드한다면 이 헤더도 같은 위치에 두거나 `make -j4 CHECK_ALLOC=n appcore`로 측정을 끌 수 있습니다. `appdemo` 실행 파일은 필요하지 않습니다.

```sh
make -j4 appcore
out/dbg/appcore_linux_x64_a.bin --selftest tcp --size 8 --count 1 --window 1
```

빌드 직후에는 요청 한 건으로 루프백 통신을 확인합니다. 본문 8바이트에 [헤더](../../../appcore/src/protocol.h) 24바이트가 붙으므로 요청과 응답은 각각 32바이트입니다.
결과 앞부분에서 `PASS tcp tx=1 rx=1 tx_bytes=32 rx_bytes=32`를 확인해주세요. 두 요청을 연달아 보내는 조건은 [01편](appcore-01.md#1-16바이트를-두-번-보낸-결과)에서 확인하면 됩니다. 코어만 필요할 때는 `make -j4 libec2`를 실행하면 됩니다.

| 빌드 단계 | Makefile | Linux x86-64 디버그 산출물 |
| --- | --- | --- |
| 도구와 출력 경로 선택 | [mkcore/config.mk](../../../mkcore/config.mk) | 출력 디렉터리 `out/dbg/`, 아키텍처 접미사 `_x64` |
| 코어 소스 컴파일과 묶기 | [libex2/core.mk](../../../libex2/core.mk) | `out/dbg/libec2_linux_x64.a` |
| 시험 프로그램 컴파일과 링크 | [appcore/Makefile](../../../appcore/Makefile) | `out/dbg/appcore_linux_x64_a.bin` |

![Linux 및 Windows의 코어 정적 라이브러리를 같은 플랫폼의 appcore와 UDP 예제에 각각 링크합니다. Windows에서는 Winsock 라이브러리도 링크합니다.](img/appcore-04-01-build.svg)

그림의 파란색 실행 파일은 `make appcore` 대상에서 만듭니다. 아래쪽의 `udp_once`와 `udp_once.exe`는 [3절](#3-udp-예제-컴파일과-링크)에서 같은 코어 라이브러리를 사용해 따로 빌드합니다.

`libec2`와 `appcore`는 `EX_CORE_ONLY`를 공통으로 정의합니다. 이 구성에서는 `CONF_X11`로 화면 출력을 선택할 필요가 없습니다. 콘솔용 `libec2`와 UX용 `libex2`에는 같은 클래스와 전역 상태가 있으므로 실행 파일 하나에는 한 구성만 링크해주세요.

## 2. Windows에서 빌드하기

### 2.1. MSYS2 셸

Windows의 MSYS2에서 GNU Make와 MINGW64용 GCC, Binutils를 사용합니다. `extk-1.2/`에서 다음 명령으로 설치된 컴파일러의 대상과 스레드 구성을 확인할 수 있습니다.

```sh
/mingw64/bin/g++ -dumpmachine
/mingw64/bin/g++ -v 2>&1 | grep 'Thread model'
make -j4 CONF_SDK=MSYS64
```

앞의 두 명령에서 `x86_64-w64-mingw32`와 `Thread model: posix`를 확인하면 됩니다. `CONF_SDK=MSYS64`를 지정하면 기본 빌드 대상이 `appcore`입니다. `make CONF_SDK=MSYS64 appcore`로 지정해도 같습니다. 코어만 빌드하려면 `make CONF_SDK=MSYS64 libec2`를 실행하면 됩니다.

| 파일 | 경로 |
| --- | --- |
| 코어 정적 라이브러리 | `out/dbg/libec2_win32_x64.a` |
| 시험 실행 파일 | `out/dbg/appcore_win32_x64_a.exe` |

`/mingw64/bin/`은 MSYS2가 설치된 폴더 아래의 `mingw64\bin\`입니다. 셸에서 실행 파일을 직접 호출할 때는 MinGW 런타임 DLL도 찾을 수 있도록 MINGW64 셸을 사용해주세요.

### 2.2. PowerShell

MSYS2가 `C:\home\bin\msys64`에 설치된 환경에서는 PowerShell에서 `extk-1.2/`로 이동한 뒤 다음 명령을 실행하면 됩니다.

```powershell
$make = 'C:\home\bin\msys64\usr\bin\make.exe'
& $make -j4 CONF_SDK=MSYS64 appcore
& $make CONF_SDK=MSYS64 test-appcore-full
```

설치 위치가 다르면 첫 줄의 경로를 바꿔주세요. [빌드 설정](../../../mkcore/config.mk)은 빌드와 시험 명령에서 `/mingw64/bin`과 `/usr/bin`을 먼저 찾습니다. PowerShell 세션의 `PATH`는 그대로 유지됩니다.

### 2.3. Visual Studio 2022·2026

`extk-1.2/`에서 [VS2022 솔루션](../../../build-vs2022/extk-1.2-x64.sln) 또는 [VS2026 솔루션](../../../build-vs2026/extk-1.2-vs2026.sln)을 열어주세요. `appcore`를 시작 프로젝트로 지정하고 `Release | x64`에서 Ctrl+F5를 누르면 `libec2.lib`와 `appcore.exe`를 빌드한 뒤 콘솔을 엽니다.

`appcore>`에서 `selftest tcp`를 입력하면 TCP 시험을 실행합니다. `stats`로 결과를 다시 보고 `halt`로 종료하면 됩니다. VS2026에서 빌드한 뒤 PowerShell의 `extk-1.2/`에서 전체 자체 시험을 실행하는 명령입니다.

```powershell
.\build-vs2026\appcore\x64\Release\appcore.exe --selftest
```

VS2022의 출력 경로는 `build-vs2022/appcore/x64/Release/appcore.exe`입니다. 두 프로젝트 모두 GNU 링커의 할당 계측 기능을 사용하지 않아 `alloc=unmeasured`로 표시합니다.

## 3. UDP 예제 컴파일과 링크

[03편의 전체 코드](appcore-03.md#2-요청-한-건을-보내는-전체-코드)를 `extk-1.2/out/udp_once.cpp`에 저장합니다. 아래 명령은 기본 디버그 구성의 정적 라이브러리를 사용합니다.

### 3.1. Linux x86-64

Linux의 `extk-1.2/`에서 실행합니다.

```sh
g++ -std=c++17 -Wall -Wextra -DEX_CORE_ONLY -Ilibex2/excu -Iappcore/src \
    out/udp_once.cpp out/dbg/libec2_linux_x64.a -pthread -o out/udp_once
```

### 3.2. Windows x86-64

MSYS2 MINGW64 셸의 `extk-1.2/`에서 실행합니다.

```sh
g++ -std=c++17 -Wall -Wextra -DWIN32 -DEX_CORE_ONLY -Ilibex2/excu -Iappcore/src \
    out/udp_once.cpp out/dbg/libec2_win32_x64.a -pthread -lws2_32 -o out/udp_once.exe
```

`-Ilibex2/excu`는 `<excu2.h>`를 찾고, `-Iappcore/src`는 시험용 `protocol.h`를 찾습니다. 정적 라이브러리는 이를 참조하는 예제 소스 뒤에 둡니다. Windows에서는 그 뒤에 Winsock 라이브러리 `-lws2_32`를 추가합니다.

### 3.3. 두 터미널에서 실행

각 환경의 `extk-1.2/`에서 터미널 두 개를 열고 같은 행의 명령을 차례로 실행해주세요. 첫 번째 터미널에 `READY udp 5001`이 표시된 뒤에 두 번째 명령을 실행합니다.

| 실행 환경 | 첫 번째 터미널 | 두 번째 터미널 |
| --- | --- | --- |
| Linux | `out/dbg/appcore_linux_x64_a.bin --server --test udp --count 1` | `out/udp_once` |
| Windows MINGW64 | `out/dbg/appcore_win32_x64_a.exe --server --test udp --count 1` | `out/udp_once.exe` |

서버는 `PASS udp tx=1 rx=1 tx_bytes=40 rx_bytes=40`, 클라이언트는 `PASS UDP reply (16-byte payload)`를 표시합니다. [응답 생략 시험](appcore-03.md#4-정상-응답과-응답-생략-비교하기)에서는 클라이언트의 종료 상태가 2로 바뀝니다.

## 4. 시험 결과 확인하기

전체 시험을 자동으로 실행할 때는 다음 세 대상 중 필요한 범위를 선택하면 됩니다.

| 대상 | 실행 범위 |
| --- | --- |
| `test-core` | [코어 회귀 시험](../../../libex2/CORE.md#검증)에서 워치, 스트림, 고정 크기 버퍼와 재사용을 확인합니다. |
| `test-appcore` | `appcore --selftest`로 [열두 가지 시험](appcore-01.md#4-열두-가지-자체-시험)을 실행합니다. |
| `test-appcore-full` | 자체 시험을 마친 뒤 플랫폼별 셸 스크립트를 실행합니다. |

Linux x86-64의 `extk-1.2/`에서는 다음 명령을 사용합니다.

```sh
make -j4 test-core test-appcore-full
```

Windows의 MSYS2 셸에서 `extk-1.2/`로 이동해 같은 범위를 확인하려면 다음 명령을 실행합니다.

```sh
make -j4 CONF_SDK=MSYS64 test-core test-appcore-full
```

| 환경 | 자체 시험이 정상일 때 | 이어지는 통합 시험 |
| --- | --- | --- |
| Linux | `SUMMARY pass=12 fail=0 skip=0` | [연결 종료와 응답 누락](../../../appcore/tests/network.sh), [FIFO와 가상 직렬 포트](../../../appcore/tests/device.sh), [부하와 명령 처리](../../../appcore/tests/stress.sh) |
| Windows | `SUMMARY pass=10 fail=0 skip=2` | [TCP, UDP와 명명된 파이프](../../../appcore/tests/win32.sh)로 클라이언트 두 개를 차례로 연결합니다. |

`SUMMARY`는 자체 시험만 집계합니다. 통합 시험은 그 뒤에 실행하므로 `make`가 끝날 때까지 출력을 확인해주세요. 두 플랫폼에서 [TCP 동시 접속 시험](../../../appcore/tests/tcp_peers.py)을 실행하려면 Python 3이 필요합니다. 이 시험에서는 서버 한 개에 클라이언트 16개가 동시에 접속하고, 부하 시험에서는 네 연결로 64 KiB씩 송수신합니다.

Linux에서는 Bash와 GNU coreutils가 필요합니다. `socat`이 없으면 가상 직렬 포트 두 개를 연결하는 통합 시험을 건너뜁니다. 이때도 한 프로세스 안에서 가상 터미널 쌍을 사용하는 `serial` 자체 시험은 실행됩니다.

Windows에서 건너뛴 두 항목은 `local`과 `serial` 자체 시험입니다. 실제 장치에서 연결된 포트를 사용할 때는 [직렬 포트의 경로와 속도 옵션](../../refdoc/ko/app/appcore.md#options)을 확인하면 됩니다.

## 5. 릴리스와 교차 빌드

Linux 호스트의 `extk-1.2/`에서 `appcore`만 릴리스로 빌드하려면 `RELEASE_BUILD=y`를 지정합니다.

```sh
make -j4 RELEASE_BUILD=y appcore
out/rel/appcore_linux_x64_a.bin --selftest
```

Windows의 MSYS2 셸에서는 `extk-1.2/`에서 다음 명령을 실행합니다.

```sh
make -j4 CONF_SDK=MSYS64 release
```

기본 출력 경로는 디버그의 `out/dbg/`에서 릴리스의 `out/rel/`로 바뀝니다. 파일명은 같습니다. `OUTDIR`를 지정하면 그 경로를 그대로 쓰므로 두 구성을 함께 보관할 때는 디렉터리를 나눠주세요.

Linux에서 `CPPFLAGS=-DIOMUX_PPOLL`로 입출력 대기 방식을 바꾸면 `ExWatch`의 메모리 배치도 바뀝니다. `appcore`와 코어는 상위 Makefile에서 함께 빌드할 수 있습니다. 직접 컴파일하는 03편 예제에도 코어와 같은 `-DIOMUX_PPOLL`을 전달해주세요.

### i.MX8용 실행 파일 만들기

i.MX8용 SDK가 설치된 Linux 호스트에서 별도 셸을 열고 `extk-1.2/`로 이동합니다. SDK 환경을 읽은 뒤 AArch64용으로 빌드합니다.

```sh
. /opt/fslc-xwayland/3.3/environment-setup-cortexa53-crypto-fslc-linux
make -j4 CONF_SDK=MX8 appcore
```

디버그 실행 파일은 `out/dbg/appcore_linux_a64_a.bin`입니다. 대상 보드로 옮긴 다음 실행 파일이 있는 디렉터리에서 `./appcore_linux_a64_a.bin --selftest tcp`로 루프백을 확인합니다. 호스트의 가상 직렬 포트 시험과 보드의 실제 포트 시험은 각각 기록해주세요.

## 6. appdemo에서 왕복 시간 확인하기

X11을 사용하는 Linux x86-64에서 두 터미널 모두 `extk-1.2/`에서 시작합니다. 첫 번째 터미널에서 TCP 서버를 실행합니다. `--count`를 생략하면 서버가 다음 연결을 계속 기다립니다.

```sh
out/dbg/appcore_linux_x64_a.bin --server --port 5000
```

`READY tcp 5000`을 확인한 뒤 두 번째 터미널에서 [appdemo 빌드 환경](../../../appdemo/README)을 준비하고 데모를 실행해주세요.

```sh
make -j4 CONF_X11=y appdemo
(cd appdemo && APPDEMO_CORE=127.0.0.1:5000 ../out/dbg/appdemo_x11_x64_exgl_a.bin)
```

메인 윈도우의 제목 위젯에 `appcore TCP`가 표시되고 송신 건수 `TX`와 수신 건수 `RX`가 증가합니다. `RTT`는 마지막으로 검증한 응답의 왕복 시간(ms)이고 `ERR`는 누적 오류 수입니다. 첫 번째 터미널에서 Ctrl+C로 서버를 멈추면 연결 상태가 `retry`로 바뀝니다. 서버를 다시 실행하면 [CoreClient](../../../appdemo/src/coreclient.h)가 새 연결에서 요청을 보냅니다.

### 6.1. 통신 상태가 제목 위젯에 표시되기까지

`appdemo`의 Main Watch에서 `CoreClient::describe()`가 최신 상태를 문자열로 저장합니다. [WndMain::updateFrame()](../../../appdemo/src/view/wndmain.cpp)이 애니메이션을 갱신하면 `postFrame()`이 GUI 스레드에 표시를 요청합니다. 이미 알림이 대기 중이거나 화면을 갱신 중이면 새 알림을 보류합니다. 이때는 여러 응답의 결과가 한꺼번에 화면에 나타날 수 있습니다.

![Main Watch는 GUI 잠금을 잡지 않고 프레임 알림을 보냅니다. GUI 스레드는 GUI 잠금을 유지한 채 Main Watch를 잠시 잠가 상태를 복사하고, 그 잠금을 푼 뒤 제목 위젯을 갱신합니다.](img/appcore-04-02-gui-locks.svg)

[메인 윈도우](../../../appdemo/src/view/wndmain.cpp)는 알림에 담긴 `frameSession`으로 이전 표시 세션에서 뒤늦게 도착한 요청을 걸러냅니다. TCP 연결의 세션 번호와는 별개입니다. 통신 상태 문자열은 GUI 스레드가 표시할 때 복사합니다.

1. GUI 스레드가 GUI 뮤텍스를 잡은 상태로 `presentFrame()`에 들어갑니다. `frameWatch->guard()`로 Main Watch의 뮤텍스를 추가로 잡고 세션을 확인한 뒤 프레임과 상태 문자열을 복사합니다.
2. 복사 구간이 끝나면 Main Watch의 잠금이 풀립니다. 제목이 바뀌었을 때만 `setTitle()`과 `damage()`를 호출합니다. 이때 Main Watch는 다음 응답을 처리할 수 있습니다.
3. 메인 윈도우가 남아 있으면 `finishFrame()`이 Main Watch를 잠시 다시 잠급니다. 표시 중 상태를 해제하고 그 사이에 바뀐 프레임이 있으면 다시 알립니다.

종료할 때도 같은 잠금 순서를 고려합니다. GUI 스레드가 표시를 마치려면 Main Watch의 잠금을 다시 잡아야 할 수 있습니다. [ExApp::runGui()](../../../libex2/extk/exapp.cpp)는 Main Watch의 잠금을 먼저 풀고 `gui.fini()`에서 GUI 스레드가 끝나기를 기다립니다.

### 6.2. 4채널 연결과 설정 변경

두 앱을 [같은 구성으로 빌드](../../refdoc/ko/app/appdemo.md#appcore-연동-방법)한 뒤 `appdemo`에서 `Right Panel` → `Connect 4`를 눌러주세요. 이때는 `APPDEMO_CORE` 지정이나 별도의 서버 실행이 필요하지 않습니다. 오른쪽의 반투명 터미널 네 개에 같은 서버 포트가 표시되고 각 채널의 `RX`가 증가합니다.

`appdemo`는 `appcore` 프로세스 하나를 인자 없이 실행합니다. 표준 입력에 `tcp listen 0`을 보내고 표준 출력의 `READY tcp <port>`에서 포트를 읽습니다. 기본 설정이면 `set 10 256`을 한 번 보낸 뒤 `SET tcp 10 256`을 확인합니다. 이어서 `appdemo`의 `WatchNet`이 소켓 네 개를 같은 포트에 연결합니다. `appcore`의 `WatchNet`은 수락한 소켓 네 개를 `IoMux`에 등록합니다. [4채널 구조도](../../refdoc/ko/app/appdemo.md#4채널-연동-구조)에서 제어 명령을 전달하는 파이프와 시험 데이터를 주고받는 TCP 연결을 확인하면 됩니다.

`Setup`의 첫 탭 `TCP`에서 `Packet size`의 `+`를 한 번 눌러주세요. `appdemo`는 네 채널에서 새 요청을 멈추고 이전 요청의 응답을 모두 검증한 뒤 서버에 `set 10 512` 한 줄을 보냅니다. `SET tcp 10 512`를 확인하면 네 연결 모두 본문 크기를 바꿔 전송을 재개합니다.

![네 채널이 기존 TCP 연결을 유지하고 설정을 한 번만 확인합니다. 설정이 일치하면 네 채널에서 512바이트로 전송을 재개하고, 확인에 실패하면 모두 멈춥니다.](img/appcore-04-03-settings.svg)

[그림 04-03 원본 보기](img/appcore-04-03-settings.svg)

각 터미널에 표시되는 `512 B`는 패킷 본문 크기입니다. TCP로 주고받는 시험 프레임은 [헤더](../../../appcore/src/protocol.h) 24바이트를 합쳐 536바이트입니다. `Target rate`는 채널당 초당 10개로 유지되고 터미널 하단의 `pps`는 실제로 받은 초당 응답 수를 나타냅니다. 연결부터 `Disconnect`를 누른 뒤의 종료 처리까지는 [4채널 처리 순서](../../refdoc/ko/app/appcore.md#4채널-처리-순서)에서 확인하면 됩니다.

## 마치며

자체 시험과 직접 만든 UDP 클라이언트, TCP 상태를 표시하는 GUI 앱이 같은 프레임 형식을 사용합니다. 새 장치를 연결할 때 한쪽은 검증을 마친 서버나 클라이언트로 유지하면 문제가 생긴 범위를 좁힐 수 있습니다.

이것으로 콘솔 앱 appcore 연재를 마칩니다. 다음 글부터는 [libex2](libex2-01.md)로 사용자 경험(UX)을 구현하는 과정을 살펴봅니다. 첫 예제에서는 윈도우에 사각형을 그리고 클릭에 반응하도록 콜백을 연결합니다. 읽어 주셔서 감사합니다.

## 참고

- [mkcore 빌드 시스템과 설정](libex2-06.md)
- [appcore 실행 안내](../../../appcore/README.md) · [appcore 상세 설계서](../../../appcore/SDD.md)
- [제목 위젯의 TCP 연결](../../refdoc/ko/app/appdemo.md#appcore) · [4채널 통신](../../refdoc/ko/app/appdemo.md#connect-4)
