# 콘솔 앱에서 libec2 사용하기

[English](CORE.en.md) · [소스 SDK와 배포 전 확인 사항](SDK.md)

`libec2`는 Linux와 Windows에서 콘솔 앱을 만드는 정적 라이브러리입니다.
[appcore](../appcore/README.md)는 명령을 받아 통신을 시험하고 판정과 통계를 출력합니다.
같은 API로 터미널이나 화면 장치 없이 실행되는 장치 제어 프로그램도 만들 수 있습니다.

`libex2`는 사용자 입력을 위젯에 전달하고 처리 결과를 화면에 표시합니다.
예를 들어 [appdemo](../docs/refdoc/ko/app/appdemo.md#appcore)를 appcore 서버에 연결하면
메인 윈도우의 제목 위젯에 송수신 건수와 왕복 시간이 표시됩니다.
두 라이브러리는 워치, 타이머와 스트림을 처리하는 소스와 호출 규약을 공유합니다.

`libec2`에서 `ExModule::init()`은 최초 스레드를 `exWatchMain`과 `exWatchLast`에 등록합니다.
`exWatchDisp`는 `nullptr`이며 GUI 스레드를 만들지 않습니다.
Windows의 일반 입출력 루프는 `WaitForMultipleObjects()`를 사용합니다.

## 빌드와 링크

`extk-1.2/`의 [상위 Makefile](../Makefile)에서는 라이브러리 이름으로 빌드 대상을
선택합니다.
[libex2/Makefile](Makefile)에서 두 라이브러리를 함께 빌드해도 앱마다 하나만 링크합니다.
`appcore`는 `libec2`를 사용하고 GUI 앱은 `libex2`를 사용합니다.
`appdemo2`와 `appcai`처럼 공용 위젯이 필요한 앱은 `libexux`도 사용합니다.

| Linux에서 `extk-1.2/` 기준으로 실행할 명령 | 빌드 범위 |
| --- | --- |
| `make libec2` 또는 `make -C libex2 libec2` | 콘솔용 정적 라이브러리 |
| `make libex2` 또는 `make -C libex2 libex2` | UX용 정적·공유 라이브러리 |
| `make -C libex2` | 두 구성 모두 |

`make -C libex2`의 `all`, `release`, `install`, `clean` 대상은 두 라이브러리에 모두 적용됩니다.
`libex2`는 EXGL 전용이며 `CONF_X11`은 GUI 빌드에만 적용됩니다.

Linux에서는 `extk-1.2/`에서 다음 명령으로 `libec2`만 릴리스 구성으로 빌드하고 시험합니다.

```sh
make -j4 libec2 RELEASE_BUILD=y
make -j4 test-core RELEASE_BUILD=y
```

Windows에서는 MSYS2 MINGW64 셸의 `extk-1.2/`에서 실행합니다.

```sh
make -j4 CONF_SDK=MSYS64 libec2 RELEASE_BUILD=y
make -j4 CONF_SDK=MSYS64 test-core RELEASE_BUILD=y
```

같은 셸에서 `make -C libex2 CONF_SDK=MSYS64`를 실행하면 두 정적 라이브러리
`out/dbg/libec2_win32_x64.a`와 `out/dbg/libex2_win32_x64.a`를 만듭니다.

[core.mk](core.mk)는 [excu](excu/)의 공통 소스 15개를 빌드합니다.
Linux에서는 [explat_posix.cpp](excu/explat_posix.cpp)를 추가합니다.
Windows에서는 [explat_w32.cpp](excu/explat_w32.cpp)와
[exwatch_w32.cpp](excu/exwatch_w32.cpp)를 추가합니다.
렌더러, 위젯, 윈도우, GUI 메시지와 모달 루프를 제외합니다.
오브젝트 디렉터리를 분리하므로 두 구성은 같은 작업 공간에서 빌드할 수 있습니다.

| 구성 | x86-64 릴리스 산출물 | 소비자 컴파일과 링크 옵션 |
| --- | --- | --- |
| Linux, GCC | `out/rel/libec2_linux_x64.a` | `-std=c++17 -DEX_CORE_ONLY -Ilibex2/excu`와 정적 라이브러리 뒤에 `-pthread` |
| Windows, MSVC 2022 | `build-vs2022/libec2/x64/Release/libec2.lib` | `/std:c++17 /MT /DWIN32 /DEX_CORE_ONLY`와 `Ws2_32.lib` |
| Windows, MSVC 2026 | `build-vs2026/libec2/x64/Release/libec2.lib` | `/std:c++17 /MT /DWIN32 /DEX_CORE_ONLY`와 `Ws2_32.lib` |
| Windows, MSYS2 MinGW-w64 POSIX | `out/rel/libec2_win32_x64.a` | `-std=c++17 -DWIN32 -DEX_CORE_ONLY -Ilibex2/excu`와 정적 라이브러리 뒤에 `-pthread -lws2_32` |

Linux에서 Windows용 코어를 교차 빌드할 때는 툴체인을 지정합니다.

```sh
make -j4 libec2 RELEASE_BUILD=y ARCH=x86_64 \
    CXX=x86_64-w64-mingw32-g++-posix AR=x86_64-w64-mingw32-ar
```

Visual Studio 2022·2026 솔루션에서 `libec2` 프로젝트를 선택하면 코어만 빌드합니다.
[appcore](../appcore/README.md)를 빌드하면 프로젝트 참조로 `libec2.lib`를 함께 만듭니다.
[공통 프로젝트 설정](../mkcore/msvc/core-project.props)은 [core.mk](core.mk)와 같은 Windows 소스를
사용하며 라이브러리 빌드에만 `LIBEX2`를 정의합니다.
앱과 라이브러리에 같은 런타임 옵션을 지정합니다.
Debug는 `/MTd`, Release는 `/MT`입니다.
어느 환경에서든 항상 잠금 없이 동작하는 64비트 원자 연산을 요구합니다.

코어 전용 소스는 [excu2.h](excu/excu2.h)를 첫 번째 EXTK 헤더로 포함합니다.
GUI와 코어 양쪽에서 빌드할 공통 소스는 [extk2.h](extk/extk2.h)를 사용합니다.
코어 빌드에서는 모든 번역 단위에 `EX_CORE_ONLY`를 정의하면 `extk2.h`가 `excu2.h`를 포함합니다.
실행 파일 하나에 두 라이브러리를 함께 링크하면 같은 클래스와 전역 상태가 중복됩니다.
스트림과 워치의 메모리 배치에 영향을 주는 변경이 있으므로 라이브러리, 앱과 플러그인을 함께 다시
빌드합니다.

Linux에서 `CPPFLAGS=-DIOMUX_PPOLL`을 지정하면 ppoll을 사용합니다.
이 옵션은 `ExWatch`의 크기를 바꾸므로 앱과 코어에 같은 값을 지정합니다.
컴파일러나 컴파일 옵션이 바뀌면 같은 출력 경로에서도 코어를 다시 빌드합니다.

## 워치의 경계

[통합 설계](../docs/devnote/22_Integrated_Design.md)에서 콘솔과 GUI의 링크 구성을 비교합니다.
[exthread.h](excu/exthread.h)의 `ExEvCnt`는 여러 스레드가 보낸 신호를 누적합니다.
워치는 `evWake`로 깨어난 뒤 게시 큐에서 실제 작업을 꺼냅니다.
여러 게시가 한 번의 깨우기로 처리될 수 있으므로 신호 횟수로 작업 건수를 판단하지 않습니다.
재귀 잠금에는 `ExMutex`를, 범위가 끝날 때 잠금을 해제하려면 `ExAutoLock`을 사용합니다.

[ExWatch](../docs/refdoc/ko/api/ExWatch.md)의 `init`, `fini`, `process`, `ioAdd`, `ioMod`,
`ioDel`, `post`, `postBatch`와 `ExWatchGroup`은 두 운영체제에서 같은 방식으로 호출합니다.
[공통 코드](excu/exwatch.cpp)는 초기화, 게시, 타이머와 종료를 담당합니다.
`libec2`의 `ExWatch` 생성자는 이름만 받으며 워치에 모달 상태를 저장하지 않습니다.
`libex2`는 [모달 타입](extk/exmodal.h)과 [GUI 루프](extk/exmodal.cpp)를 추가합니다.
두 빌드에서 `ExWatch`의 메모리 배치가 다르므로 앱과 라이브러리의 `EX_CORE_ONLY` 설정을
일치시킵니다.

| 항목 | Linux | Windows |
| --- | --- | --- |
| 기본 대기 | epoll, 선택 사항으로 ppoll | 코어는 `WaitForMultipleObjects`, GUI는 `MsgWaitForMultipleObjectsEx` |
| 워치 깨우기 | 비차단 `eventfd` | 뮤텍스로 보호하는 수동 리셋 이벤트 |
| I/O 슬롯 | epoll은 타이머와 깨우기에 2칸, ppoll은 깨우기에 1칸을 사용합니다. | 코어는 최대 64칸, 모달 루프를 허용한 워치는 최대 63칸입니다. 각각 깨우기에 1칸을 씁니다. |
| 시간 기준 | `CLOCK_MONOTONIC` | `QueryPerformanceCounter` 값을 마이크로초로 변환하고 핸들 대기는 밀리초로 올림 |

`init(16, 0)`은 현재 스레드를 사용합니다.
이 설정에서 앱이 등록할 수 있는 I/O 항목은 기본 epoll에서 14개, Windows에서 15개입니다.
용량 0과 중복 초기화는 실패합니다.
Windows에서는 감시 중인 핸들을 삭제할 때 이전 대기가 끝날 때까지 기다릴 수 있습니다.
보조 워치는 종료를 시작해도 `hookCleanup`에서 자신의 감시 등록을 해제할 수 있습니다.
`ioDel()`이 성공한 뒤 핸들을 닫습니다.
새 등록, 교체와 삭제는 대기 중인 워치를 깨웁니다.

- 스트림과 그 타이머는 같은 워치가 소유합니다.
  다른 스레드는 `post()`로 소유 워치에 작업을 보냅니다.
- 각 워치는 콜백과 데이터 주소를 한 쌍씩 선입선출 큐에 저장합니다.
  `postBatch()`는 빈칸이 충분하면 일괄 등록하고, 부족하면 전체를 거절합니다.
  `postOverflows()`는 공간 부족으로 거절한 횟수를 묶음당 한 번씩 셉니다.
  실패를 호출자에게 알립니다.
  빈칸이 생길 때까지 반복 시도하면 수신이 늦어질 수 있습니다.
- `post()`가 성공하면 작업이 큐에 등록됩니다.
  콜백이 처리를 마쳤는지 확인한 뒤 데이터 슬롯을 재사용합니다.
  게시자와 수신자가 모두 끝날 때까지 콜백과 데이터를 유지합니다.
- `ExWatchGroup`의 비용표는 한 스레드에서 관리합니다.
  등록 실패나 해제 때 같은 비용을 돌려줍니다.
  실행 중인 연결을 자동으로 옮기지는 않습니다.
- Windows GUI에서는 화면 변경을 표시 워치에 전달합니다.
  메시지를 해석하는 동안 화면 잠금을 유지하지 않습니다.

### 워치 용량과 처리 한도 설정

워치보다 먼저 `ExWatch::Storage<32, 8> storage;`를 선언합니다.
등록된 메인 스레드에서 실행하려면 `watch.init(storage, 0)`을 호출합니다.
작업 스레드를 시작하려면 `watch.init(storage)`를 호출합니다.
두 경우 모두 내부 등록을 포함해 I/O 슬롯 32개와 게시 큐 8칸을 확보합니다.
`fini()`가 성공할 때까지 저장소를 같은 주소에 유지합니다.
두 경로는 [할당과 경합 시험](../appdemo/tests/watch_common.cpp)에서 확인할 수 있습니다.

| 설정 | 기본값 | 용도 |
| --- | ---: | --- |
| `Storage<IoSlots, Posts>` | 64칸 | 큐 용량은 1~64 사이에서 2의 거듭제곱으로 선택합니다. |
| `setPostBudget(n)` | 64건 | 큐 용량은 유지하고 한 차례에 처리할 게시 건수를 제한합니다. |
| `setTimerCheckInterval(n)` | 8건 | 게시 콜백을 `n`건 처리할 때마다 활성 타이머를 확인합니다. |

두 설정 함수는 `init()` 전에 호출하며 1~64를 받습니다.
확인 간격은 콜백 건수로 셉니다.
콜백 하나가 오래 걸려도 타이머가 늦어질 수 있습니다.
수신자가 주기적으로 최신 상태만 읽을 때는 `ExWatch::Latest<T>`를 사용합니다.
`publish()`는 워치를 깨우지 않고 읽지 않은 값을 덮어씁니다.
`take()`로 새 값을 꺼내고 `replacements()`로 덮어쓴 횟수를 확인합니다.

## 초기화와 실행 구간 분리

1. `ExModule::init()`, 워치 초기화, 워커 생성, 콜백과 데이터 슬롯 준비, 이름 해석과
   엔드포인트 설정을 마칩니다.
   `init(n, 0)`을 호출한 스레드는 워치의 `enter()` 뒤에 스트림을 구성하고 `process()`를 실행합니다.
2. 각 [ExStream](../docs/refdoc/ko/api/ExStream.md#preparebuffers)에 `prepareBuffers`를 호출하고
   반환값을 검사합니다.
   `open`, `adopt` 또는 `connect`와 수신자·프레이머 등록을 마칩니다.
   워커를 먼저 만들었다면 워커가 준비된 뒤에 외부 입력을 허용합니다.
3. 실행 중에는 준비한 버퍼로 `read`, `peek`, `skip`, `write`를 호출합니다.
   반복 예약은 객체에 링크를 둔 `ExTimer`를 사용합니다.
   수신자를 바꿀 때 [linkDirect](../docs/refdoc/ko/api/ExIoHandle.md#link)와
   [linkFramerDirect](../docs/refdoc/ko/api/ExStream.md#linkframer)를 사용하면 멤버 함수 연결에 힙이
   필요하지 않습니다.
   소유자는 마지막 호출이 끝날 때까지 수신자를 유지합니다.
   호출이 끝나면 `unlinkReceiver()`와 `unlinkFramer()`로 연결을 해제합니다.
4. 먼저 외부 입력과 새 작업 게시를 중단합니다.
   필요한 항목의 전달이 끝났는지 확인한 뒤 종료를 요청합니다.
   소유 워치에서 스트림과 타이머를 정리합니다.
   현재 스레드의 워치는 `leave()` 후 `fini()`를 호출합니다.
   워커는 `fini()`의 성공을 확인한 뒤 참조한 저장소를 회수합니다.
   마지막에 `ExModule::fini()`를 호출합니다.

## 스트림을 만들 때도 힙을 사용하지 않는 구성

`ExStream::Buffers`는 포인터와 용량만 담습니다.
소유자는 실제 배열을 멤버 변수나 정적 저장소, 미리 준비한 메모리 풀에 둡니다.
`prepareBuffers(const Buffers&)`는 배열을 빌려 쓰며, 닫았다가 다시 열어도 계속 사용합니다.
소유자는 스트림이 소멸하거나 새 저장소가 성공적으로 연결될 때까지 배열을 이동하거나 다른 용도로
사용하면 안 됩니다.
저장소를 먼저 선언하면 멤버가 역순으로 소멸할 때 스트림이 먼저 정리됩니다.

```cpp
#include <excu2.h>

struct Channel {
    ExDatagram::Storage<4096, 8192, 64> memory;
    ExDatagram udp;

    bool open(ExWatch& watch, const ExSockAddr& local) {
        return udp.prepareBuffers(memory.buffers()) && udp.open(&watch, local);
    }
};
```

- 이 예제는 UDP 소켓을 엽니다.
  수신하려면 `linkFramerDirect()`와 `linkDirect()`로 프레이머와 수신자를 연결합니다.
  [실행 가능한 예제](../appdemo/tests/stream_storage.cpp)에서 사용자 배열과 목적지 보존을 확인할 수
  있습니다.
- 바이트 스트림은 `ExStream::Storage<4096, 8192>`를 사용하거나
  `ExStream::Buffers b{rx, sizeof rx, tx, sizeof tx}`처럼 `uint8` 배열을 직접 전달합니다.
  사용하지 않는 방향은 포인터와 크기를 각각 `nullptr`와 0으로 지정합니다.
  UDP와 TCP 소켓을 열 때는 양방향이 필요합니다.
- 데이터그램용 배열을 직접 구성할 때는 `lengths`와 `destinations`에 각각 `size_t`와 `ExSockAddr`
  배열을 전달합니다.
  `recordCount`와 `destinationCount`는 원소 수이고 나머지 용량은 바이트 수입니다.
  `scratch`는 링 경계에 걸친 데이터그램을 보내는 동안 사용합니다.
- Windows 파일, 직렬 장치와 파이프의 중첩 입출력에는 핸들마다 `ExStream::Async` 한 개를 준비하고
  `b.async = &io`를 지정합니다.
  소켓에는 필요 없습니다.
  외부 저장소를 지정하고 중첩 입출력 상태를 빠뜨리면 핸들을 열 때 `EINVAL`로 실패합니다.
  [파이프 예제](../appdemo/tests/core_runtime.cpp)를 참고하면 됩니다.
- `usesExternalBuffers()`로 현재 저장소의 소유 방식을 확인합니다.
  크기가 부족하거나 범위가 겹치면 `prepareBuffers()`가 `EINVAL`로 실패하고 기존 설정은 유지됩니다.
  연결 중이거나 닫은 뒤 읽지 않은 입력이 남아 있으면 `EBUSY`입니다.
  내부 할당 방식에서 외부 방식으로 바꾸면 이전 저장소를 해제합니다.
- `ExWatch::init(n)`은 슬롯과 큐를 할당합니다.
  `link()`와 `linkFramer()`의 수명 관리, `readAll()`의 문자열,
  이름 해석, 긴 장치 경로, FIFO 이름 저장과 사용자 콜백·로그는 별도 할당이 생길 수 있습니다.
  수신 연결을 처리하는 서버는 `accept(ExSocket&)`에 넘길 소켓과 버퍼도 미리 준비합니다.
  계측 범위에는 OS 내부, 동적 라이브러리, 드라이버와 GUI 렌더링이 포함되지 않습니다.

## 스트림 크기 결정

준비 단계를 생략하면 처음 여는 방향에 필요한 저장소를 내부에서 확보합니다.
기본 입력과 최대 입력은 모두 64 KiB입니다.
출력 한도는 쓰기 방식에 맞춰 나누었습니다.

| 유형 | 기본 출력 | 용도 |
| --- | ---: | --- |
| `ExStream`, `ExSerial`, `ExIoFifo` | 64 KiB | 한 번의 송신 처리 한도와 같은 크기입니다. |
| `ExSocket` | 256 KiB | 연결 직후 큰 바이트 블록을 대기열에 넣는 경우를 지원합니다. |
| `ExDatagram` | 8 KiB, 64칸 | 96바이트 패킷 64개를 보류할 수 있습니다. |

큰 대기열이 필요하면 열기 전에 `prepareBuffers(65536, 1048576, 256)`처럼 지정합니다.
`setBufferLimits()`는 이미 확보한 범위에서 논리 한도를 조정합니다.
물리 용량을 바꿀 때는 닫고 남은 입력을 소비한 뒤 다시 준비합니다.

- 바이트 스트림의 버퍼 요청량은 입력과 출력 용량의 합입니다.
- [ExDatagram](../docs/refdoc/ko/api/ExDatagram.md)은 출력이 있을 때 `min(출력 용량, 65536)`바이트와
  `슬롯 수 × (sizeof(size_t) + sizeof(ExSockAddr))`바이트를 더합니다.
  목적지를 함께 저장하므로 `setPeer()`가 이미 대기 중인 패킷을 바꾸지 않습니다.
- x86-64에서 길이가 8바이트, 주소가 136바이트이면 기본 UDP 저장소는 91,136바이트입니다.
  `prepareBuffers(4096, 8192, 64)`는 29,696바이트를 요청합니다.
  같은 크기의 `Storage`를 소유자가 제공해도 실제 배열이 차지하는 공간은 같습니다.
  객체, 연결, 스레드 스택, Windows 중첩 입출력 저장소와 운영체제의 소켓 버퍼는 별도로 계산합니다.
- 기본 UDP 설정에서 대기열이 비었다면 8 KiB를 넘는 데이터그램도 64 KiB까지 즉시 전송을 시도합니다.
  OS가 즉시 받지 못하면 보류할 공간이 없으므로 `ENOBUFS`로 거절합니다.
  `prepareBuffers()`나 `setBufferLimits()`로 한도를 직접 정하면 즉시 전송에도 지정한 한도가
  적용됩니다.
- 최대 수신 프레임 길이와 처리 지연 중 쌓일 바이트 수를 확인합니다.
  송신 쪽은 대기 중인 총 바이트와 패킷 수를 따로 계산합니다.
  예를 들어 96바이트 패킷 64개는 6,144바이트와 64칸이 필요합니다.
  빈 데이터그램도 한 칸입니다.
  `pending()`과 `pendingRecords()`, `peakPending()`, `peakRecords()`, `outputOverflows()`를 함께
  확인합니다.
- `write()`는 용량 초과 시 기존 내용을 보존하고 `ENOBUFS`로 실패합니다.
  `sendTo()`는 큐를 거치지 않습니다.
  한 번의 전송 처리는 64 KiB 또는 쓰기 시도 64회 중 먼저 도달한 한도에서 양보합니다.
  Linux에서 자발적으로 양보하면 1ms 뒤 재시도를 예약합니다.
  운영체제가 `EAGAIN`을 반환한 경우에는 쓰기 알림을 기다립니다.
  Windows는 자체 이벤트로 남은 작업을 알립니다.
  전송 완료는 상대편의 수신 확인과 구분합니다.

## 검증

같은 Linux 호스트에서 할당 계측을 켠 릴리스 빌드 두 개를 비교합니다.
명령은 `extk-1.2/`에서 실행합니다.
각 빌드를 한 번씩 예열한 뒤 실행 순서를 바꿔 가며 측정합니다.
송수신 건수가 목표와 다르거나 큐가 넘치면 비교에 실패합니다.
시험 중 오류, 힙 할당이나 해제가 발생해도 실패합니다.
CSV는 새 파일 경로를 지정합니다.

```sh
python3 appcore/tests/compare.py earlier/appcore_linux_x64_a.bin out/rel/appcore_linux_x64_a.bin --csv samples.csv
```

- `extk-1.2/`에서 `make test-appcore`로 [appcore](../appcore/README.md)의 자체 시험을 실행합니다.
  Linux 호스트에서는 `make test-appcore-full`로 프로세스 간 통신과 부하 시험도 실행합니다.
- Linux의 `extk-1.2/`에서 `bash appdemo/tests/library_links.sh`를 실행하면
  [링크 검사](../appdemo/tests/library_links.sh)가 `make -n`으로 두 렌더러의 빌드 명령과
  각 앱이 링크하는 라이브러리를 확인합니다.
- Linux의 `extk-1.2/`에서 `bash appdemo/tests/core_build.sh`를 실행하면
  [빌드 시험](../appdemo/tests/core_build.sh)이 릴리스 설정 전달, 헤더 의존성과 같은 출력 경로에서의
  epoll → ppoll → epoll 전환을 확인합니다.
- [core_runtime.cpp](../appdemo/tests/core_runtime.cpp)는 FIFO 재연결, UDP 수신, 워치 간 512회
  왕복과 송신 보류 중 목적지 변경을 확인합니다.
- [watch_common.cpp](../appdemo/tests/watch_common.cpp)는 동시 게시, 64건 일괄 게시와 큐 재사용,
  다른 스레드의 등록 변경과 정리 훅의 감시 해제를 확인합니다.
  외부 큐 1칸과 4칸을 사용해 묶음 거절, 초과 횟수, 최신 값 교체와 종료 후 재사용도 검사합니다.
- [stream_fixed.cpp](../appdemo/tests/stream_fixed.cpp)는 링 경계, 빈 패킷, 포화, 잘린 데이터그램과
  송신 재개를 확인합니다.
  입력 한도를 넘긴 데이터그램도 유휴 시간을 갱신하는지 확인합니다.
  Linux에서는 상대가 송신만 종료한 뒤 `flushAndClose()`를 호출해도 출력을 모두 보내는지 검사합니다.
- [stream_storage.cpp](../appdemo/tests/stream_storage.cpp)는 준비된 워치 위에서 스트림 생성 전부터
  소멸까지 외부 저장소 사용, 겹침 거부, 실패 후 재사용, 링 경계와 수신자 직접 연결을 검사합니다.
- `make test-core`는 각 검사 구간에서 [할당 계측기](../appdemo/tests/watch_alloc.h)가 포착한
  할당·해제가 있으면 실패합니다.
  GNU 링커의 `--wrap`을 지원하지 않거나 별도 검사기를 사용할 때는 `CHECK_ALLOC=n`으로 기능 시험만
  실행합니다.
- Linux에서 [stream_bench.sh](../appdemo/tests/stream_bench.sh)에 비교 기준 커밋과 사용 가능한 CPU
  번호를 전달하면 시간 측정용과 할당 측정용 실행 파일을 나눠 비교합니다.
  기본은 EXGL 빌드끼리 비교하고 `HEADLESS=y`일 때는 변경한 코어를 기존 EXGL 빌드와 비교합니다.
  `OWNER_BUFFERS=y`를 지정하면 변경한 쪽에서 용량을 지정하는 시험에 외부 저장소를 사용합니다.
  아래 명령은 CPU 4를 사용할 수 있는 Linux x86-64 환경을 가정합니다.
  지연 상한은 실제 장치에서 검증합니다.

```sh
HEADLESS=y OWNER_BUFFERS=y ROUNDS=12 bash appdemo/tests/stream_bench.sh 8f6c6bb 4
```
