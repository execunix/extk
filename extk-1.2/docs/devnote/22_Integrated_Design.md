# EXTK 1.2 통합 설계와 이관 안내

[English](en/22_Integrated_Design.md)

[개발 노트 목록](README.md) · [설계 근거](../../../DESIGN.md) · [API 색인](../refdoc/ko/api/README.md) · [앞선 글 21편](21_ExTk_Library_Layout.md) · [다음 글 23편 · exDrawText 호출 경로와 배치 재사용](23_DrawText_Call_Paths.md)

2026-12-29 · `2048839d`에서 분기한 뒤 `cbb32ed3`까지의 9개 커밋과 이후 작업 트리 · [커밋별 설계 결정과 검증 결과](../../../DESIGN.md#14-브랜치-작업-이력과-적용-결과)

[appdemo](../../appdemo/)에서 패널을 움직이는 데는 `libex2`만 필요합니다. [appdemo2](../../appdemo2/)에서 리스트뷰를 스크롤하거나 한글을 입력할 때는 `libexux`도 사용합니다. 두 앱은 같은 그래픽 코어를 사용합니다.

**설계 결론** — 콘솔과 GUI는 공통 소스를 각자의 설정으로 빌드합니다. GUI 앱은 필요한 위젯에 따라 링크할 라이브러리를 정하고 그리기 방식도 직접 선택합니다. [20편](20_ExTk_Library_Design.md)과 [21편](21_ExTk_Library_Layout.md)에서 검토한 네 소스 디렉터리와 공개 헤더를 적용했습니다. 공용 위젯과 빌더 런타임을 제공하는 `libexux`는 GUI 코어 `libex2`에 의존합니다.

---
## 1. 앱별 헤더와 링크 순서

| 용도 | 공개 헤더 | 정적 링크 순서 | 예제 |
| --- | --- | --- | --- |
| 콘솔과 통신 | [`<excu2.h>`](../../libex2/excu/excu2.h) | `libec2` | [appcore](../../appcore/) |
| 위젯 트리와 직접 그리기 | [`<extk2.h>`](../../libex2/extk/extk2.h) | `libex2` | [appdemo](../../appdemo/) |
| 공용 위젯과 레이아웃 | [`<exux2.h>`](../../libex2/exux/exux2.h) | `libexux` → `libex2` | [appdemo2](../../appdemo2/), [apptetris](../../apptetris/), [appcai](../../appcai/) |
| XML 화면, 프로젝트, 코드 생성 | [`<exbuilder.h>`](../../libex2/exux/exbuilder.h) | `libexux` → `libex2` | [appkodi](../../appkodi/), [extkbldr](../../extkbldr/) |

시스템 라이브러리는 표의 라이브러리 뒤에 둡니다. `libex2`도 [excu](../../libex2/excu/)의 코드를 직접 빌드하므로 실행 파일마다 `libec2`와 `libex2` 중 하나만 링크합니다. 콘솔 구성에서는 모든 번역 단위에 `EX_CORE_ONLY`를 적용합니다. GUI 구성은 [exgl](../../libex2/exgl/)의 그래픽 연산과 [extk](../../libex2/extk/)의 윈도우, 메시지, 모달 루프를 포함합니다.

[exux](../../libex2/exux/)에는 `libexux`의 [빌드 규칙](../../libex2/exux/Makefile), [시험](../../libex2/exux/tests/), [안내서](../../libex2/exux/README.md)와 빌더 런타임을 함께 둡니다. [편집기](../../extkbldr/src/)는 호스트에서 별도로 빌드합니다.

[라이브러리 의존 관계](21_ExTk_Library_Layout.md#23-현재-라이브러리의-의존-관계)에서 소스 디렉터리와 실제 빌드 대상을 대조할 수 있습니다. [appcore 설계서](../../appcore/SDD.md)는 응답을 검증해 송신을 계속할지 결정하는 과정을, [appdemo 설계서](../../appdemo/SDD.md)는 채널 결과를 화면에 반영하는 과정을 설명합니다.

---
## 2. 위젯 계층과 XML

![ExWidget에서 직접 파생되는 다섯 클래스와 ExBasic 아래의 표준 위젯](img/22-01-widget-hierarchy.svg)

[위젯 계층도 원본 보기](img/22-01-widget-hierarchy.svg) · [API 계층도와 C++ 예제](../refdoc/ko/api/ClassHierarchy.md#libexux)

화살표는 C++ 상속 방향을 나타냅니다. 화면에서 어느 위젯이 다른 위젯을 포함하는지는 생성할 때 전달한 부모가 결정합니다. 예를 들어 `ExPanel`의 자식으로 만든 `ExButton`은 `ExLabel`을 상속합니다.

| 역할 | 선언과 생성 방법 | 적용 범위 |
| --- | --- | --- |
| 공통 속성과 이벤트 | [ExBasic](../../libex2/exux/exbasic.h) | ID, 위치, 크기, 앵커, 외관, `findById()`와 `on()`을 제공합니다. |
| 이미지 전용 | `<Image>` → `ExLabel::createImage()` | `src`와 `fit`을 사용합니다. 이미지가 없으면 빈 이미지 표식을 그립니다. |
| 이미지와 텍스트 | `<Label>` → `ExLabel::create()` | `src`, `fit`에 `text`, `align`, `valign`을 더합니다. `src`가 비어 있으면 텍스트만 그립니다. |
| C++ 버튼 | [ExButton](../../libex2/exux/exbutton.h) | `ExLabel`의 이미지와 텍스트를 상속합니다. 정수 명령 ID와 문자열 위젯 ID를 구분합니다. |
| XML 버튼 | `<Button>` → `ExXmlButton` | `ExBasic`을 직접 상속하고 `Press`, `Release`, `Click`을 전달합니다. |

`<Resources>` 안의 `<Image>`는 리소스를 등록합니다. 화면의 `<Image>`는 그 리소스를 표시합니다. 두 표시 태그의 C++ 타입이 같아도 [등록표](../../libex2/exux/exbasic.cpp)의 속성과 생성 함수가 다릅니다. [코드 생성기](../../libex2/exux/excodegen.cpp)는 `ExClass::cppFactory`로 생성 함수를 고르므로 XML 로더와 같은 속성을 제공합니다.

[위젯 트리 예제](../extk.api/intro/libex2-05.md#11-위젯-상속-계층도)는 패널에서 버튼을 떼어 내고 `getParent()`와 `ExIsBase<ExLabel>()`을 각각 확인합니다. 패널과 버튼의 연결을 끊어도 레이블에서 상속한 이미지와 텍스트 기능은 그대로 남습니다.

---
## 3. 이벤트, 메시지와 수명

| 작업 | 동작과 주의점 |
| --- | --- |
| 스레드 깨우기 | [ExEvCnt](../../libex2/excu/exthread.h)는 신호를 누적합니다. `ExWatch`는 `evWake`를 사용합니다. 재귀 잠금은 `ExMutex`, 범위 잠금은 `ExAutoLock`을 사용합니다. |
| 위젯 이벤트 | [ExEvent](../../libex2/exux/excore.h)는 `Click`, `Change`, `Press`, `Release`를 구분합니다. 생성한 핸들러의 인자는 `ExBasic& sender, int32 value`입니다. |
| 워치에 작업 게시 | [ExWatch](../refdoc/ko/api/ExWatch.md)는 콜백과 데이터 주소를 저장합니다. 기본 큐는 64칸입니다. `postBatch()`는 전체를 넣을 공간이 있어야 성공합니다. 작업이 끝날 때까지 두 객체를 유지합니다. |
| GUI 메시지 전달 | 256칸인 [ExMsgFifo](../refdoc/ko/api/ExMsgFifo.md)는 잠금 안에서 [ExMsg](../refdoc/ko/api/ExMsg.md)를 복사합니다. `u64[2]`는 16바이트입니다. 포인터가 가리키는 객체의 수명은 발신자가 관리합니다. |
| 모달 응답 | `exWatchDisp`가 지정되면 그 워치에서만 [GUI 모달 루프](../../libex2/extk/exmodal.cpp)에 진입합니다. 호출마다 `ExModalCtrl`을 등록합니다. `ExModalHandle`마다 첫 응답만 기록하고 가장 안쪽 호출부터 복귀합니다. |

`ExApp::runGui()` 실행 중에는 Main Watch가 공통 입출력을, GUI 스레드의 `exWatchDisp`가 입력, 모달 루프와 화면 갱신을 맡습니다. [ExPostMessage()](../../libex2/extk/exmessage.cpp)는 메시지를 넣고 필요할 때 `exWatchDisp`를 깨웁니다. `ExMsgFifo::post()`는 큐에만 넣습니다. [ExDialog::exec()](../../libex2/exux/exdialog.cpp)에는 `*exWatchDisp`를 전달합니다.

[코어 설정](../../libex2/CORE.md)에서 게시 큐 용량, 한 회차에 처리할 건수와 타이머 확인 간격을 따로 정합니다. [타이머](../refdoc/ko/api/ExTimer.md)는 `start()`의 밀리초 지연 외에 `startUs()`와 `startAt()`으로 상대·절대 시각을 마이크로초 단위로 받습니다.

[스트림](../refdoc/ko/api/ExStream.md)은 송신량과 쓰기 시도 횟수를 제한해 다른 입출력에 실행 기회를 줍니다. [요청 관리 코드](../../appcore/src/protocol.h)는 응답의 세션, 순번, 크기와 시각을 확인합니다. 바이트를 수신한 시점과 유효한 응답을 확인한 시점을 구분합니다. 스트림의 시간 초과 오류는 `EX_TIMEDOUT`으로 비교합니다.

### 3.1. 메시지를 받아 화면을 갱신하는 순서

![ExPostMessage가 메시지를 복사한 뒤 GUI 스레드의 워치가 메시지, 만료 타이머, 화면 출력, 위젯 수거와 I/O 대기를 처리하는 순서](img/22-02-gui-dispatch.svg)

[메시지 처리 흐름 원본 보기](img/22-02-gui-dispatch.svg)

[GUI 루프](../../libex2/extk/exmodal.cpp)의 `dispatch()`는 한 번에 메시지를 최대 64건 처리합니다. 이어서 만료 타이머를 최대 64건 호출합니다. 두 한도는 독립적입니다. 메시지가 남아 있으면 다음 I/O 대기 시간을 0으로 정해 입력도 확인합니다. Windows에서는 내부 메시지가 계속 들어와도 여덟 번째 처리 차례마다 운영체제 큐를 먼저 확인합니다.

[워치에 게시한 작업](../../libex2/excu/exwatch.cpp)은 `evWake`의 깨우기 콜백에서 처리합니다. 중첩 모달 루프에 들어갈 때도 남은 게시 작업을 확인합니다. 기본 설정에서는 게시 콜백 8건마다 타이머 기한을 확인하고, 만료된 타이머가 있으면 남은 작업을 다음 차례로 미룹니다. 큐 용량과 한 차례의 실행 건수는 따로 설정합니다.

| 처리 경계 | 다음 동작 |
| --- | --- |
| 수신자가 사라진 메시지 | [ExMsgFifo](../../libex2/extk/exmessage.cpp)는 만료된 항목을 건너뜁니다. 큐가 가득 차면 만료된 칸을 회수하고 남은 순서를 유지합니다. 그래도 자리가 없으면 게시가 실패합니다. |
| 응답 중에 열린 다른 대화상자 | [중첩 호출](12_Sync_Popup_Nested_Loop_Design.md)은 안쪽부터 복귀합니다. [비동기 대화상자](13_Async_Popup_Completion.md)는 완료 함수를 호출하기 전에 슬롯을 반환합니다. |
| 통신 콜백이 스트림을 닫거나 교체 | [ExGate](16_ExGate_Design.md)가 대상의 수명을 확인하고 [ExStream](15_ExStream_Design.md)이 연결 변경을 확인합니다. 이전 연결의 처리를 새 연결에서 이어 가지 않습니다. |
| 분리된 GUI 스레드가 종료 | [ExApp::runGui()](../../libex2/extk/exapp.cpp)는 Main Watch의 잠금을 풀고 GUI 스레드의 종료를 기다립니다. 이전 세션의 메시지를 비우고 워치 포인터를 복원합니다. |

[윈도우 메시지와 스레드](11_Window_Message_Thread_Design.md)에서 단일 스레드와 분리 실행의 차이를, [타이머 설계](18_ExTimer_Intrusive_Red_Black_Tree.md)에서 예약 시각과 실제 호출 시각이 달라지는 조건을 확인하면 됩니다.

---
## 4. 그리기와 저장소

입력 처리기나 타이머에서 위젯 상태를 바꾸고 `damage()`로 갱신을 요청합니다. [ExRender](../../libex2/extk/exrender.cpp)가 가시 영역을 계산하면 [ExDrawFunc](../../libex2/extk/excbfunc.h)와 `paint()`에서는 위젯 상태를 읽고 지정된 영역에만 그립니다. **Draw 콜백에서는 현재 위젯과 다른 위젯 모두 조작할 수 없습니다.** 생성·삭제, 배치, 표시, 포커스 변경과 `damage()` 호출도 그리기 밖에서 처리합니다.

[ExCanvas](../../libex2/extk/excanvas.h)는 `fbo`에 [ExImage](../../libex2/extk/eximage.h)를 두고 `ExglCtx`를 내장합니다. 콜백은 `canvas->gc()`로 EXGL 컨텍스트를 빌립니다. Cairo를 쓰는 앱은 `canvas->prepare<AppGl>()`이 성공하면 `canvas->gc<AppGl>()`로 같은 픽셀을 그리는 Cairo 컨텍스트를 빌립니다. 별도 백엔드를 연결하는 `dc`의 소유권은 앱에 있습니다.

`ExWatch::Storage`, `ExStream::Buffers`와 `ExImage::Buffer`로 소유자가 저장소를 제공할 수 있습니다. 빌려준 버퍼는 사용이 끝날 때까지 같은 주소에 둡니다. [destroy()](../../libex2/extk/exwidget.cpp)는 위젯을 트리에서 분리합니다. `Ex_FreeMemory`가 설정됐거나 회수 함수가 있는 위젯은 [수거 단계](../../libex2/extk/exapp.cpp)에서 정리합니다.

`saveDraw()`가 성공하면 변환을 초기화하고 `clip(damage)`로 모든 변경 사각형을 적용합니다. EXGL에서는 `identityMatrix()`를, Cairo에서는 `cairo_identity_matrix(gl)`을 호출합니다. 그리기를 마치면 조기 반환과 예외를 포함한 모든 경로에서 `restoreDraw()`로 상태와 경로를 복원합니다. 같은 캔버스의 중첩 호출과 일반 `save()`는 EXGL 저장 슬롯 8개를 나눠 씁니다.

### 4.1. 저장소가 부족할 때

| 상황 | 유지할 상태와 복구 방법 |
| --- | --- |
| 위젯 이름을 바꿀 공간이 부족합니다. | [setName()](../../libex2/extk/exwidget.cpp)이 실패하면 이전 이름을 유지합니다. 이름 버퍼를 직접 제공할 때는 첫 이름을 지정하기 전에 연결합니다. |
| 캔버스가 예약 크기를 넘습니다. | [resize()](../../libex2/extk/excanvas.cpp)는 예약 범위에서만 논리 크기를 바꿉니다. `ensureSize()`로 직접 소유한 버퍼를 늘릴 수 있습니다. 빌린 버퍼는 소유자가 준비합니다. |
| 갱신할 사각형을 모두 저장할 수 없습니다. | [렌더러](09_ExRender_With_ExImage_And_EXGL.md)는 외부 `canvas->update`가 넘치면 전체를 다시 그리고, 외부 `painted`가 넘치면 전체 영역을 반환합니다. 공용 풀의 용량 부족으로 렌더링에 실패하면 출력을 건너뛰고 [다음 호출에서 다시 그립니다](../refdoc/ko/api/ExWindow.md#render). |

---
## 5. 기존 프로젝트를 옮길 때

| 이관 대상 | 적용 방법 |
| --- | --- |
| 코어 초기화와 경로 | [ExModule](../refdoc/ko/api/ExModule.md)에서 Main Watch를 등록하고 실행 파일 경로를 조회합니다. 파일 경로 조합은 [ExPath](../refdoc/ko/api/ExPath.md)를 사용합니다. Main Watch를 직접 관리하는 GUI 앱은 [ExHost::init()](../refdoc/ko/api/ExHost.md#init)으로 앱을 초기화합니다. |
| 공용 위젯 | 링크 이름을 `libextk`에서 `libexux`로 바꾸고 정적 링크 시 `libexux`를 `libex2` 앞에 둡니다. [ExLabel](../refdoc/ko/api/ExLabel.md#setwrap)의 줄바꿈, [ExTextField](../refdoc/ko/api/ExTextField.md#setmultiline)의 여러 줄 입력과 [ExTextEditor](../refdoc/ko/api/ExTextEditor.md)의 문서 편집을 구분합니다. |
| EXGL | 외부에서는 [`<exgl.h>`](../../libex2/exgl/exgl.h)를 포함합니다. 소스 목록에는 `exglctx.cpp`를 한 번만 넣고 이전 `exgl.cpp` 항목은 삭제합니다. `ExglRect`, `ExglColor`, `ExglPattern`, `ExImage` 등 실제 타입 이름을 사용합니다. |
| Cairo | 앱에서 `#if CONF_CAIRO`로 [`<appgl.h>`](../../appcommon/appgl.h)와 `cairo_*` 호출을 함께 감쌉니다. EXGL 전용 빌드에서는 `ExglCtx`로 그립니다. |
| 픽셀 | 일반 ARGB 색상을 직접 기록하기 전에 [`ExImage::premultiplyArgb()`](../refdoc/ko/api/ExImage.md#premultiplyargb)로 한 번 변환합니다. 디코딩한 이미지는 그대로 사용합니다. |

1. 위 표에 맞춰 헤더와 링크 순서를 정합니다. 클래스는 `Ex`, 파일명과 툴킷 독립 함수는 `ex`로 시작합니다. 기본 글꼴 경로를 지정한 실행 스크립트에서는 `EX_FONT`를 확인합니다.
2. 공통 위젯 포인터에는 `ExBasic*`, 이미지 속성을 다룰 때는 `ExLabel*`을 사용합니다. [빌더](../../extkbldr/README.md)에서 화면 코드를 다시 생성하고, 보존되는 사용자 파일의 콜백 선언과 정의도 함께 맞춥니다.
3. `CONF_CAIRO`는 앱별 Cairo 사용 여부를 선택합니다. `appdemo`와 `apptetris`의 기본값은 `n`이고 `appdemo2`, `appcai`, `appkodi`와 `extkbldr`의 기본값은 `y`입니다. `appdemo` 실행 파일 두 개를 모두 빌드하려면 `make -C appdemo both`를 실행합니다. `CONF_X11`은 출력 경로를 선택합니다.
4. 공개 타입의 배치가 달라졌으므로 라이브러리와 앱을 같은 헤더와 설정으로 다시 빌드합니다. [위젯 시험](../../libex2/exux/tests/test.cpp)에서 빈 이미지와 텍스트를, [생성 코드 시험](../../extkbldr/test/gen_main.cpp)에서 태그별 타입과 이벤트를 확인합니다.

Linux x86-64 호스트의 `extk-1.2/`에서 실행합니다. `CONF_X11=n`은 fb0 구성의 메모리 캔버스를, `CONF_X11=y`는 X11 구성을 시험합니다.

```sh
make test-core
make test-appcore
for mode in n y; do
    make -C libex2/exux CONF_X11="$mode" test
    make -C extkbldr CONF_X11="$mode" test
    make -C apptetris CONF_X11="$mode" test test-ui
done
make -C appdemo2 CONF_X11=n test
xvfb-run -a make -C appdemo2 CONF_X11=y test
xvfb-run -a make -C libex2/exux CONF_X11=y test-x11
xvfb-run -a -s '-screen 0 1600x1200x24' make -C extkbldr CONF_X11=y test-x11
xvfb-run -a make -C appcai CONF_X11=y test
make -C appkodi CONF_X11=n test
```

[소스 SDK](../../libex2/SDK.md)는 `make sdk-core`로 만듭니다. 호스트의 메모리 캔버스와 Xvfb 시험, i.MX8 교차 빌드, 실제 보드의 화면·터치 시험과 Windows 실행 시험은 구분해 기록합니다.
