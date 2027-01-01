# [libec2-01] libec2 시작하기와 기본 API

[English](en/libec2-01.md)

[전체 목록](README.md) · 게시글 01 · [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=1) · [블로그 원문](https://www.execunix.net/2026/12/libex2-api-extk-12.html) · [다음 글](libec2-02.md)

## 개요

**libec2**는 Linux와 Windows에서 콘솔 앱을 만드는 정적 라이브러리입니다. 장치에서 데이터를 읽고 정해진 시간 안에 응답했는지 확인하거나, 시험 결과를 한 줄씩 출력하는 프로그램에 사용할 수 있습니다. 화면 장치가 없는 환경에서도 동작합니다.

100 ms마다 콘솔에 `tick 1`부터 `tick 3`까지 출력하고 종료하는 프로그램을 만듭니다. 콜백, 이벤트 루프와 타이머는 [libex2](libex2-01.md)에서 위젯을 만들 때도 같은 방식으로 사용합니다.

**핵심 요약**

- `excu2.h` 하나로 코어의 공개 API를 모두 쓸 수 있습니다. X11, Cairo와 글꼴 라이브러리는 필요하지 않습니다.
- `ExModule::init()`으로 등록한 Main Watch를 `init(n, 0)`으로 준비하면 새 스레드를 만들지 않고 현재 스레드에서 루프를 실행합니다.
- `ExMsg`, 위젯, 윈도우와 모달 루프는 콘솔용 `libec2`에 없습니다. 다른 워치에는 `post()`나 `ExEvCnt`로 일을 알립니다.

**목차**

1. [코어에 들어 있는 기능](#1-코어에-들어-있는-기능)
2. [첫 프로그램 빌드하고 실행하기](#2-첫-프로그램-빌드하고-실행하기)
3. [프로세스의 시작과 종료](#3-프로세스의-시작과-종료)
4. [기본 타입과 유틸리티](#4-기본-타입과-유틸리티)
5. [RTTI 없이 타입 확인하기](#5-rtti-없이-타입-확인하기)

## 1. 코어에 들어 있는 기능

[appcore](appcore-01.md)는 통신 시험 결과를 콘솔에 출력합니다. [appdemo](appcore-04.md#6-appdemo에서-왕복-시간-확인하기)를 appcore 서버에 연결하면 송수신 건수와 왕복 시간을 제목 위젯에서도 볼 수 있습니다. 두 앱 모두 소켓으로 통신합니다. `appdemo`는 `libex2`로 입력을 처리하고 위젯을 다시 그립니다.

![공통 소스에서 콘솔용 libec2와 GUI용 libex2를 별도로 빌드합니다. appcore는 시험 결과를 출력하고 appdemo는 서버와 통신하며 제목 위젯을 갱신합니다.](img/libec2-01-01-console-ux.svg)

[core.mk](../../../libex2/core.mk)는 [excu](../../../libex2/excu/)의 소스를 `EX_CORE_ONLY`로 컴파일해 `libec2`를 만듭니다. [GUI 빌드](../../../libex2/target-ar/Makefile)에서는 같은 소스를 이 매크로 없이 컴파일하고 [exgl](../../../libex2/exgl/)과 [extk](../../../libex2/extk/)를 더해 `libex2`를 만듭니다. 두 라이브러리가 각각 `ExWatch`를 구현하므로 실행 파일마다 둘 중 하나만 링크해주세요.

`appcore`는 [`<excu2.h>`](../../../libex2/excu/excu2.h)를, `appdemo`는 [`<extk2.h>`](../../../libex2/extk/extk2.h)를 포함합니다. 다음 표의 기능은 두 헤더에서 모두 사용할 수 있습니다.

| 기능 | 클래스와 함수 | 살펴볼 곳 |
| --- | --- | --- |
| 콜백과 수명 | `ExCallback`, `ExCallbackList`, `ExListenerList`, `ExLink`, `ExLife` | [libec2-02](libec2-02.md) |
| 이벤트 루프 | `ExWatch`, `ExWatchGroup` | [libec2-03](libec2-03.md) · [ExWatchGroup 레퍼런스](../../refdoc/ko/api/ExWatch.md#exwatchgroup) |
| 시간, 신호와 스레드 | `ExTimer`, `ExEvCnt`, `ExMutex`, `ExAutoLock`, `ExThread` | [libec2-04](libec2-04.md) |
| 스트림과 통신 | `ExStream`, `ExIoFifo`, `ExSerial`, `ExSocket`, `ExDatagram`, `ExServer` | [ExStream 레퍼런스](../../refdoc/ko/api/ExStream.md) |
| 타입 확인 | `ExObject`, `ExIsBase()`, `ExIsType()` | [5절](#5-rtti-없이-타입-확인하기) |

다음 기능은 `libex2`에만 있습니다.

- 위젯 기반 클래스 `ExWidget`, 윈도우, 캔버스, 렌더링과 이미지
- `ExApp`과 `ExMainLoop()`, 모달 루프
- `ExMsg`, `ExPostMessage()`, `ExEmitMessage()`와 `WM_*` 메시지 처리

버퍼 크기 결정과 힙 없이 스트림을 여는 방법은 [콘솔 앱에서 libec2 사용하기](../../../libex2/CORE.md)에서 확인하면 됩니다.

## 2. 첫 프로그램 빌드하고 실행하기

다음 프로그램은 100 ms 간격으로 세 줄을 출력한 뒤 종료합니다.

```cpp
#include <excu2.h>
#include <cstdio>

static ExWatch gMain("Main");

int main(int argc, char* argv[]) {
    if (!ExModule::init(&gMain, argc > 0 ? argv[0] : "")) return 1;
    if (!gMain.init(16U, 0U)) {
        ExModule::fini();
        return 2;
    }
    gMain.enter();

    ExTimer tick;
    tick.init(&gMain, [](void*, ExTimer* timer, ExCbInfo*) -> uint32 {
        const uint32 count = ++timer->u32[0];
        std::printf("tick %u\n", count);
        if (count == 3U) gMain.setHalt();     // 루프 종료 요청
        return Ex_Continue;
    }, nullptr);
    tick.start(100U, 100U);                   // 100ms 뒤부터 100ms 간격

    gMain.process();                          // setHalt()까지 실행

    tick.fini();
    gMain.leave();
    gMain.fini();
    ExModule::fini();
}
```

Linux x86-64에서 C++17을 지원하는 GCC와 GNU Make를 준비하고 위 예제를 `/tmp/first.cpp`로 저장해주세요. `extk-1.2/`에서 다음 명령을 실행합니다.

```sh
make -j"$(nproc)" libec2
g++ -std=c++17 -DEX_CORE_ONLY -Ilibex2/excu /tmp/first.cpp \
    out/dbg/libec2_linux_x64.a -pthread -o /tmp/first
/tmp/first
```

디버그 로그를 제외하면 다음과 같이 출력됩니다.

```text
tick 1
tick 2
tick 3
```

[excu2.h](../../../libex2/excu/excu2.h)를 첫 EXTK 헤더로 포함하면 `EX_CORE_ONLY`가 자동으로 정의됩니다. 콘솔 프로그램이 여러 소스 파일로 나뉘어 있다면 예제처럼 모든 파일을 `-DEX_CORE_ONLY`로 컴파일해주세요. 이 매크로를 정의하면 [ExWatch](../../../libex2/excu/exwatch.h)에서 GUI 모달 루프 상태를 제외하므로 객체의 메모리 배치가 달라집니다.

[소스 SDK](../../../libex2/SDK.md)는 Python 3.8 이상을 설치한 Linux의 `extk-1.2/`에서 `make sdk-core`로 만듭니다. 기본 산출물인 `pkg/sdk/libec2.zip`에는 코어 소스, 빌드 규칙과 시험이 들어 있습니다. SDK에는 `<extk2.h>` 등 GUI 헤더가 없으므로 `<excu2.h>`를 사용해주세요.

## 3. 프로세스의 시작과 종료

코어 프로그램은 `ExApp::init()` 대신 [ExModule::init()](../../../libex2/excu/exmodule.cpp)으로 시작합니다. Linux에서는 로그에 남길 `pathname`으로 `argv[0]`을 넘깁니다. 인자가 없으면 빈 문자열을 넘겨 실행 파일의 전체 경로를 사용합니다.

```text
ExModule::init(&gMain, pathname) // 현재 스레드를 Main Watch로 등록
gMain.init(16U, 0U)              // 새 스레드 없이 감시 목록과 깨우기 이벤트 준비
gMain.enter()                    // 루프를 실행하기 전에 잠금
gMain.process()                  // setHalt()까지 타이머와 I/O 처리
gMain.leave()
gMain.fini()                     // 감시 목록과 게시 큐 정리
ExModule::fini()                 // 프로세스 등록 해제
```

`init(n, 0)`으로 준비한 메인 스레드는 `leave()` 다음에 `fini()`를 호출합니다. 작업 스레드를 만들었다면 Main Watch보다 먼저 `fini()`로 종료해주세요. `fini()`는 스레드가 끝날 때까지 기다립니다.

| 전역 포인터 | 코어에서의 값 |
| --- | --- |
| `exWatchMain` | `ExModule::init()`에 넘긴 Main Watch |
| `exWatchLast` | 같은 Main Watch. `ExTimer::init(nullptr, …)`의 기본 대상 |
| `exWatchDisp` | `nullptr`. GUI 메시지를 처리할 워치가 없음 |

## 4. 기본 타입과 유틸리티

정수형은 `int32`, `uint32`, `int64`, `uint64`, 실수형은 `float32`, `float64`를 씁니다.

| 함수 | 설명 |
| --- | --- |
| `ExGetTickCount()` | 워치와 타이머가 사용하는 단조 시각을 µs로 반환 |
| `ExGetCurrentTime(ExTimeVal*)` | 현재 날짜와 시각 조회 |
| `exmsleep(ms)`, `exusleep(us)` | 호출한 스레드를 잠시 멈춤 |

워치의 콜백 안에서 `exmsleep()`으로 기다리면 그 워치의 다른 타이머와 I/O도 멈춥니다. 나중에 할 일은 [ExTimer](libec2-04.md#1-extimer로-시간-예약하기)로 예약해주세요.

## 5. RTTI 없이 타입 확인하기

RTTI를 끈 환경에서도 타입을 확인할 수 있도록 [ExObject](../../../libex2/excu/exobject.h)에서 자체 타입 정보를 제공합니다. `ExWatch`와 `ExThread`도 이 타입 정보를 사용합니다.

```cpp
#include <excu2.h>
#include <cassert>

class Sensor : public ExWatch {
public:
    Sensor() : ExWatch("Sensor") {}
    Ex_DECLARE_TYPEINFO(Sensor, ExWatch);
};

int main() {
    Sensor sensor;
    ExWatch* watch = &sensor;
    assert(ExIsBase<ExWatch>(watch));
    assert(ExIsType<Sensor>(watch));
    assert(!ExIsType<ExWatch>(watch));
}
```

`ExIsBase<T>()`는 `T`이거나 `T`에서 파생된 객체인지, `ExIsType<T>()`는 정확히 `T`인지 확인합니다. 위젯에 적용한 예는 [libex2 API 레퍼런스](libex2-01.md#14-rtti-대체-exobject)에서 확인하면 됩니다.

## 마치며

`first.cpp`에서 사용한 타이머와 이벤트 루프는 화면 라이브러리 없이도 동작합니다. `libec2`와 `libex2`가 공유하는 API로 통신이나 제어 코드를 작성하면 장치용 프로그램과 관제 화면에서 같은 소스를 쓸 수 있습니다.

다음 글에서는 타이머와 I/O가 공통으로 사용하는 `ExCallback`의 구조를 살펴봅니다. 읽어 주셔서 감사합니다.

## 참고

- [통합 설계와 이관 안내](../../devnote/22_Integrated_Design.md)
- 소스: [github.com/execunix/extk](https://github.com/execunix/extk) (`extk-1.2/libex2/core.mk`, `excu2.h`, `exmodule.cpp`, `exobject.h`)
- [콘솔 앱에서 libec2 사용하기](../../../libex2/CORE.md)
- [한국어 API 레퍼런스](../../refdoc/ko/api/README.md)
- 라이선스: MPL-2.0
