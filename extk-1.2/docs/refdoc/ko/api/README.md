# libec2 · libex2 · libexux API Reference

[문서 첫 화면](../../README.md) · [클래스와 멤버 색인](#api-색인) · [PNG 예제](#examples) · [독립 예제 실행](#독립-예제-실행) · [App 색인](../app/README.md) · [빌드와 사용법](../../../../libex2/exux/README.md) · [변경 이력](../../libexux.md) · [English](../../en/api/README.md)

콘솔 앱과 UX 앱은 콜백, 이벤트 루프, 타이머와 통신 API를 공유합니다. 콘솔 앱에는 `libec2`를, UX 앱에는 `libex2`를 링크합니다. 하나의 실행 파일에 두 라이브러리를 함께 링크하지 않습니다.

| 앱 | 공개 헤더 | 정적 링크 순서 | 제공 기능 |
| --- | --- | --- | --- |
| 콘솔 앱 | [`<excu2.h>`](../../../../libex2/excu/excu2.h) | `libec2` | GUI 없이 공통 API를 사용합니다. |
| UX 앱 | [`<extk2.h>`](../../../../libex2/extk/extk2.h) | `libex2` | 공통 API에 더해 윈도우, 위젯, 입력 처리와 렌더링을 사용합니다. |
| 툴킷을 사용하는 UX 앱 | [`<exux2.h>`](../../../../libex2/exux/exux2.h) | `libexux` → `libex2` | 버튼, 리스트뷰, 레이아웃과 대화상자를 추가합니다. |
| XML 화면을 사용하는 UX 앱 | [`<exbuilder.h>`](../../../../libex2/exux/exbuilder.h) | `libexux` → `libex2` | 화면과 프로젝트를 로드하고 C++ 코드를 생성합니다. |

콘솔 앱은 [ExModule::init](ExModule.md#init)으로 메인 스레드를 등록하고 [ExWatch::init](ExWatch.md#init)으로 Main Watch를 준비합니다. [appcore](../app/appcore.md)에서 통신 시험 예제를 확인하면 됩니다.

UX 앱은 Linux의 fb0와 X11을 기준으로 설명하며, Windows에서 윈도우 동작이 달라지는 부분도 함께 다룹니다.
[QNX 라이브러리 레퍼런스](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/summary.html)와
[Photon 콜백 문서](https://www.qnx.com/developers/docs/6.4.1/photon/lib_ref/pt/ptaddcallbacks.html)의 항목 구성을 참고했습니다.

## libex2 시작하기

1. [ExApp::init](ExApp.md#init)으로 메인 스레드를 등록하고 [ExWatch::init](ExWatch.md#init)으로 Main Watch를 준비합니다. [ExApp::runGui](ExApp.md#rungui)의 콜백에서 다음 단계를 실행합니다.
2. [ExWindow::create](ExWindow.md#create)와 [ExWidget::create](ExWidget.md#create)로 `ExWindow`와 자식 위젯을 만듭니다. 직접 소유하는 객체라면 각각 `init()`을 사용해주세요.
3. [ExDrawFunc](ExCallback.md#exdrawfunc)를 지정하고 [addListener](ExWidget.md#addlistener)로 입력을 연결합니다. [포인터 입력 순서](ExCallback.md#ex_cbactivate)에서 누름과 클릭의 차이를 확인해주세요.
4. [showWindow](ExWindow.md#showwindow)로 윈도우를 표시하고 [ExMainLoop](Global.md#exmainloop)에서 메시지를 처리합니다. [초기화와 종료 예제](ExApp.md#examples)에서 정리 순서를 확인해주세요.

[ExHost](ExHost.md)를 사용하면 `ExHost(argc, argv)`가 앱을 초기화합니다. GUI를 분리할 때는 [runGui](ExHost.md#rungui)의 콜백 안에서 별도의 호스트로 윈도우를 열고 [run](ExHost.md#run)을 호출합니다. [Main Watch](ExApp.md#rungui)는 공통 입출력을 처리하고 GUI를 담당하는 워치만 [모달 루프](ExWatch.md#beginmodal)에 진입할 수 있습니다.

## 클래스 계층도

[libec2 계층도](ClassHierarchy.md#libec2)에서 스레드와 타이머, 스트림과 서버의 상속 관계를 확인할 수 있습니다. [위젯 상속 계층도](../index-api.md#위젯-상속-계층도)에서 위젯 이름을 누르면 클래스 문서가 열립니다.

[libex2 계층도](ClassHierarchy.md#libex2)에서 `ExWindow`의 기반 클래스를 확인해주세요. [툴킷 계층도](ClassHierarchy.md#libexux)에서 C++ 버튼의 상속 경로는 `ExWidget` → `ExBasic` → `ExLabel` → `ExButton`입니다. XML의 `ExXmlButton`은 `ExBasic`을 직접 상속합니다. [C++17 예제](ClassHierarchy.md#examples)로 위젯의 부모와 기반 클래스를 구분하면 됩니다.
[위젯 ID와 수명](ClassHierarchy.md#libexux)에서 `setId()`의 반환값과 `ExDoc::find()`의 탐색 순서를 확인할 수 있습니다.
[팔레트와 XML 태그](ClassHierarchy.md#palette-and-xml-tags)에서 `<ListView>`, `<Surface>`, `<Dialog>`가 각각 `ExXmlListView`, `ExXmlSurface`, `ExXmlDialog`에 어떻게 연결되는지 확인해주세요.

## App

[애플리케이션 레퍼런스](../app/README.md)에서 실행 인자와 조작법, 예제를 확인해주세요.

| 프로그램 | 살펴볼 기능 |
| --- | --- |
| [appcore](../app/appcore.md) | `libec2`의 워치, 콜백, 타이머와 통신 시험 |
| [appdemo](../app/appdemo.md) | 위젯 트리와 화면 갱신, 메뉴와 팝업, [EXGL 렌더러 선택](../app/appdemo.md#exgl) · [합성 성능 비교](../app/appdemo.md#exgl-합성-성능-비교하기) |
| [appdemo2](../app/appdemo2.md) | 리스트뷰와 대화상자, 키보드 포커스, 명령으로 실행하는 UI 테스트 |
| [appcai](../app/appcai.md) | 영상 격자 배치, 선택한 채널의 오디오 재생과 PNG 저장 |
| [apptetris](../app/apptetris.md) | ExHost 키 입력, 위젯 수명에 연결한 낙하 타이머, 변경 영역 그리기 |
| [extkbldr](../app/extkbldr.md) | XML 화면 편집, 미리보기, C++ 생성과 프로젝트 실행 |

## 공개 헤더

- [`<excu2.h>`](../../../../libex2/excu/excu2.h)는 이벤트 루프, [리스너 연결](ExLink.md)과 [수명 관리](ExLife.md), 비차단 [스트림](ExStream.md)과 [직렬 포트](ExSerial.md), [소켓](ExSocket.md)을 제공합니다. 콘솔 앱에서는 다른 EXTK 헤더보다 먼저 포함하거나 모든 번역 단위에 `EX_CORE_ONLY`를 정의합니다.
- [`<extk2.h>`](../../../../libex2/extk/extk2.h)는 공통 API와 함께 [ExWindow](ExWindow.md), [ExWidget](ExWidget.md), [포커스 이동](ExFocusScope.md), [화면 좌표 변환](ExScreenTransform.md)과 [렌더링](ExRender.md)을 제공합니다.
- [`<exux2.h>`](../../../../libex2/exux/exux2.h)는 [버튼](ExButton.md)과 [버튼 그룹](ExButtonGroup.md), [공용 위젯](ExBasic.md), 레이아웃, 대화상자, [리스트뷰](ExListView.md)와 UTF-8 입력란 [ExTextField](ExTextField.md)를 제공합니다. C++에서 XML 문서 없이 사용할 수 있습니다.
- [공용 위젯](../../../../libex2/exux/README.md#버튼과-리스트뷰의-렌더러-선택)은 [EXGL](AppGl.md#exglctx)로 그립니다. [GUI 앱](../app/README.md#examples)에서 `CONF_CAIRO=y`를 선택하면 [AppGl](AppGl.md)이 앱별 그리기나 PNG 저장에 Cairo를 사용합니다. `libex2`와 `libexux`는 같은 빌드를 사용합니다.
- [`<exbuilder.h>`](../../../../libex2/exux/exbuilder.h)는 `<exux2.h>`를 포함하고 [XML 화면 로드](ExDoc.md), [프로젝트 관리](ExProject.md), [코드 생성](ExCodegen.md)과 [윈도우 호스트](ExHost.md)를 제공합니다. XML 태그별 속성과 이벤트는 [위젯 레퍼런스](../../../../extkbldr/WIDGETS.md)에서 확인해주세요.

## 작업별 시작점

| 작업 | 호출 순서와 주의점 |
| --- | --- |
| 전체 화면 표시 | [init](ExWindow.md#init) 후 [showFullScreen](ExWindow.md#showfullscreen)을 호출해주세요. [isFullScreen](ExWindow.md#isfullscreen)은 `ExWindow`에 기록된 요청 상태를 반환합니다. |
| 버튼 클릭 처리 | [init](ExButton.md#init) → [link](ExWidget.md#link) → [unlink](ExLink.md#unlink). 핸들을 버려도 연결은 남습니다. |
| 이미지 위에 텍스트 표시 | `ExLabel`과 `ExButton`에 [setSrc](ExLabel.md#setsrc)로 이미지 리소스 ID를 지정하고 [setFit](ExLabel.md#setfit)으로 배치합니다. |
| 팝업 응답 받기 | [initDialog](ExDialog.md#initdialog)로 직접 초기화하거나 [createBackdrop](ExDialog.md#createbackdrop)으로 배경이 있는 대화상자를 만듭니다. 자식 위젯을 배치한 뒤 [open](ExDialog.md#open)으로 완료 함수를 등록하거나 [exec](ExDialog.md#exec)로 응답을 기다립니다. |
| 헤드리스 화면 저장 | [ExHost](ExHost.md)의 `open()`에 `Headless`를 전달하고, 필요하면 `resizeHeadless()`로 크기를 변경한 뒤 `renderPng()`로 저장해주세요. [예제](../../../../libex2/exux/README.md#디스플레이-없이-png-저장) |
| UTF-8 입력 | [ExTextField](ExTextField.md)의 기본 동작은 한 줄 편집입니다. [setMultiline(true)](ExTextField.md#setmultiline)로 여러 줄을 편집하면 Enter로 줄을 바꾸고 포커스를 옮길 때 변경을 확정합니다. |
| 문서 편집 | [ExTextEditor](ExTextEditor.md)로 [ExTextDocument](ExTextDocument.md)를 편집하고 [ExClipboard](ExClipboard.md)로 텍스트를 복사하고 붙여 넣습니다. |
| 여러 줄 표시 | [ExLabel::setWrap(true)](ExLabel.md#setwrap)로 긴 문구를 줄바꿈합니다. [ExTextLayout::Block](ExTextLayout.md#block)으로 문단의 방향, 줄 간격과 정렬을 지정합니다. |
| 장치·네트워크 통신 | [ExSerial](ExSerial.md#open)을 열거나 [ExSocket](ExSocket.md)으로 [connect](ExSocket.md#connect)한 뒤 [link](ExIoHandle.md#link)로 수신자를 연결하고, [write](ExStream.md#write)로 쓰고 `Readable`에서 읽어주세요. 핸들은 워치보다 먼저 닫습니다. 연결 수락은 [ExServer](ExServer.md), 데이터그램은 [ExDatagram](ExDatagram.md)을 사용합니다. |
| 한글 검색과 글자 배치 | [NFC로 정규화한 문자열](ExTextLayout.md#exnormalizenfc)을 비교하고 원문에서 이동할 때는 [글자별 바이트 경계](ExTextLayout.md#exgraphemeboundaries)를 사용합니다. [EXGL 글자 배치](ExTextLayout.md#shape) · [한글 자모와 NFC 예제](ExTextLayout.md#한글-자모와-nfc-확인하기) |
| 리스트뷰 갱신 | [setModel](ExListView.md#setmodel)로 모델을 연결한 뒤 데이터가 바뀌면 [refresh](ExListView.md#refresh)를 호출합니다. 모델을 해제하기 전에 리스트뷰에서 분리합니다. |
| 리스트뷰 글꼴 | [리스트뷰](ExListView.md)의 행과 [위아래 버튼](ExButton.md#init)은 문서 전용 리소스가 있으면 그 문서의 기본 글꼴을 사용합니다. |
| 작업 스레드의 이미지 표시 | [producer()](ExSurface.md#producer)로 얻은 핸들을 작업 스레드에 복사해 [publish()](ExSurface.md#producerpublish)를 호출해주세요. GUI 타이머에서는 [present()](ExSurface.md#present)로 최신 프레임을 선택합니다. |
| 자식 배치 | [layout](ExWidget.md#layout)으로 받은 영역의 크기를 기준으로 [addWidget](ExLayout.md#addwidget) 후 [apply](ExHBoxLayout.md#apply)를 호출합니다. |
| 지연 작업 | [initBound](ExTimer.md#initbound) → [start](ExTimer.md#start). 작업 스레드에서 GUI에 알릴 때는 [ExPostMessage](Global.md#expostmessage)에 수명 토큰을 넘깁니다. |
| 부분 화면 갱신 | [damage](ExWidget.md#damage) → [render](ExWindow.md#render) → [toPhysical](ExScreenTransform.md#tophysical). 터치 입력에는 [toLogical](ExScreenTransform.md#tological)을 사용합니다. |
| 화면 XML 검증과 교체 | [parseFile](ExModel.md#parsefile)로 진단을 확인하고 [build](ExDoc.md#build)로 화면을 교체합니다. 동시에 표시할 화면은 [buildIsolated](ExDoc.md#buildisolated)로 리소스를 분리합니다. |
| 위젯과 핸들러 찾기 | [find](ExDoc.md#find)는 현재 트리에서 ID를 검색합니다. XML의 클릭 핸들러는 [bind](ExDoc.md#bind)로 연결합니다. |
| 프로젝트 실행 | [load](ExProject.md#load)로 프로젝트를 읽고 [onModule](ExProjectView.md#onmodule)을 지정한 뒤 [build](ExProjectView.md#build)로 시작 화면을 표시합니다. |
| 단일 화면의 C++ 생성 | [generate](ExCodegen.md#generate)가 클래스와 핸들러의 이름 충돌을 검사하고 파일 목록을 만듭니다. [write](ExCodegen.md#write)는 이전 UI 클래스 이름과 기존 파일의 용도를 확인한 뒤 [누락된 핸들러를 추가합니다](ExCodegen.md#mergestub). |
| 렌더링 실패 처리 | [render](ExWindow.md#render)의 결과와 [frameFailed](ExCanvas.md#framefailed)를 확인합니다. 실패한 프레임은 전송하지 않고 다음 전체 갱신에서 다시 그립니다. |

## 읽는 방법

- `libec2`, `libex2`, `libexux`의 클래스 이름은 `Ex`로 시작합니다. `libexux`는 표준 위젯의 기반 클래스 [ExBasic](ExBasic.md), 이미지와 텍스트를 표시하는 [ExLabel](ExLabel.md), 위젯 이벤트 열거형 [ExEvent](ExBasic.md#exevent)를 제공합니다. [ExEvCnt](ExEvCnt.md)는 스레드 간 신호를 누적하는 이벤트 카운터입니다. 각 항목을 제공하는 라이브러리는 **Library**에서 확인합니다.
- `A`, `B`, `C`, `W` 등은 함수와 콜백의 원형에서 쓰는 템플릿 매개변수입니다.
- **Synopsis**에는 그 클래스 안의 원형을 싣습니다. 같은 이름의 오버로드를 함께 표시합니다. 메인 루프와 메시지 관련 전역 함수는 [Global](Global.md)에 모았습니다.
- **Synopsis**에서 멤버 함수의 `const`는 읽기 전용 객체에서도 호출할 수 있음을 뜻합니다. `noexcept`가 붙은 함수에서는 예외가 호출자에게 전달되지 않습니다.
- **Arguments**, **Description**, **Returns**에서 인자의 수명, 호출 순서와 실패 결과를 확인합니다. 상수의 값은 **Value**에 표시합니다.
- **Library**의 `libec2` / `libex2`는 두 라이브러리에서 모두 제공하는 API입니다. 공통 API의 **Synopsis**에 `<extk2.h>`가 표시되어도 콘솔 앱에서는 `<excu2.h>`를 사용합니다. 콘솔 앱은 `-Ilibex2/excu`를 사용하며 GUI 앱은 `-Ilibex2/exgl -Ilibex2/extk`를 추가합니다. `<exux2.h>`나 `<exbuilder.h>`를 사용하면 `-Ilibex2/exux`도 추가합니다. 화살표는 정적 링크 순서입니다.
- **Classification**에는 실행 환경과 호출 조건을 적었습니다. 여러 스레드의 동시 접근을 별도로 보장하지 않습니다.
- **See also**에는 관련 항목과 같은 페이지의 **Examples**로 가는 링크가 있습니다. C++17 예제 중 `main()`이 있는 코드는 독립 실행할 수 있습니다. 나머지는 본문에 명시한 시점에 앱에서 호출합니다.

## 콜백 규칙

[ExCbInfo](ExCallback.md#excbinfo)의 `type`은 이벤트 종류, `subtype`은 세부 구분입니다.
[`ExCbInfo::timer()`](ExCallback.md#excbinfo)로 타이머 만료를 구분하고 호출한 타이머를 조회합니다.
`exmsg`는 원본 메시지, `data`는 이벤트별 추가 정보이며 둘 다 비어 있을 수 있습니다.
콜백이 끝난 뒤에도 사용할 값은 미리 복사해주세요. 위젯 리스너의 주요 [반환 코드](ExCallback.md#excallbackret)는 다음과 같습니다.

| 코드 | [invokeListener](ExWidget.md#invokelistener)에서의 효과 |
| --- | --- |
| `Ex_Continue` | 다음 리스너로 진행합니다. |
| `Ex_Remove` | 현재 리스너를 제거하고 진행합니다. |
| `Ex_Break` | 뒤의 리스너 호출을 중단합니다. |
| `Ex_End` | 현재 리스너를 제거하고 뒤의 리스너 호출을 중단합니다. |
| `Ex_Halt` | 워치의 종료 상태를 설정합니다. |

입력 리스너나 타이머에서 위젯 상태를 바꾸고 [damage()](ExWidget.md#damage)로 갱신을 요청합니다. [Draw 콜백](ExCallback.md#exdrawfunc)에서는 상태를 읽고 전달받은 영역에만 그립니다. 현재 위젯이나 다른 위젯을 조작하거나 `damage()`를 호출하면 안 됩니다.

## Examples

[buttons.cpp](../../examples/buttons.cpp)는 [ExHost](ExHost.md)의 `Headless` 모드에서 두 버튼을 배치하고 캔버스 크기를 바꾸기 전후의 화면을 저장합니다. [ExHBoxLayout](ExHBoxLayout.md#examples)의 예제에 바깥 여백을 12픽셀씩 추가했습니다.

| 출력 파일 | 캔버스 크기 | Back / Next 폭 | 실행 결과 |
| --- | --- | --- | --- |
| `buttons.png` | 232 × 64 | 80 / 120 | ![간격 8픽셀을 두고 Back과 Next 버튼을 배치한 모습](img/buttons.png) |
| `buttons-wide.png` | 352 × 64 | 120 / 200 | ![두 버튼의 너비가 각각 40픽셀과 80픽셀 늘어난 모습](img/buttons-wide.png) |

양쪽 여백과 버튼 간격, 두 버튼의 최소 폭 40픽셀씩을 먼저 뺍니다. 남은 폭은 `1` 대 `2`로 나눕니다. 처음에는 배치를 직접 실행합니다. 이후 `resizeHeadless()`로 크기가 바뀌면 호스트가 `onResize`에 연결한 수신자를 호출합니다.

```cpp
#include <exux2.h>
#include <exhost.h>
#include <cstdio>
#include <string>

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::fprintf(stderr, "Usage: buttons FONT_FILE\n");
        return 1;
    }
    ExHost host(argc, argv);
    host.setBackdrop(0xffe5edf3U);
    if (!host.open("Buttons", 232, 64, ExHost::Headless)) return host.finish(1);

    ExRes& resources = ExRes::get();
    std::string error;
    if (!resources.loadFont("gothic", argv[1], error)) {
        std::fprintf(stderr, "%s\n", error.c_str());
        return host.finish(1);
    }
    resources.setDefaultFont("gothic");

    ExButton back, next;
    back.init(host.window(), "back", "Back");
    next.init(host.window(), "next", "Next");

    ExHBoxLayout row;
    row.setMargin(12);
    row.setSpacing(8);
    row.addWidget(&back, 1, 40);
    row.addWidget(&next, 2, 40);
    (void)host.onResize.link(host.lifetime(), [&row](ExHost*, const ExHostSize* size) {
        row.apply(ExRect(0, 0, size->width, size->height));
    });
    row.apply(ExRect(0, 0, 232, 64)); // 처음 배치

    const bool ok = host.renderPng("buttons.png")
                 && host.resizeHeadless(352, 64)
                 && host.renderPng("buttons-wide.png");
    return host.finish(ok ? 0 : 1);
}
```

SDK 환경을 설정하지 않은 Linux x86-64 호스트의 `extk-1.2/`에서 EXGL 디버그 구성으로 실행합니다. X11용 라이브러리를 사용하며 X 서버는 필요 없습니다. 임시 디렉터리에서 실행하므로 [나눔고딕](../../../../appdemo/res/font/NanumGothic.ttf)의 절대 경로를 인자로 전달합니다. `ExRes::loadFont()`로 글꼴을 읽고 `setDefaultFont()`로 버튼에 쓸 기본 글꼴을 지정합니다. 글꼴을 읽지 못하면 오류를 출력하고 종료 코드 1을 반환합니다.

`file` 출력의 이미지 크기를 위 표와 비교합니다. `$demo`의 PNG 두 개를 열어 각각 Back과 Next가 표시되는지 확인해주세요.

```sh
make CONF_X11=y libexux
demo=$(mktemp -d)
g++ -std=c++17 -DCONF_X11 -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk -Ilibex2/exux \
    docs/refdoc/examples/buttons.cpp \
    out/dbg/libexux_x11_x64.a out/dbg/libex2_x11_x64.a \
    -lX11 -lpthread -lm -lz -lpng16 -ljpeg -lfreetype -licui18n -licuuc -licudata \
    -o "$demo/buttons"
font="$PWD/appdemo/res/font/NanumGothic.ttf"
(cd "$demo" && DISPLAY= ./buttons "$font" && file buttons.png buttons-wide.png)
```

### 독립 예제 실행

SDK를 설정하지 않은 Linux x86-64 호스트의 `extk-1.2/`에서 다음 명령을 실행해주세요. 아래 표에서 고른 문서의 `Examples` 절에서 `main()`이 있는 첫 번째 C++ 코드 블록을 추출해 Cairo 구성으로 빌드하고 실행합니다. `ExEvCnt`는 `count=3 pending=0`을 출력합니다. `example=AppGl`로 바꾸면 `$demo/marker.png`를 만듭니다.

| 주제 | 실행할 클래스 문서 |
| --- | --- |
| 초기화와 입력 | [ExApp](ExApp.md#examples) · [ExWindow](ExWindow.md#examples) · [ExWidget](ExWidget.md#examples) · [ExCallback](ExCallback.md#examples) · [ExGate](ExGate.md#examples) |
| 스레드와 이벤트 | [ExThread](ExThread.md#examples) · [ExWatch](ExWatch.md#examples) · [ExMutex](ExMutex.md#examples) · [ExEvCnt](ExEvCnt.md#examples) · [ExTimer](ExTimer.md#examples) |
| 경로와 메시지 | [ExModule](ExModule.md#examples) · [ExPath](ExPath.md#examples) · [Platform](Platform.md#examples) · [ExMsg](ExMsg.md#examples) · [ExMsgFifo](ExMsgFifo.md#examples) |
| 스트림과 소켓 | [ExIoHandle](ExIoHandle.md#examples) · [ExStream](ExStream.md#examples) · [ExIoFifo](ExIoFifo.md#examples) · [ExIoOverlap](ExIoOverlap.md#examples) · [ExSerial](ExSerial.md#examples) · [ExSockAddr](ExSockAddr.md#examples) · [ExSocket](ExSocket.md#examples) · [ExServer](ExServer.md#examples) · [ExDatagram](ExDatagram.md#examples) |
| 그리기와 좌표 | [ExCanvas](ExCanvas.md#examples) · [AppGl](AppGl.md#examples) · [ExglText](ExglText.md#examples) · [ExImage](ExImage.md#examples) · [ExglSurface](ExglSurface.md#examples) · [ExBox](ExBox.md#examples) · [ExRegion](ExRegion.md#examples) · [ExRender](ExRender.md#examples) |

```sh
make CONF_X11=y libex2
example=ExEvCnt
demo=$(mktemp -d)
awk '/^## Examples$/ {examples=1}
     examples && /^```cpp$/ {code=1; body=""; next}
     code && /^```$/ {
         if (body ~ /int main\(/) {printf "%s", body; exit}
         code=0
     }
     code {body=body $0 ORS}' "docs/refdoc/ko/api/$example.md" > "$demo/$example.cpp"
g++ -std=c++17 -DCONF_X11 -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk \
    -DCONF_CAIRO=1 -Iappcommon $(pkg-config --cflags cairo freetype2) appcommon/appgl.cpp "$demo/$example.cpp" \
    out/dbg/libex2_x11_x64.a -lX11 -lcairo -lpthread -lm -lz -lpng16 -ljpeg \
    -lpixman-1 -lfreetype -lfontconfig -o "$demo/$example"
(cd "$demo" && DISPLAY= "./$example")
```

### XML 화면 예제 실행

SDK를 설정하지 않은 Linux x86-64 호스트의 `extk-1.2/`에서 실행합니다. 아래 명령은 [ExDoc](ExDoc.md#examples)의 화면 교체 예제를 빌드합니다. `previous screen retained`가 표시되면 잘못된 모델로 교체를 시도한 뒤에도 기존 화면이 유지된 것입니다.

`example`을 [ExXml](ExXml.md#examples), [ExRegistry](ExRegistry.md#examples), [ExModel](ExModel.md#examples), [ExProject](ExProject.md#examples), [ExProjectView](ExProjectView.md#examples), [ExCodegen](ExCodegen.md#examples) 중 하나로 바꾸면 같은 방법으로 실행할 수 있습니다.

```sh
make CONF_X11=y libexux
example=ExDoc
demo=$(mktemp -d)
awk '/^## Examples$/ {examples=1}
     examples && /^```cpp$/ {code=1; next}
     code && /^```$/ {exit}
     code {print}' "docs/refdoc/ko/api/$example.md" > "$demo/$example.cpp"
g++ -std=c++17 -DCONF_X11 -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk -Ilibex2/exux \
    "$demo/$example.cpp" out/dbg/libexux_x11_x64.a out/dbg/libex2_x11_x64.a \
    -lX11 -lpthread -lm -lz -lpng16 -ljpeg -lfreetype -licuuc -licui18n \
    -o "$demo/$example"
(cd "$demo" && DISPLAY= "./$example")
```

## API 색인

### 위젯과 입력

| 인터페이스 | 라이브러리 | 역할 및 항목 |
| --- | --- | --- |
| [ExCallback](ExCallback.md) | `libec2` / `libex2` | 콜백을 등록하고 호출 순서와 반환 코드를 확인합니다. 위젯 입력과 그리기 처리는 `libex2`에서 제공합니다. 타입별 리스너는 네 개의 버킷을 사용하며 `ExCallback::unbind()`로 개별 등록을 해제합니다.<br>[ExCallback](ExCallback.md#excallback) · [ExPolyFunc](ExCallback.md#expolyfunc) · [ExCallbackPool](ExCallback.md#excallbackpool) · [ExCallback::bind](ExCallback.md#bind) · [ExCallback::rebind](ExCallback.md#rebind) · [ExCallbackList](ExCallback.md#excallbacklist) · [ExListenerList](ExCallback.md#exlistenerlist) · [ExDrawFunc](ExCallback.md#exdrawfunc) · [ExFlushFunc](ExCallback.md#exflushfunc) · [ExCbInfo](ExCallback.md#excbinfo) · [ExCallbackType](ExCallback.md#excallbacktype) · [ExCallbackRet](ExCallback.md#excallbackret) · [ExIsHalt](ExCallback.md#excallbackret) · [Ex_CbActivate](ExCallback.md#ex_cbactivate) · [ExCallbackBatch](ExCallback.md#excallbackpool) · [ExCallbackHandle](ExCallback.md#excallbackpool) |
| [ExWidget](ExWidget.md) | `libex2` | 트리 연결, 영역 배치, 표시 상태와 이벤트 리스너를 관리합니다.<br>[bindNameBuffer](ExWidget.md#init) · [setName](ExWidget.md#init) · [setReclaimer](ExWidget.md#destroy) · [init](ExWidget.md#init) · [create](ExWidget.md#create) · [getParent](ExWidget.md#getparent) · [getWindow](ExWidget.md#getwindow) · [getChildHead](ExWidget.md#getchildhead) · [getChildTail](ExWidget.md#getchildtail) · [getBroPrev](ExWidget.md#getbroprev) · [getBroNext](ExWidget.md#getbronext) · [attachHead](ExWidget.md#attachhead) · [attachTail](ExWidget.md#attachtail) · [detachParent](ExWidget.md#detachparent) · [detachAll](ExWidget.md#detachall) · [toFront](ExWidget.md#tofront) · [toBack](ExWidget.md#toback) · [next](ExWidget.md#next) · [prev](ExWidget.md#prev) · [last](ExWidget.md#last) · [seekNext](ExWidget.md#seeknext) · [seekPrev](ExWidget.md#seekprev) · [seekLast](ExWidget.md#seeklast) · [enumBackToFront](ExWidget.md#enumbacktofront) · [enumFrontToBack](ExWidget.md#enumfronttoback) · [layout](ExWidget.md#layout) · [setArea](ExWidget.md#setarea) · [setPos](ExWidget.md#setpos) · [setSize](ExWidget.md#setsize) · [getBox](ExWidget.md#getbox) · [getRect](ExWidget.md#getrect) · [calcRect](ExWidget.md#calcrect) · [calcBox](ExWidget.md#calcbox) · [damage](ExWidget.md#damage) · [dumpImage](ExWidget.md#dumpimage) · [setOpaque](ExWidget.md#setopaque) · [setOpaqueRegion](ExWidget.md#setopaqueregion) · [setFlags](ExWidget.md#setflags) · [getFlags](ExWidget.md#getflags) · [setSelect](ExWidget.md#setselect) · [isSelectable](ExWidget.md#isselectable) · [getPointOwner](ExWidget.md#getpointowner) · [getSelectable](ExWidget.md#getselectable) · [realize](ExWidget.md#realize) · [unrealize](ExWidget.md#unrealize) · [setVisible](ExWidget.md#setvisible) · [isVisible](ExWidget.md#isvisible) · [isFlagVisible](ExWidget.md#isflagvisible) · [destroy](ExWidget.md#destroy) · [lifetime](ExWidget.md#lifetime) · [link](ExWidget.md#link) · [addListener](ExWidget.md#addlistener) · [removeListener](ExWidget.md#removelistener) · [invokeListener](ExWidget.md#invokelistener) · [getName](ExWidget.md#getname) · [getData](ExWidget.md#getdata) · [setData](ExWidget.md#getdata) · [isOpaque](ExWidget.md#isopaque) · [isExtentContainPoint](ExWidget.md#isextentcontainpoint) · [isSelectContainPoint](ExWidget.md#isextentcontainpoint) · [onWidgetDestroyed](ExWidget.md#onwidgetdestroyed) |
| [ExWindow](ExWindow.md) | `libex2` | X11·fb0·Windows의 최상위 윈도우, 전체 화면 전환, 포인터 캡처, 키보드 포커스와 화면 갱신을 관리합니다.<br>[create](ExWindow.md#create) · [init](ExWindow.md#init) · [showWindow](ExWindow.md#showwindow) · [hideWindow](ExWindow.md#hidewindow) · [setTitle](ExWindow.md#settitle) · [showFullScreen](ExWindow.md#showfullscreen) · [isFullScreen](ExWindow.md#isfullscreen) · [getHwnd](ExWindow.md#gethwnd) · [destroy](ExWindow.md#destroy) · [getCapture](ExWindow.md#getcapture) · [setCapture](ExWindow.md#setcapture) · [render](ExWindow.md#render) · [flush](ExWindow.md#flush) · [paint](ExWindow.md#paint) · [addFilter](ExWindow.md#addfilter) · [removeFilter](ExWindow.md#removefilter) · [addHandler](ExWindow.md#addhandler) · [removeHandler](ExWindow.md#removehandler) · [exmsg](ExWindow.md#exmsg) · [repeatMsg](ExWindow.md#repeatmsg) · [onRepeatBut](ExWindow.md#onrepeatbut) · [giveFocus](ExWindow.md#givefocus) · [moveFocus](ExWindow.md#movefocus) · [getFocused](ExWindow.md#getfocused) · [getEntered](ExWindow.md#getentered) · [getPressed](ExWindow.md#getentered) |
| [ExBasic](ExBasic.md) | `libexux` | 문자열 ID와 속성, 앵커, 위젯 이벤트를 관리합니다.<br>[setId](ExBasic.md#setid) · [getId](ExBasic.md#setid) · [findById](ExBasic.md#findbyid) · [setProp](ExBasic.md#setprop) · [getProp](ExBasic.md#setprop) · [uiClass](ExBasic.md#setprop) · [setGeometry](ExBasic.md#setgeometry) · [setAnchor](ExBasic.md#setanchor) · [setEnabled](ExBasic.md#setenabled) · [setFont](ExBasic.md#setfont) · [setBg](ExBasic.md#setbg) · [drawText](ExBasic.md#drawtext) · [ExEvent](ExBasic.md#exevent) · [ExEventBit](ExBasic.md#exevent) · [on](ExBasic.md#on) · [emit](ExBasic.md#on) · [ExContainer](ExContainer.md) · [ExScreen](ExScreen.md) · [ExPanel](ExPanel.md) · [ExGroup](ExGroup.md) |
| [ExLabel](ExLabel.md) | `libexux` | 이미지와 텍스트를 배치합니다. XML 태그에 따라 사용할 수 있는 속성이 달라집니다.<br>[create](ExLabel.md#create) · [createImage](ExLabel.md#createimage) · [setText](ExLabel.md#settext) · [getText](ExLabel.md#settext) · [setSrc](ExLabel.md#setsrc) · [getSrc](ExLabel.md#setsrc) · [setFit](ExLabel.md#setfit) · [getFit](ExLabel.md#setfit) · [setAlign](ExLabel.md#setalign) · [setWrap](ExLabel.md#setwrap) · [getWrap](ExLabel.md#setwrap) |
| [ExRes](ExRes.md) | `libexux` | 공유 저장소와 화면별 저장소에서 글꼴과 이미지를 관리합니다.<br>[get](ExRes.md#get) · [makeIsolated](ExRes.md#makeisolated) · [loadFont](ExRes.md#loadfont) · [ensureDefaultFont](ExRes.md#ensuredefaultfont) · [getDefaultFont](ExRes.md#loadfont) · [setDefaultFont](ExRes.md#loadfont) · [setFallbackFonts](ExRes.md#setfallbackfonts) · [font](ExRes.md#font) · [hasFont](ExRes.md#loadfont) · [loadImage](ExRes.md#loadimage) · [image](ExRes.md#image) · [hasImage](ExRes.md#image) · [clear](ExRes.md#clear) |
| [ExButton](ExButton.md) | `libexux` | 이미지 위에 텍스트를 표시할 수 있는 C++ 버튼입니다.<br>[create](ExButton.md#create) · [getFit](ExButton.md#getfit) · [getSrc](ExButton.md#getsrc) · [getText](ExButton.md#gettext) · [init](ExButton.md#init) · [isEnabled](ExButton.md#isenabled) · [linkGroup](ExButton.md#linkgroup) · [setEnabled](ExButton.md#setenabled) · [setFit](ExButton.md#setfit) · [setSrc](ExButton.md#setsrc) · [setText](ExButton.md#settext) · [ExXmlButton](ExXmlButton.md) |
| [ExButtonGroup](ExButtonGroup.md) | `libexux` | 버튼에 그룹 내 ID를 부여하고 단일 또는 다중 선택을 관리합니다.<br>[addButton](ExButtonGroup.md#addbutton) · [changed](ExButtonGroup.md#changed) · [checkedId](ExButtonGroup.md#checkedid) · [isChecked](ExButtonGroup.md#ischecked) · [setCheckedId](ExButtonGroup.md#setcheckedid) · [setExclusive](ExButtonGroup.md#setexclusive) |
| [ExFocusScope](ExFocusScope.md) | `libex2` | 지정한 루트 안에서 포커스를 이동하고 키 입력을 전달합니다.<br>[activate](ExFocusScope.md#activate) · [available](ExFocusScope.md#available) · [dispatchKey](ExFocusScope.md#dispatchkey) · [ExFocusScope](ExFocusScope.md#exfocusscope) · [move](ExFocusScope.md#move) |
| [ExDialog](ExDialog.md) | `libexux` | 하나의 `ExWindow` 위에 대화상자를 열고 승인 또는 거절 결과를 돌려줍니다.<br>[accept](ExDialog.md#accept) · [active](ExDialog.md#active) · [Completion](ExDialog.md#completion) · [createBackdrop](ExDialog.md#createbackdrop) · [exec](ExDialog.md#exec) · [initDialog](ExDialog.md#initdialog) · [isActive](ExDialog.md#isactive) · [onChar](ExDialog.md#onchar) · [onKeyDown](ExDialog.md#onkeydown) · [onWheel](ExDialog.md#onwheel) · [openInline](ExDialog.md#open) · [open](ExDialog.md#open) · [reject](ExDialog.md#reject) · [setCancelButton](ExDialog.md#setcancelbutton) · [setDefaultButton](ExDialog.md#setdefaultbutton) · [setVisible](ExDialog.md#setvisible) · [ExXmlDialog](ExXmlDialog.md) |
| [ExSurface](ExSurface.md) | `libexux` | 작업 스레드가 완성한 최신 ARGB32 프레임을 표시합니다.<br>[init](ExSurface.md#init) · [producer](ExSurface.md#producer) · [Producer::publish](ExSurface.md#producerpublish) · [present](ExSurface.md#present) · [~ExSurface](ExSurface.md#exsurface) · [ExXmlSurface](ExXmlSurface.md) |

### 컨테이너와 표준 위젯

| 인터페이스 | 라이브러리 | 역할 및 항목 |
| --- | --- | --- |
| [ExContainer](ExContainer.md) | `libexux` | 자식 위젯의 앵커에 따라 위치와 크기를 조정합니다.<br>[setGeometry](ExContainer.md#setgeometry) · [uiClass](ExContainer.md#uiclass) |
| [ExScreen](ExScreen.md) | `libexux` | XML 화면의 루트와 리소스 범위를 설정합니다.<br>[create](ExScreen.md#create) · [createIsolated](ExScreen.md#createisolated) · [setTitle](ExScreen.md#settitle) |
| [ExPanel](ExPanel.md) | `libexux` | 자식 위젯을 배치할 영역을 만들고 컨트롤러를 연결합니다.<br>[create](ExPanel.md#create) · [createBound](ExPanel.md#createbound) |
| [ExGroup](ExGroup.md) | `libexux` | 함께 이동할 위젯을 묶습니다.<br>[create](ExGroup.md#create) |
| [ExCheckBox](ExCheckBox.md) | `libexux` | 각 항목의 선택 상태를 독립적으로 바꿉니다.<br>[create](ExCheckBox.md#create) · [setText](ExCheckBox.md#settext) · [setChecked](ExCheckBox.md#setchecked) |
| [ExRadioButton](ExRadioButton.md) | `libexux` | 같은 그룹에서 한 항목을 선택합니다.<br>[create](ExRadioButton.md#create) · [setText](ExRadioButton.md#settext) · [setGroup](ExRadioButton.md#setgroup) · [setChecked](ExRadioButton.md#setchecked) · [getCheckedInGroup](ExRadioButton.md#getcheckedingroup) |
| [ExSwitch](ExSwitch.md) | `libexux` | 두 상태 사이를 전환합니다.<br>[create](ExSwitch.md#create) · [setChecked](ExSwitch.md#setchecked) |
| [ExSlider](ExSlider.md) | `libexux` | 손잡이를 끌어 범위 안에서 값을 조절합니다.<br>[create](ExSlider.md#create) · [setMin](ExSlider.md#setmin) · [setValue](ExSlider.md#setvalue) |
| [ExSpinBox](ExSpinBox.md) | `libexux` | 지정한 간격으로 값을 늘리거나 줄입니다.<br>[create](ExSpinBox.md#create) · [setMin](ExSpinBox.md#setmin) · [setStep](ExSpinBox.md#setstep) · [setValue](ExSpinBox.md#setvalue) · [setSuffix](ExSpinBox.md#setsuffix) · [stepBy](ExSpinBox.md#stepby) |
| [ExProgressBar](ExProgressBar.md) | `libexux` | 작업 진행률을 가로 막대로 표시합니다.<br>[create](ExProgressBar.md#create) · [setMin](ExProgressBar.md#setmin) · [setValue](ExProgressBar.md#setvalue) |
| [ExGauge](ExGauge.md) | `libexux` | 측정값을 원호와 숫자로 표시합니다.<br>[create](ExGauge.md#create) · [setValue](ExGauge.md#setvalue) · [setThickness](ExGauge.md#setthickness) · [setSuffix](ExGauge.md#setsuffix) |
| [ExListBox](ExListBox.md) | `libexux` | 항목을 스크롤하고 한 행을 선택합니다.<br>[create](ExListBox.md#create) · [setGeometry](ExListBox.md#setgeometry) · [setItems](ExListBox.md#setitems) · [setSelected](ExListBox.md#setselected) · [setItemHeight](ExListBox.md#setitemheight) · [scrollTo](ExListBox.md#scrollto) |
| [ExComboBox](ExComboBox.md) | `libexux` | 펼친 목록에서 항목을 선택합니다.<br>[create](ExComboBox.md#create) · [setItems](ExComboBox.md#setitems) · [setSelected](ExComboBox.md#setselected) · [setPlaceholder](ExComboBox.md#setplaceholder) · [setMaxVisible](ExComboBox.md#setmaxvisible) · [open · 팝업의 입력 범위](ExComboBox.md#open) |
| [ExTabBar](ExTabBar.md) | `libexux` | 탭을 나열하고 선택한 탭의 인덱스를 전달합니다.<br>[create](ExTabBar.md#create) · [setItems](ExTabBar.md#setitems) · [setSelected](ExTabBar.md#setselected) |
| [ExXmlButton](ExXmlButton.md) | `libexux` | XML의 `<Button>`에 문구를 표시하고 클릭을 처리합니다.<br>[create](ExXmlButton.md#create) · [setText](ExXmlButton.md#settext) |
| [ExXmlDialog](ExXmlDialog.md) | `libexux` | XML의 `<Dialog>`에 자식 위젯을 배치하고 대화상자를 엽니다.<br>[create](ExXmlDialog.md#create) · [setTitle](ExXmlDialog.md#settitle) · [open](ExXmlDialog.md#open) · [isActive](ExXmlDialog.md#isactive) · [accept](ExXmlDialog.md#accept) · [setVisible](ExXmlDialog.md#setvisible) |
| [ExXmlListView](ExXmlListView.md) | `libexux` | XML의 `<ListView>`에 항목을 지정하고 내부 리스트뷰를 제어합니다.<br>[create](ExXmlListView.md#create) · [setGeometry](ExXmlListView.md#setgeometry) · [setItems](ExXmlListView.md#setitems) · [setSelected](ExXmlListView.md#setselected) · [view](ExXmlListView.md#view) |
| [ExXmlSurface](ExXmlSurface.md) | `libexux` | XML의 `<Surface>`에 프레임을 표시합니다.<br>[create](ExXmlSurface.md#create) · [setGeometry](ExXmlSurface.md#setgeometry) · [setPlaceholder](ExXmlSurface.md#setplaceholder) · [producer](ExXmlSurface.md#producer) · [present](ExXmlSurface.md#present) |

### 문자열과 입력기

| 인터페이스 | 라이브러리 | 역할 및 항목 |
| --- | --- | --- |
| [ExModule](ExModule.md) | `libec2` / `libex2` | 메인 스레드를 등록하고 해제합니다. 캐시에서 실행 파일명, 디렉터리, 전체 경로를 뷰로 반환합니다.<br>[max_path](ExModule.md#max_path) · [init](ExModule.md#init) · [fini](ExModule.md#fini) · [getName](ExModule.md#getname) · [getPath](ExModule.md#getpath) · [getFullPath](ExModule.md#getfullpath) |
| [ExPath](ExPath.md) | `libec2` / `libex2` | 현재 작업 디렉터리와 절대 경로를 조회하고 경로를 분리하거나 결합합니다. Windows의 와이드 문자 API용 경로로 변환합니다.<br>[separator](ExPath.md#separator) · [currentDirectory](ExPath.md#currentdirectory) · [isSeparator](ExPath.md#isseparator) · [normalizeSeparators](ExPath.md#isseparator) · [lastSeparator](ExPath.md#isseparator) · [isAbsolute](ExPath.md#isseparator) · [dirName](ExPath.md#dirname) · [baseName](ExPath.md#dirname) · [fileStem](ExPath.md#dirname) · [extension](ExPath.md#dirname) · [join](ExPath.md#join) · [absolute](ExPath.md#absolute) · [toWin32](ExPath.md#towin32) |
| [Platform](Platform.md) | `libec2` / `libex2` | 파일 정보와 실행 파일을 조회하며 환경 변수와 콘솔 출력을 설정합니다.<br>[exConsoleUtf8](Platform.md#exconsoleutf8) · [exFileStamp](Platform.md#exfilestamp) · [exFileExists](Platform.md#exfilestamp) · [exFindProgram](Platform.md#exfindprogram) · [exSetEnv](Platform.md#exfindprogram) |
| [ExIconv](ExIconv.md) | `libec2` / `libex2` | UTF-8을 검증하고 와이드 문자열과 UTF-32 문자열을 변환합니다.<br>[exValidUtf8](ExIconv.md#exvalidutf8) · [exUtf8ToWide](ExIconv.md#exutf8towide) · [exWideToUtf8](ExIconv.md#exwidetoutf8) · [exUtf8ToU32](ExIconv.md#exutf8tou32) · [exU32ToUtf8](ExIconv.md#exu32toutf8) · [mbs2wcs](ExIconv.md#mbs2wcs) · [wcs2mbs](ExIconv.md#wcs2mbs) · [wcs2utf8](ExIconv.md#wcs2utf8) · [ExCPUTF8](ExIconv.md#excputf8) · [ExCPACP0](ExIconv.md#excputf8) · [strsplit](ExIconv.md#strsplit) · [strtrim](ExIconv.md#strtrim) · [strltrim](ExIconv.md#strtrim) · [strrtrim](ExIconv.md#strtrim) |
| [ExHost](ExHost.md) | `libexux` | 윈도우와 이벤트 루프를 관리하고 키와 조합 이벤트를 전달합니다.<br>[init](ExHost.md#init) · [runGui](ExHost.md#rungui) · [open](ExHost.md#open) · [setBackdrop](ExHost.md#open) · [resizeHeadless](ExHost.md#renderpng) · [renderPng](ExHost.md#renderpng) · [dispatchKey](ExHost.md#dispatchkey) · [dispatchTextInput](ExHost.md#dispatchtextinput) · [입력 게이트](ExHost.md#입력-게이트) · [run](ExHost.md#run) · [onX11Event](ExHost.md#onx11event) |
| [ExTextInput](ExTextInput.md) | `libexux` | 조합 표시와 확정, 취소, 포커스 변경과 후보창 위치를 처리합니다.<br>[ExTextInput](ExTextInput.md#extextinput) · [ExTextInputTarget](ExTextInput.md#extextinputtarget) · [ExInputMethod](ExTextInput.md#exinputmethod) · [character](ExTextInput.md#character) |
| [ExHangulInput](ExHangulInput.md) | `libexux` | 두벌식과 천지인 입력을 한글로 조합합니다.<br>[inputJamo](ExHangulInput.md#inputjamo) · [inputCheonjiin](ExHangulInput.md#inputcheonjiin) · [preedit](ExHangulInput.md#preedit) · [dispatch](ExHangulInput.md#dispatch) |
| [ExTextField](ExTextField.md) | `libexux` | 한 줄 또는 여러 줄의 텍스트를 편집하고 입력한 값을 검증합니다.<br>[create](ExTextField.md#create) · [setText](ExTextField.md#settext) · [getText](ExTextField.md#settext) · [setPlaceholder](ExTextField.md#settext) · [getPlaceholder](ExTextField.md#settext) · [setMultiline](ExTextField.md#setmultiline) · [isMultiline](ExTextField.md#setmultiline) · [moveCaret](ExTextField.md#movecaret) · [textInput](ExTextField.md#textinput) · [commit](ExTextField.md#commit) |
| [ExTextEditor](ExTextEditor.md) | `libexux` | 문서를 편집하고 줄 번호와 선택 영역을 표시합니다.<br>[create](ExTextEditor.md#create) · [setDocument](ExTextEditor.md#setdocument) · [setWrap](ExTextEditor.md#setwrap) · [loadFile](ExTextEditor.md#loadfile) · [setSelection](ExTextEditor.md#setselection) · [find](ExTextEditor.md#find) · [key](ExTextEditor.md#key) |
| [ExTextDocument](ExTextDocument.md) | `libexux` | UTF-8 본문, 파일 인코딩, 실행 취소 이력과 검색을 관리합니다.<br>[text](ExTextDocument.md#text) · [loadFile](ExTextDocument.md#loadfile) · [replace](ExTextDocument.md#replace) · [find](ExTextDocument.md#find) |
| [ExClipboard](ExClipboard.md) | `libexux` | 클립보드에 UTF-8 텍스트를 쓰고 읽습니다.<br>[writeText](ExClipboard.md#writetext) · [readText](ExClipboard.md#readtext) |
| [ExTextLayout](ExTextLayout.md) | `libexux` | ICU로 글자 경계를 구하고 지원하는 FreeType 글꼴을 HanShape로 배치해 EXGL로 그립니다.<br>[exGraphemeBoundaries](ExTextLayout.md#exgraphemeboundaries) · [exNormalizeNfc](ExTextLayout.md#exnormalizenfc) · [shape](ExTextLayout.md#shape) · [width](ExTextLayout.md#xat) · [xAt](ExTextLayout.md#xat) · [xAfter](ExTextLayout.md#xat) · [byteAt](ExTextLayout.md#xat) · [align](ExTextLayout.md#align) · [draw](ExTextLayout.md#draw) · [Block](ExTextLayout.md#block) · [layout](ExTextLayout.md#block) · [lineCount](ExTextLayout.md#block) · [line](ExTextLayout.md#block) · [height](ExTextLayout.md#block) · [hitTest](ExTextLayout.md#hittest) · [caretRect](ExTextLayout.md#hittest) · [lineAt](ExTextLayout.md#hittest) · [moveVisual](ExTextLayout.md#hittest) · [selectionRects](ExTextLayout.md#hittest) |

### XML 화면과 프로젝트

| 인터페이스 | 라이브러리 | 역할 및 항목 |
| --- | --- | --- |
| [ExXml](ExXml.md) | `libexux` | UTF-8 XML을 읽고 요소와 속성을 다시 출력합니다.<br>[parse](ExXml.md#parse) · [parseFile](ExXml.md#parse) · [attr](ExXml.md#attr) · [findAttr](ExXml.md#attr) · [write](ExXml.md#write) · [escape](ExXml.md#write) |
| [ExRegistry](ExRegistry.md) | `libexux` | 태그에서 생성 함수, 속성 타입과 지원 이벤트를 찾습니다.<br>[add](ExRegistry.md#add) · [find](ExRegistry.md#find) · [all](ExRegistry.md#find) · [findProp](ExRegistry.md#findprop) · [hasEvent](ExRegistry.md#findprop) · [collectProps](ExRegistry.md#findprop) · [exParseValue](ExRegistry.md#exparsevalue) · [exTypeName](ExRegistry.md#exparsevalue) · [exFormatValue](ExRegistry.md#exparsevalue) · [exParseColor](ExRegistry.md#exparsecolor) · [exFormatColor](ExRegistry.md#exparsecolor) · [exCppValue](ExRegistry.md#excppvalue) · [exCppString](ExRegistry.md#excppvalue) · [exIsIdentifier](ExRegistry.md#excppvalue) |
| [ExModel](ExModel.md) | `libexux` | 화면 XML을 검증하고 위젯을 만들기 전에 진단을 확인합니다.<br>[parseFile](ExModel.md#parsefile) · [parseString](ExModel.md#parsefile) · [ok](ExModel.md#ok) · [count](ExModel.md#ok) · [report](ExModel.md#ok) · [findProp](ExModel.md#findprop) · [intProp](ExModel.md#findprop) · [resolve](ExModel.md#resolve) |
| [ExDoc](ExDoc.md) | `libexux` | 위젯 트리를 만들고 교체하며 현재 ID로 위젯을 찾습니다.<br>[load](ExDoc.md#load) · [build](ExDoc.md#build) · [buildIsolated](ExDoc.md#buildisolated) · [unload](ExDoc.md#unload) · [screen](ExDoc.md#screen) · [find](ExDoc.md#find) · [`get<T>`](ExDoc.md#find) · [bind](ExDoc.md#bind) · [handlerNames](ExDoc.md#bind) · [diagnostics](ExDoc.md#diagnostics) · [report](ExDoc.md#diagnostics) |
| [ExProject](ExProject.md) | `libexux` | 모듈과 클릭 링크를 검증하고 변경한 화면을 저장합니다.<br>[load](ExProject.md#load) · [parse](ExProject.md#parse) · [module](ExProject.md#module) · [link](ExProject.md#module) · [replaceScreen](ExProject.md#replacescreen) · [setLink](ExProject.md#setlink) · [toXml](ExProject.md#toxml) · [save](ExProject.md#save) · [exWriteTextFile](ExProject.md#exwritetextfile) |
| [ExProjectView](ExProjectView.md) | `libexux` | 기존 윈도우 안에 시작 화면과 대화상자를 표시합니다.<br>[build](ExProjectView.md#build) · [resize](ExProjectView.md#resize) · [openDialog](ExProjectView.md#opendialog) · [closeDialog](ExProjectView.md#opendialog) · [dialogId](ExProjectView.md#opendialog) · [find](ExProjectView.md#find) · [onModule](ExProjectView.md#onmodule) · [onLink](ExProjectView.md#onmodule) · [onError](ExProjectView.md#onmodule) · [reset](ExProjectView.md#reset) · [lifetime](ExProjectView.md#reset) |
| [ExCodegen](ExCodegen.md) | `libexux` | 단일 화면의 C++ 코드를 생성하고 사용자 구현과 병합합니다.<br>[generate](ExCodegen.md#generate) · [ExCodegenOptions](ExCodegen.md#excodegenoptions) · [write](ExCodegen.md#write) · [mergeStub](ExCodegen.md#mergestub) · [pascalCase](ExCodegen.md#pascalcase) · [includeGuard](ExCodegen.md#pascalcase) |

### 리스트뷰와 데이터

| 인터페이스 | 라이브러리 | 역할 및 항목 |
| --- | --- | --- |
| [ExListModel](ExListModel.md) | `libexux` | 리스트뷰가 요청하면 행 수와 각 행의 텍스트를 제공합니다.<br>[rowCount](ExListModel.md#rowcount) · [text](ExListModel.md#text) · [~ExListModel](ExListModel.md#exlistmodel) |
| [ExListView](ExListView.md) | `libexux` | 화면에 보이는 행을 재사용하며 선택과 스크롤을 처리합니다.<br>[CbSelect](ExListView.md#cbselect) · [clearRowCache](ExListView.md#clearrowcache) · [getCount](ExListView.md#getcount) · [getItemText](ExListView.md#getitemtext) · [getOffset](ExListView.md#getoffset) · [getSelect](ExListView.md#getselect) · [init](ExListView.md#init) · [maxOffset](ExListView.md#maxoffset) · [moveSelect](ExListView.md#moveselect) · [onKeyDown](ExListView.md#onkeydown) · [refresh](ExListView.md#refresh) · [scrollBy](ExListView.md#scrollby) · [setItems](ExListView.md#setitems) · [setModel](ExListView.md#setmodel) · [setOffset](ExListView.md#setoffset) · [setSelect](ExListView.md#setselect) · [ExXmlListView](ExXmlListView.md) |

### 레이아웃

| 인터페이스 | 라이브러리 | 역할 및 항목 |
| --- | --- | --- |
| [ExLayout](ExLayout.md) | `libexux` | 레이아웃이 공유하는 여백, 간격과 위젯 목록을 관리합니다.<br>[addWidget](ExLayout.md#addwidget) · [setMargin](ExLayout.md#setmargin) · [setSpacing](ExLayout.md#setspacing) |
| [ExHBoxLayout](ExHBoxLayout.md) | `libexux` | 가로로 배치하며 최소 폭과 가중치로 각 항목의 폭을 정합니다.<br>[apply](ExHBoxLayout.md#apply) |
| [ExVBoxLayout](ExVBoxLayout.md) | `libexux` | 세로로 배치하며 최소 높이와 가중치로 각 항목의 높이를 정합니다.<br>[apply](ExVBoxLayout.md#apply) |
| [ExGridLayout](ExGridLayout.md) | `libexux` | 열 수를 지정한 격자에 위젯을 순서대로 배치합니다.<br>[apply](ExGridLayout.md#apply) · [ExGridLayout](ExGridLayout.md#exgridlayout) · [setRowSpacing](ExGridLayout.md#setrowspacing) |
| [ExStackLayout](ExStackLayout.md) | `libexux` | 여러 페이지에 같은 영역을 지정하고 표시할 페이지를 고릅니다.<br>[apply](ExStackLayout.md#apply) · [setCurrentIndex](ExStackLayout.md#setcurrentindex) |

### 연결과 수명

| 인터페이스 | 라이브러리 | 역할 및 항목 |
| --- | --- | --- |
| [ExLink](ExLink.md) | `libec2` / `libex2` | 등록한 리스너 하나의 연결 상태를 확인하거나 해제합니다.<br>[linked](ExLink.md#linked) · [unlink](ExLink.md#unlink) · [ExLink](ExLink.md#exlink) |
| [ExLife](ExLife.md) | `libec2` / `libex2` | 수신자가 소유하는 수명 토큰을 발급하고 한 번에 무효화합니다.<br>[ExLife](ExLife.md#exlife) · [invalidate](ExLife.md#invalidate) · [weak](ExLife.md#weak) |
| [ExWeakLife](ExWeakLife.md) | `libec2` / `libex2` | 수신자의 수명을 늘리지 않고 이전 토큰의 만료를 확인합니다.<br>[ExWeakLife](ExWeakLife.md#exweaklife) · [expired](ExWeakLife.md#expired) |
| [ExGate](ExGate.md) | `libec2` / `libex2` | 송신자의 호출을 하나뿐인 리스너에게 전달하는 수신자 수명에 묶인 콜백 하나를 보관하며, 호출을 막을 수 있습니다.<br>[ExGate](ExGate.md#exgate) · [link](ExGate.md#link) · [linked](ExGate.md#linked) · [unlink](ExGate.md#unlink) · [block](ExGate.md#block) · [blocked](ExGate.md#block) · [unblock](ExGate.md#block) · [invoke](ExGate.md#invoke) · [ExGateOf](ExGate.md#exgateof) |
| [ExTimer](ExTimer.md) | `libec2` / `libex2` | 이벤트 루프에 일회성 또는 반복 콜백을 예약합니다.<br>[ExTimer](ExTimer.md#extimer) · [fini](ExTimer.md#fini) · [init](ExTimer.md#init) · [initBound](ExTimer.md#initbound) · [isActive](ExTimer.md#isactive) · [operator uint64](ExTimer.md#operator-uint64) · [setup](ExTimer.md#setup) · [start](ExTimer.md#start) · [startUs](ExTimer.md#startus) · [startAt](ExTimer.md#startat) · [stop](ExTimer.md#stop) · [tick](ExTimer.md#tick) · [userdata_of](ExTimer.md#userdata_of) |

### 메시지와 이벤트 루프

| 인터페이스 | 라이브러리 | 역할 및 항목 |
| --- | --- | --- |
| [ExApp](ExApp.md) | `libex2` | 메인 스레드를 등록하고 GUI 스레드를 시작하며 X11 연결과 위젯 수명을 관리합니다.<br>[init](ExApp.md#init) · [runGui](ExApp.md#rungui) · [mainWnd](ExApp.md#mainwnd) · [initX11](ExApp.md#initx11) · [finiX11](ExApp.md#finix11) · [collect](ExApp.md#collect) · [fini](ExApp.md#fini) · [btnClickTime](ExApp.md#btnclicktime) · [butRepeatCnt](ExApp.md#btnclicktime) · [keyRepeatCnt](ExApp.md#btnclicktime) |
| [ExObject](ExObject.md) | `libec2` / `libex2` | 객체의 등록 타입과 기반 클래스를 조회합니다.<br>[getTypeName](ExObject.md#gettypename) · [getDynamicTypeInfo](ExObject.md#gettypename) · [getStaticTypeInfo](ExObject.md#gettypename) · [ExIsBase](ExObject.md#exisbase) · [ExIsType](ExObject.md#exisbase) · [isBase](ExObject.md#exisbase) · [Ex_DECLARE_TYPEINFO](ExObject.md#ex_declare_typeinfo) |
| [ExThread](ExThread.md) | `libec2` / `libex2` | 작업 스레드를 시작하고 종료를 기다립니다.<br>[create](ExThread.md#create) · [join](ExThread.md#join) · [self](ExThread.md#self) · [getState](ExThread.md#getstate) · [ExGetCurrentTime](ExThread.md#exgetcurrenttime) · [ExThreadGetTime](ExThread.md#exthreadgettime) · [Proc](ExThread.md#create) · [id](ExThread.md#getstate) · [getPriority](ExThread.md#getpriority) · [setPriority](ExThread.md#getpriority) · [exit](ExThread.md#exit) |
| [ExWatch](ExWatch.md) | `libec2` / `libex2` | 입출력과 타이머를 감시하고, 잠금으로 워치 상태를 보호하며, 고정 큐로 워치 간 작업을 전달합니다. 기본 용량은 64칸이며 소유자가 더 작은 큐를 제공할 수 있습니다. `libec2` 생성자는 이름만 받습니다. `libex2`에서는 모달 루프의 최대 깊이도 지정할 수 있습니다. `exWatchDisp`가 지정되면 그 워치만 모달 루프에 진입합니다.<br>[init](ExWatch.md#init) · [Storage](ExWatch.md#init) · [fini](ExWatch.md#fini) · [ioAdd](ExWatch.md#ioadd) · [ioMod](ExWatch.md#iomod) · [ioDel](ExWatch.md#iodel) · [guiloop](ExWatch.md#beginmodal) · [beginModal](ExWatch.md#beginmodal) · [runModal](ExWatch.md#beginmodal) · [endModal](ExWatch.md#beginmodal) · [cancelModal](ExWatch.md#beginmodal) · [modalDepth](ExWatch.md#beginmodal) · [modalLimit](ExWatch.md#beginmodal) · [modalPeak](ExWatch.md#beginmodal) · [PostCapacity](ExWatch.md#post) · [setPostBudget](ExWatch.md#post) · [getPostBudget](ExWatch.md#post) · [setTimerCheckInterval](ExWatch.md#post) · [getTimerCheckInterval](ExWatch.md#post) · [postOverflows](ExWatch.md#post) · [Latest](ExWatch.md#post) · [post](ExWatch.md#post) · [postBatch](ExWatch.md#post) · [ExWatchGroup](ExWatch.md#exwatchgroup) · [enter](ExWatch.md#enter) · [leave](ExWatch.md#leave) · [isOwner](ExWatch.md#isowner) · [wakeup](ExWatch.md#wakeup) · [setHalt](ExWatch.md#sethalt) · [getHalt](ExWatch.md#sethalt) · [getTick](ExWatch.md#gettick) · [getTickMs](ExWatch.md#gettick) · [ExGetTickCount](ExWatch.md#gettick) · [process](ExWatch.md#process) · [ExHookProc](ExWatch.md#process) · [hookStartup](ExWatch.md#process) · [hookProcess](ExWatch.md#process) · [hookCleanup](ExWatch.md#process) |
| [ExMutex](ExMutex.md) | `libec2` / `libex2` | 재귀 잠금과 범위 기반 잠금 해제를 제공합니다.<br>[lock](ExMutex.md#lock) · [trylock](ExMutex.md#lock) · [unlock](ExMutex.md#lock) · [isowner](ExMutex.md#lock) · [ExAutoLock](ExMutex.md#exautolock) |
| [ExEvCnt](ExEvCnt.md) | `libec2` / `libex2` | Linux와 Windows에서 이벤트 카운터에 신호 값을 더하고 누적값을 읽습니다.<br>[ExEvCnt](ExEvCnt.md#exevcnt) · [fini](ExEvCnt.md#fini) · [getEvent](ExEvCnt.md#getevent) · [init](ExEvCnt.md#init) · [isSignaled](ExEvCnt.md#issignaled) · [operator int32](ExEvCnt.md#operator-int32) · [operator HANDLE](ExEvCnt.md#operator-int32) · [reset](ExEvCnt.md#reset) · [setEvent](ExEvCnt.md#setevent) · [signal](ExEvCnt.md#signal) |
| [ExMsg](ExMsg.md) | `libex2` | 윈도우에 전달할 메시지의 인자와 좌표를 구성합니다.<br>[clear](ExMsg.md#clear) · [ExMsg](ExMsg.md#exmsg) · [set](ExMsg.md#set) |
| [Global](Global.md) | `libex2` | 메시지를 게시하고 메인 루프를 제어합니다.<br>[onXeventSample](Global.md#onxeventsample) · [Ex_PtrCancelled](Global.md#ex_ptrcancelled) · [ExMainLoop](Global.md#exmainloop) · [ExQuitMainLoop](Global.md#exquitmainloop) · [ExPostMessage](Global.md#expostmessage) · [ExEmitMessage](Global.md#exemitmessage) · [ExEmitPtrMsg](Global.md#exemitptrmsg) · [PostMessage](Global.md#postmessage) · [ExPeekMessage](Global.md#expeekmessage) |
| [ExMsgFifo](ExMsgFifo.md) | `libex2` | 메시지를 값으로 복사하고 만료 메시지의 공간을 회수합니다.<br>[filter](ExMsgFifo.md#filter) · [getMessage](ExMsgFifo.md#getmessage) · [post](ExMsgFifo.md#post) · [seekMessage](ExMsgFifo.md#seekmessage) · [capacity](ExMsgFifo.md#capacity) · [size](ExMsgFifo.md#capacity) · [spare](ExMsgFifo.md#capacity) · [empty](ExMsgFifo.md#capacity) · [is_full](ExMsgFifo.md#capacity) · [enter](ExMsgFifo.md#enter) · [leave](ExMsgFifo.md#enter) · [clear](ExMsgFifo.md#clear) |

### 스트림과 소켓

| 인터페이스 | 라이브러리 | 역할 및 항목 |
| --- | --- | --- |
| [ExIoHandle](ExIoHandle.md) | `libec2` / `libex2` | 워치에 등록한 디스크립터를 소유하고 입출력 이벤트를 연결된 수신자 하나에 알립니다.<br>[ExIoEvent](ExIoHandle.md#exioevent) · [link](ExIoHandle.md#link) · [close](ExIoHandle.md#close) · [isOpen](ExIoHandle.md#isopen) · [getError](ExIoHandle.md#geterror) · [getHandle](ExIoHandle.md#gethandle) · [getWatch](ExIoHandle.md#getwatch) · [lifetime](ExIoHandle.md#lifetime) · [setWaitTimeout](ExIoHandle.md#setwaittimeout) · [setExpireTime](ExIoHandle.md#setexpiretime) · [getExpireTime](ExIoHandle.md#setexpiretime) · [refresh](ExIoHandle.md#setexpiretime) · [getModel](ExIoHandle.md#getmodel) · [파생 핸들](ExIoHandle.md#파생-핸들) · [linkDirect](ExIoHandle.md#link) · [unlinkReceiver](ExIoHandle.md#link) · [exErrnoFromWin32](ExIoHandle.md#exerrnofromwin32) · [exErrnoFromWinsock](ExIoHandle.md#exerrnofromwin32) · [exWinsockStartup](ExIoHandle.md#exerrnofromwin32) · [getWaitTimeout](ExIoHandle.md#setwaittimeout) |
| [ExStream](ExStream.md) | `libec2` / `libex2` | 크기를 제한한 입출력 버퍼로 비차단 바이트 스트림을 읽고 쓰며, framer로 패킷을 나눕니다.<br>[adopt](ExStream.md#adopt) · [open](ExStream.md#open) · [write](ExStream.md#write) · [prepareBuffers](ExStream.md#preparebuffers) · [linkFramer](ExStream.md#linkframer) · [ExIoPacket](ExStream.md#linkframer) · [read](ExStream.md#read) · [readAll](ExStream.md#readall) · [skip](ExStream.md#skip) · [peek](ExStream.md#peek) · [available](ExStream.md#available) · [pending](ExStream.md#pending) · [flushAndClose](ExStream.md#flushandclose) · [close](ExStream.md#close) · [getState](ExStream.md#getstate) · [isPacket](ExStream.md#ispacket) · [setBufferLimits](ExStream.md#setbufferlimits) · [linkFramerDirect](ExStream.md#linkframer) · [unlinkFramer](ExStream.md#linkframer) · [pendingRecords](ExStream.md#pending) · [peakPending](ExStream.md#pending) · [peakRecords](ExStream.md#pending) · [outputOverflows](ExStream.md#pending) |
| [ExIoFifo](ExIoFifo.md) | `libec2` / `libex2` | 이름 있는 FIFO로 두 프로세스를 연결합니다. Linux는 POSIX FIFO, Windows는 명명된 파이프를 사용합니다.<br>[create](ExIoFifo.md#create) · [open](ExIoFifo.md#open) · [close](ExIoFifo.md#close) · [path](ExIoFifo.md#path) · [파생 스트림 참고](ExIoFifo.md#파생-스트림-참고) |
| [ExIoOverlap](ExIoOverlap.md) | `libec2` / `libex2` | `ExStream`이 Windows의 파일, 파이프, 직렬 포트에 쓰는 것처럼 완료 기반 I/O 위에서 블로킹 없이 읽고 씁니다. OS 쪽은 교체할 수 있는 포트가 맡습니다.<br>[ExIoOverlap](ExIoOverlap.md#exiooverlap) · [Port](ExIoOverlap.md#port) · [wake](ExIoOverlap.md#wake) · [read](ExIoOverlap.md#read) · [write](ExIoOverlap.md#write) · [cancel](ExIoOverlap.md#cancel) · [isReading](ExIoOverlap.md#isreading) · [ExIoOverlapWin32](ExIoOverlap.md#exiooverlapwin32) |
| [ExSerial](ExSerial.md) | `libec2` / `libex2` | 직렬 포트를 raw 모드로 열고 회선 설정을 적용합니다.<br>[ExSerialConfig](ExSerial.md#exserialconfig) · [open](ExSerial.md#open) · [configure](ExSerial.md#configure) |
| [ExSockAddr](ExSockAddr.md) | `libec2` / `libex2` | IPv4, IPv6, 로컬 소켓 주소를 담습니다.<br>[parse](ExSockAddr.md#parse) · [resolve](ExSockAddr.md#resolve) · [local](ExSockAddr.md#local) · [loopback](ExSockAddr.md#loopback) · [anyIPv4](ExSockAddr.md#anyipv4) · [isValid](ExSockAddr.md#isvalid) · [getFamily](ExSockAddr.md#getfamily) · [getPort](ExSockAddr.md#getport) · [toString](ExSockAddr.md#tostring) · [data](ExSockAddr.md#data) |
| [ExSocket](ExSocket.md) | `libec2` / `libex2` | 비차단 TCP·로컬 스트림 소켓으로 연결합니다.<br>[connect](ExSocket.md#connect) · [adopt](ExSocket.md#adopt) · [localAddress](ExSocket.md#localaddress) · [peerAddress](ExSocket.md#peeraddress) · [setNoDelay](ExSocket.md#setnodelay) · [setKeepAlive](ExSocket.md#setkeepalive) |
| [ExServer](ExServer.md) | `libec2` / `libex2` | 주소에서 연결을 기다리고 들어온 연결을 소켓에 넘깁니다.<br>[listen](ExServer.md#listen) · [accept](ExServer.md#accept) · [localAddress](ExServer.md#localaddress) |
| [ExDatagram](ExDatagram.md) | `libec2` / `libex2` | UDP·로컬 데이터그램을 주고받으며 `ExStream` 인터페이스로도 사용할 수 있습니다.<br>[open](ExDatagram.md#open) · [setPeer](ExDatagram.md#setpeer) · [getPeer](ExDatagram.md#setpeer) · [getSender](ExDatagram.md#setpeer) · [sendTo](ExDatagram.md#sendto) · [receiveFrom](ExDatagram.md#receivefrom) · [localAddress](ExDatagram.md#localaddress) |

### 화면과 좌표

| 인터페이스 | 라이브러리 | 역할 및 항목 |
| --- | --- | --- |
| [ExBox](ExBox.md) | `libex2` | 점, 크기와 사각형을 표현하고 교집합과 경계를 계산합니다.<br>[ExPoint](ExBox.md#expoint) · [ExSize](ExBox.md#exsize) · [ExRect](ExBox.md#exrect) · [ExBox](ExBox.md#exbox) · [set](ExBox.md#set) · [move](ExBox.md#move) · [inset](ExBox.md#inset) · [offset](ExBox.md#offset) · [center](ExBox.md#center) · [contain](ExBox.md#contain) · [valid](ExBox.md#valid) · [empty](ExBox.md#empty) · [intersect](ExBox.md#intersect) · [isIntersect](ExBox.md#isintersect) · [join](ExBox.md#join) · [clamp](ExBox.md#clamp) · [ExSize::zero](ExBox.md#clamp) · [sort](ExBox.md#sort) |
| [ExRegion](ExRegion.md) | `libex2` | 사각형 집합을 결합하고 포함 여부와 클립 영역을 확인합니다.<br>[bindStorage](ExRegion.md#exregion) · [overflowed](ExRegion.md#exregion) · [poolFailed](ExRegion.md#exregion) · [ExRegion](ExRegion.md#exregion) · [combine](ExRegion.md#combine) · [intersect](ExRegion.md#intersect) · [subtract](ExRegion.md#subtract) · [x_or](ExRegion.md#x_or) · [contain](ExRegion.md#contain) · [empty](ExRegion.md#empty) · [equal](ExRegion.md#equal) · [getClipRect](ExRegion.md#getcliprect) · [getRects](ExRegion.md#getrects) · [move](ExRegion.md#move) · [shrink](ExRegion.md#shrink) · [setRect](ExRegion.md#setrect) · [setEmpty](ExRegion.md#setempty) · [copy](ExRegion.md#copy) · [clear](ExRegion.md#clear) · [enumSpansintersect](ExRegion.md#enumspansintersect) |
| [ExCanvas](ExCanvas.md) | `libex2` | `ExWindow`에 연결할 그리기 버퍼를 준비하고 크기를 바꿉니다.<br>[fbo (ExImage)](ExCanvas.md#fbo) · [gc()](ExCanvas.md#gc) · [prepare()](ExCanvas.md#prepare) · [dc (ExAppGl*)](ExCanvas.md#dc) · [init (ExImage::Buffer)](ExCanvas.md#init) · [init](ExCanvas.md#init) · [resize](ExCanvas.md#resize) · [ensureSize](ExCanvas.md#resize) · [isReady](ExCanvas.md#isready-covers) · [covers](ExCanvas.md#isready-covers) · [frameFailed](ExCanvas.md#framefailed) · [createMemGC](ExCanvas.md#creatememgc) · [deleteMemGC](ExCanvas.md#creatememgc) |
| [ExImage](ExImage.md) | `libex2` | BMP·GIF(첫 프레임)·JPEG·PNG·TIFF(첫 페이지)를 읽고, 이미지 버퍼를 관리합니다. EXGL 함수로 영역을 채우고 테두리를 그리거나 픽셀을 복사·합성합니다.<br>[init (ExImage::Buffer)](ExImage.md#init) · [create](ExImage.md#create) · [init](ExImage.md#init) · [clear](ExImage.md#clear) · [load](ExImage.md#load) · [loadFd](ExImage.md#loadfd) · [savePng](ExImage.md#savepng) · [savePngFd](ExImage.md#savepngfd) · [getPixel](ExImage.md#getpixel) · [setPixel](ExImage.md#setpixel) · [fill](ExImage.md#fill) · [makeTrans](ExImage.md#maketrans) · [applyOpacity](ExImage.md#applyopacity) · [grayscale](ExImage.md#grayscale) · [invert](ExImage.md#invert) · [flip](ExImage.md#flip) · [scaleFrom](ExImage.md#scalefrom) · [rotateFrom](ExImage.md#rotatefrom) · [ExImage::markReadOnly](ExImage.md#markreadonly) · [ExglFillMode](ExImage.md#exglbitmapfill) · [exglBitmapFill](ExImage.md#exglbitmapfill) · [exglBitmapDrawBox](ExImage.md#exglbitmapdrawbox) · [ExglBlitMode](ExImage.md#exglbitmapblit) · [exglBitmapBlit](ExImage.md#exglbitmapblit) · [ExglCtx::drawImage](ExImage.md#exglctxdrawimage) · [getBitsSize](ExImage.md#getbitssize) |
| [ExglSurface](ExglSurface.md) | `libex2` | ARGB32 이미지를 생성하고 참조와 알파 분류 기록을 관리합니다.<br>[ExglFormat](ExglSurface.md#create) · [create](ExglSurface.md#create) · [createForData](ExglSurface.md#createfordata) · [strideForWidth](ExglSurface.md#strideforwidth) · [status](ExglSurface.md#status) · [retain](ExglSurface.md#retain) · [release](ExglSurface.md#release) · [markDirty](ExglSurface.md#markdirty) |
| [ExglText](ExglText.md) | `libex2` | 측정값으로 기준선 시작점을 구합니다.<br>[ExglFontExtents](ExglText.md#exglfontextents) · [ExglTextExtents](ExglText.md#exgltextextents) · [ExglCtx::fontExtents](ExglText.md#exglfontextents) · [ExglCtx::textExtents](ExglText.md#exgltextextents) · [ExglTextMetrics](ExglText.md#exgltextmetrics) · [ExglTextMetrics::from](ExglText.md#exgltextmetrics) · [align](ExglText.md#align) |
| [ExglCtx](AppGl.md#exglctx) · [ExglMatrix](AppGl.md#exglmatrix) · [ExglCtx::create](AppGl.md#exglctxcreate) · [ExglCtx::newPath](AppGl.md#exglctxnewpath) · [AppGl](AppGl.md) | `libex2` · `appcommon` | 그리기 컨텍스트를 빌려 변경 영역에 그리고 픽셀과 PNG를 처리합니다.<br>[ExglPoint](AppGl.md#exglctx) · [ExglSize](AppGl.md#exglctx) · [ExglRect](AppGl.md#exglctx) · [ExglBox](AppGl.md#exglctx) · [ExglCtx::Text](ExglText.md) · [ExglColor](AppGl.md#exglctx) · [ExglStatus](AppGl.md#exglstatus) · [ExglCtx::status](AppGl.md#exglstatus) · [ExglCtx::statusOf](AppGl.md#exglstatus) · [exglStatusToString](AppGl.md#exglstatus) · [ExglCtx::setMatrix](AppGl.md#exglctxsetmatrix) · [ExglCtx::transform](AppGl.md#exglctxsetmatrix) · [ExglMatrix::tryInvert](AppGl.md#exglmatrix) · [ExglPattern](AppGl.md#exglpattern) · [ExglPattern::addColorStop](AppGl.md#exglpattern) · [ExglCtx::setSource](AppGl.md#exglpattern) · [ExglCtx::newSubPath](AppGl.md#exglctxnewpath) · [ExglCtx::moveTo](AppGl.md#exglctxnewpath) · [ExglCtx::lineTo](AppGl.md#exglctxnewpath) · [ExglCtx::relMoveTo](AppGl.md#exglctxnewpath) · [ExglCtx::relLineTo](AppGl.md#exglctxnewpath) · [ExglCtx::curveTo](AppGl.md#exglctxnewpath) · [ExglCtx::closePath](AppGl.md#exglctxnewpath) · [ExglCtx::rectangle](AppGl.md#exglctxnewpath) · [ExglCtx::arc](AppGl.md#exglctxnewpath) · [ExglCtx::arcNegative](AppGl.md#exglctxnewpath) · [ExglCtx::hasCurrentPoint](AppGl.md#exglctxnewpath) · [ExglCtx::getCurrentPoint](AppGl.md#exglctxnewpath) · [ExglCtx::paint](AppGl.md#exglctxnewpath) · [ExglCtx::paintWithAlpha](AppGl.md#exglctxnewpath) · [ExglCtx::stroke](AppGl.md#exglctxnewpath) · [ExglCtx::strokePreserve](AppGl.md#exglctxnewpath) · [ExglCtx::fill](AppGl.md#exglctxnewpath) · [ExglCtx::fillPreserve](AppGl.md#exglctxnewpath) · [ExglCtx::setSourceRgba](AppGl.md#exglctxcreate) · [ExglCtx::setSourceRgb](AppGl.md#exglctxcreate) · [ExglCtx::setSourceSurface](AppGl.md#exglctxcreate) · [ExglCtx::getTarget](AppGl.md#exglctxcreate) · [ExglCtx::destroy](AppGl.md#exglctxcreate) · [ExglCtx::save](AppGl.md#exglctxcreate) · [ExglCtx::restore](AppGl.md#exglctxcreate) · [ExglOperator](AppGl.md#exglctxcreate) · [ExglLineCap](AppGl.md#exglctxcreate) · [ExglLineJoin](AppGl.md#exglctxcreate) · [ExglAntialias](AppGl.md#exglctxcreate) · [ExglFillRule](AppGl.md#exglctxcreate) · [ExglCtx::setOperator](AppGl.md#exglctxcreate) · [ExglCtx::setLineWidth](AppGl.md#exglctxcreate) · [ExglCtx::setLineCap](AppGl.md#exglctxcreate) · [ExglCtx::setLineJoin](AppGl.md#exglctxcreate) · [ExglCtx::setAntialias](AppGl.md#exglctxcreate) · [ExglCtx::setFillRule](AppGl.md#exglctxcreate) · [ExglCtx::clipPreserve](AppGl.md#exglctxcreate) · [ExglClip](AppGl.md#exglclip) · [ExglCtx::clip](AppGl.md#exglctxcreate) · [ExglCtx::resetClip](AppGl.md#exglctxcreate) · [ExglCtx::clipExtents](AppGl.md#exglctxcreate) · [ExglCtx::setFontFace](AppGl.md#exglctxcreate) · [ExglCtx::setFontSize](AppGl.md#exglctxcreate) · [ExglCtx::drawText](AppGl.md#exglctxdrawtext) · [ExglCtx::blitGlyph](AppGl.md#exglctxdrawtext) · [ExglCtx::showText](AppGl.md#exglctxcreate) · [AppGl](AppGl.md#appgl) · [gc](AppGl.md#appgl) · [operator cairo_t*](AppGl.md#appgl) · [fill_rect_rgba](AppGl.md#fill_rect_rgba) · [Face](AppGl.md#face) · [Face::initFtLib](AppGl.md#face) · [Face::load](AppGl.md#face) · [Face::destroy](AppGl.md#face) · [Face::finiFtLib](AppGl.md#face) · [set_font](AppGl.md#set_font) · [exDrawText](AppGl.md#exdrawtext) · [textMetrics](AppGl.md#textmetrics) · [cairo_surface_flush](AppGl.md#cairo_surface_flush) · [cairo_surface_write_to_png](AppGl.md#cairo_surface_write_to_png) · [cairo_scaled_font_text_to_glyphs](AppGl.md#cairo_scaled_font_text_to_glyphs) · [writePng](AppGl.md#cairo_surface_write_to_png) · [readPng](AppGl.md#cairo_surface_write_to_png) |
| [ExRender](ExRender.md) | `libex2` | `ExWindow`의 가림 영역과 변경 영역을 계산해 캔버스에 그립니다.<br>[render](ExRender.md#render) |
| [ExScreenTransform](ExScreenTransform.md) | `libex2` | 화면 회전과 반전을 적용하고 터치 입력을 논리 좌표로 되돌립니다.<br>[ExScreenTransform](ExScreenTransform.md#exscreentransform) · [logicalSize](ExScreenTransform.md#logicalsize) · [matrix](ExScreenTransform.md#matrix) · [physicalSize](ExScreenTransform.md#physicalsize) · [setFlip](ExScreenTransform.md#setflip) · [setPhysicalSize](ExScreenTransform.md#setphysicalsize) · [setRotation](ExScreenTransform.md#setrotation) · [toLogical](ExScreenTransform.md#tological) · [toPhysical](ExScreenTransform.md#tophysical) |
