# libex2와 libexux 사용법

[English](README.en.md)

[QNX 형식 API 레퍼런스](../../docs/refdoc/ko/api/README.md) ·
[앱 색인](../../docs/refdoc/ko/app/README.md) · [작업 메모](workmemo.md) ·
[변경 이력](../../docs/refdoc/libexux.md) ·
[통합 설계와 이관 안내](../../docs/devnote/22_Integrated_Design.md) ·
[위젯 계층도](../../docs/devnote/img/22-01-widget-hierarchy.svg)

`libex2`는 위젯 트리를 관리하고 사용자 입력과 화면 갱신을 처리합니다.
`libexux`는 이 기능을 바탕으로 버튼, 리스트뷰, 대화상자 등 공용 위젯을 제공합니다.
콘솔 앱의 이벤트 처리와 통신은 [libec2 사용법](../CORE.md)에서 확인하면 됩니다.

`libex2`와 `libexux`는 모두 C++17을 사용합니다.
Linux의 `extk-1.2/`에서 `make libex2`와 `make libexux`는 EXGL을 사용합니다.
`libexux`의 소스와 [Makefile](Makefile), [테스트](tests/)와 안내서는
[`extk-1.2/libex2/exux/`](./)에 있습니다.
Qt와 QNX Photon에서 참고한 기능을 기존 이벤트 루프와 위젯 트리에 맞춰 구현했습니다.
두 프레임워크를 설치할 필요는 없습니다.

연결과 수명 관리, 포커스 탐색, 화면 좌표 변환, 스트림과 소켓 입출력은 [libex2](../)에
있습니다.
기본 위젯만 사용하는 앱은 [`<extk2.h>`](../extk/extk2.h)를 포함하고 `libex2`를
링크합니다.
버튼, 버튼 그룹, 레이아웃 등 확장 기능은 [exux2.h](exux2.h)로,
XML 화면과 코드 생성은 [exbuilder.h](exbuilder.h)로 불러옵니다.

기본 API와 툴킷의 클래스 이름은 `ExLink`, `ExButton`처럼 `Ex`로 시작합니다.
툴킷의 파일명과 독립 함수에는 `ex`를 사용합니다.
표준 위젯의 기반 클래스 [ExBasic](exbasic.h)과 이벤트 열거형 [ExEvent](excore.h)는
`libexux`에 속하며 [`<exux2.h>`](exux2.h)로 사용합니다.
두 라이브러리의 헤더와 빌더가 생성한 헤더는 `__파일명_h__` 형식의 인클루드 가드를 사용합니다.
예를 들어 `exlink.h`의 가드는 `__exlink_h__`입니다.
[회귀 테스트](CHANGELOG.md#회귀-테스트)에서 기능별 동작과 테스트 코드를 확인할 수 있습니다.

| 빌드 대상 | 공개 API | 용도 |
| --- | --- | --- |
| [libex2](../extk/extk2.h) | [ExLink, ExLife, ExWeakLife, ExGate](../excu/exlink.h), [ExTimer](../excu/extimer.h) | 콜백 해제와 수신자 수명에 맞춘 타이머 중단 |
| libex2 | [ExPostMessage](../extk/exmessage.h) | 메시지 복사, 수신자 소멸 시 폐기, 선택적 포인터 이동 병합 |
| libex2 | [ExFocusScope](../extk/exfocus.h) | 포커스 순회, 키 이벤트 전달과 활성화 |
| libex2 | [ExScreenTransform](../extk/exscreen.h), [ExWindow](../extk/exwindow.h) | 좌표 변환과 변경 영역별 출력 |
| libex2 | [ExStream, ExIoFifo](../excu/exstream.h), [ExSerial](../excu/exserial.h), [ExSocket, ExServer, ExDatagram](../excu/exsocket.h) | 파이프·직렬 포트·소켓의 비차단 입출력, 버퍼 한도와 대기 시간 |
| [libexux](exux2.h) | [ExButton](exbutton.h) | 버튼의 이미지, 텍스트와 상태 표시 |
| libexux | [ExButtonGroup](exbuttongroup.h) | 단일·다중 선택과 변경 알림 |
| libexux | [ExHBoxLayout, ExVBoxLayout, ExGridLayout, ExStackLayout](exlayout.h) | 여백, 간격, 최소 크기와 가중치에 따른 배치 |
| libexux | [ExDialog](exdialog.h) | 비동기 또는 동기 팝업, 중첩 실행과 포커스 복원 |
| libexux | [ExListModel, ExListView](exlistview.h) | 가시 행 재사용, 선택, 키보드와 터치 스크롤 |
| libexux | [ExRegistry, ExRes, ExTheme](excore.h) | 위젯 클래스 등록, 글꼴·이미지 관리, 테마 설정 |
| libexux | [ExBasic, ExLabel, ExSlider, ExXmlButton 등](exbasic.h) | C++와 XML에서 함께 쓰는 표준 위젯 |
| libex2 | [exiconv.h](../excu/exiconv.h) | UTF-8 검사와 유니코드 변환 |
| libexux | [ExTextInput](extextinput.h) · [ExHangulInput](exhangulinput.h) | 운영체제 입력기와 내장 두벌식·천지인 자판 |
| libexux | [ExTextField](extextfield.h) · [ExTextLayout](extextlayout.h) | 한 줄과 여러 줄의 UTF-8 편집, 양방향 문단 배치와 위치 계산 |
| libexux | [ExTextEditor](extexteditor.h) · [ExTextDocument](extextdocument.h) · [ExClipboard](exclipboard.h) | 문서 편집, 검색, 실행 취소와 클립보드를 통한 텍스트 교환 |
| libexux | [ExSurface](exsurface.h) | 작업자가 완성한 최신 ARGB32 프레임 표시 |

## C++에서 공용 위젯 사용

`<exux2.h>`는 [excore.h](excore.h)와 [exbasic.h](exbasic.h)를 포함합니다.
XML 문서 없이도 기존 `ExWidget` 아래에 위젯을 만들 수 있습니다.

```cpp
#include <exux2.h>

ExLabel* addTitle(ExWidget* parent) {
    auto* title = ExLabel::create(parent);
    title->setGeometry(12, 12, 140, 28);
    title->setText("설정");
    return title;
}
```

`create(parent)`로 만든 위젯은 부모가 파괴될 때 함께 해제됩니다.
`ExFocusScope`로 포커스를 옮길 때는 비활성 상태이거나 숨겨진 컨테이너의 자식을 건너뜁니다.
`ExListView`와 `ExListBox`는 선택 이동과 가시 영역 계산을 공유합니다.
`ExListView`는 외부 모델을 참조하고, `ExListBox`는 XML의 `items` 문자열에서 읽은 항목을 보관합니다.

## 한글 입력과 편집

공용 문자열과 경로는 UTF-8로 전달해주세요.
[ExHost](../../docs/refdoc/ko/api/ExHost.md)는 XIM과 Windows IME를 윈도우에 연결합니다.
직접 만든 편집기에서는
[ExTextInputTarget](../../docs/refdoc/ko/api/ExTextInput.md#extextinputtarget)을
구현하고 윈도우 기준 커서 사각형을 반환해주세요.
조합 중인 글자는 별도로 그리며 확정 시 선택 영역을 한 번 교체합니다.
[ExTextField::setText()](../../docs/refdoc/ko/api/ExTextField.md#settext)는
입력란의 본문과 편집을 취소할 때 복원할 값을 함께 지정합니다.
[ExTextField::commit()](../../docs/refdoc/ko/api/ExTextField.md#commit)은 필드 값의 검증과 확정을
담당합니다.

[내장 자판 예제](../../docs/refdoc/ko/api/ExHangulInput.md#examples)는 OS 입력기가 없는 fb0에서도
사용할 수 있습니다.
[글자 배치 예제](../../docs/refdoc/ko/api/ExTextLayout.md#examples)에서 너비 측정과 커서 이동에 같은
글자 경계를 사용하는 방법을 확인하면 됩니다.

## 문서 편집

[ExTextEditor](../../docs/refdoc/ko/api/ExTextEditor.md#examples)는 줄 번호를 표시하고
검색, 바꾸기와 실행 취소를 지원합니다.
[ExTextDocument](../../docs/refdoc/ko/api/ExTextDocument.md)는 본문과 실행 취소 이력을 저장합니다.
탭을 전환할 때는 `view()`와 `document()`가 반환하는 문서 핸들을 보관합니다.
탭을 다시 열 때는 `setDocument()`와 `restoreView()`를 차례로 호출합니다.
선택 범위는 UTF-8 바이트 단위로 표시하고 줄과 열은 1부터 셉니다.

[검색과 바꾸기](extextsearch.cpp)는 ICU 정규식 API를 사용합니다.
GNU Make 정적 링크에서는 검색을 호출하는 앱만 `libicui18n`을 불러옵니다.
공유 `libexux`에는 검색 구현과 `libicui18n` 의존성이 포함됩니다.

## 버튼과 리스트뷰의 렌더러 선택

[확장 위젯](exux2.h)과 XML 화면은 EXGL로 그립니다.
`ExBasic::paint()`는 `ExglCtx&`를 받습니다.
`paint()`와 [Draw 콜백](../extk/excbfunc.h)에서는 위젯을 조작하지 않습니다.
현재 위젯과 다른 위젯의 상태를 읽고 지정된 영역에만 그립니다.
속성 변경과 `damage()` 호출은 입력 처리기나 타이머에서 합니다.
글꼴 팩을 미리 읽거나 `ExRes::loadFont()`로 FreeType 글꼴을 준비할 수 있습니다.

정적 함수 [`ExglText::align()`](../../docs/refdoc/ko/api/ExglText.md#align)은
`gl.textMetrics(text)`의 측정값으로 사각형 안에서 기준선 시작점을 계산합니다.
EXGL에서는 `libex2`만으로 [`exDrawText()`](../../docs/refdoc/ko/api/AppGl.md#exdrawtext)에
기준선 시작점이나 사각형을 전달해 한 줄을 그릴 수 있습니다.
[ExTextLayout](extextlayout.h)으로 한 줄을 배치하고 그릴 때는 `libexux`도 사용합니다.
`ExTextLayout::align()`은 배치한 줄의 폭을 `ExglText::align()`에 전달합니다.
두 함수 모두 `ExglText::Left | ExglText::VCenter`를 지정하면 왼쪽 가운데에 정렬합니다.

[extextlayout.h](extextlayout.h)는 글자 경계와 NFC 정규화 함수를 선언합니다.
[ExTextLayout](extextlayout.cpp)은 ICU로 원문의 UTF-8 글자 경계를 구합니다.
표시할 때만 NFC로 정규화하므로 분해형 한글을 그린 뒤에도 커서는 원문 경계를 따라 이동합니다.
왼쪽에서 오른쪽으로 읽는 한 줄은 `ExTextLayout::shape()`으로 배치합니다.
[`ExTextLayout::Block`](../../docs/refdoc/ko/api/ExTextLayout.md#block)은 문단의 기본 방향을
결정하고 표시할 줄마다 글리프 순서와 기준선을 구합니다.
영역 너비에 맞춰 공백 뒤에서 우선 줄을 바꾸고 문단 전체를 세로로 정렬합니다.
`ExLabel::setWrap(true)`로 여러 줄을 표시하고 `ExTextField::setMultiline(true)`로 편집합니다.

[HanShape](exhanshape.cpp)는 FreeType 글꼴의 글리프 번호로 한글과 라틴 문자를 배치하고
오른쪽에서 왼쪽으로 읽는 구간의 히브리 문자와 아랍어 연결형을 처리합니다.
글꼴에 글자가 빠진 경우 같은 `ExRes`의 기본 글꼴과
[`setFallbackFonts()`](../../docs/refdoc/ko/api/ExRes.md#setfallbackfonts)로 지정한 글꼴에서
글자 전체를 지원하는 첫 번째 글꼴을 찾습니다.
히브리어와 아랍어에는 그 언어를 지원하는 글꼴을 별도로 등록해주세요.
EXGL 글꼴 팩은 유니코드 코드 포인트로 비트맵을 찾습니다.

Cairo를 쓰는 앱은 그리기 콜백에서 [AppGl](../../appcommon/appgl.h)을 생성합니다.
`AppGl`이 소멸할 때까지 캔버스의 픽셀 버퍼를 유지해주세요.
Linux에서 정적으로 링크할 때는 `libexux`, `libex2`, 시스템 라이브러리 순으로 지정합니다.
Cairo를 선택해도 같은 두 라이브러리를 사용합니다.

Linux 호스트의 `extk-1.2/`에서 기본 시험과 선택적인 Cairo 앱 시험을 실행합니다.

```sh
make -C libex2/exux CONF_X11=n all test
make -C libex2/exux CONF_X11=n test-cairo
out/dbg/libexux_fb0_x64/tools/exgl_bake --widgets appdemo/res out/dbg/menu.fonts "설정 목록"
```

## 작업 스레드의 영상 표시

[ExSurface](../../docs/refdoc/ko/api/ExSurface.md#examples)를 부모 위젯에 붙이고 GUI 스레드에서
`producer()`를 호출합니다.
작업 스레드는 핸들 사본의 `publish()`를 호출해 사전 곱한 ARGB32로 이미지 전체를 채웁니다.
일반 색상을 직접 쓸 때는
[`ExImage::premultiplyArgb()`](../../docs/refdoc/ko/api/ExImage.md#premultiplyargb)로
한 번 변환합니다.
GUI 타이머에서 `present()`를 호출하면 가장 최근에 완성된 프레임을 채택하고 위젯 갱신을 요청합니다.
중간 프레임을 생략할 수 있는 영상이나 지도 미리보기에 적합합니다.
각 입력을 모두 처리해야 하는 이벤트에는
[메시지 큐](../../docs/refdoc/ko/api/Global.md#expostmessage)를 사용합니다.

`publish()`는 `ExImage*`를 전달하며 `bits`와 행 간격 `bpl`을 사용합니다.
Cairo를 쓰는 앱에서도 콜백의 인자는 `ExImage*`입니다.
EGL과 OpenGL ES 3 개발 환경이 있으면 별도의 96×64 오프스크린 합성 시험을 실행할 수 있습니다.
호스트의 기본 EGL 플랫폼은 `surfaceless`이며 환경 변수 `EGL_PLATFORM`으로 바꿀 수 있습니다.

```sh
make -C libex2/exux CONF_X11=y test-gles
```

MX8 SDK 셸에서는 `make -C libex2/exux CONF_SDK=MX8 CONF_X11=n gles-probe`로 시험
바이너리만 만듭니다.
실제 윈도우에 표시하거나 보드의 하드웨어 레이어를 설정하지 않습니다.

## XML 화면 빌더

[extkbldr 사용법](../../extkbldr/README.md) · [XML 위젯과 속성](../../extkbldr/WIDGETS.md) ·
[설정 프로젝트](../../extkbldr/ui/settings-project/settings-demo.xml)

`extk-1.2/`에서 `make -j4 extkbldr`로 X11 편집기를 빌드합니다.
x86-64에서는 `out/dbg/extkbldr_x11_x64_a.bin edit extkbldr/ui/widgets.xml`로 갤러리를 엽니다.
기본 장치 빌드에 편집기 실행 파일은 포함하지 않습니다.

- [exbuilder.h](exbuilder.h)는 [exux2.h](exux2.h)를 포함하고
  XML 문서, 화면 프로젝트, 코드 생성, 윈도우 호스트를 제공합니다.
- 콘솔과 GUI 앱에서 사용하는 경로·파일·환경 변수 함수는
  [explat.h](../excu/explat.h)에 선언합니다.
  [excu2.h](../excu/excu2.h)와 [extk2.h](../extk/extk2.h)가 이 헤더를 포함합니다.
- [ExHost::init()](exhost.h)은 운영체제에 맞춰 `ExApp`을 초기화합니다.
  `ExHost(argc, argv)`를 사용하면 생성자가 이 함수를 호출하고 Main Watch를 초기화합니다.
  [exWriteTextFile()](exproject.h)은 프로젝트 객체 없이도 파일 하나를 교체합니다.
- [입력과 포커스](../../extkbldr/README.md#입력과-포커스)는 `ExFocusScope`를 사용합니다.
  `ExDialog`는 프로젝트 대화상자를 닫을 때 이전 포커스를 복원합니다.
- XML의 `<Button>`은 `ExXmlButton`으로 생성합니다.
  C++에서는 `ExButton`도 함께 쓸 수 있습니다.
- XML 런타임 소스는 `libex2/exux/`에서 공용 위젯과 함께 빌드합니다.
  [편집기 소스](../../extkbldr/src), [예제](../../extkbldr/ui)와 [회귀 시험](../../extkbldr/test)은
  `extkbldr/`에 있습니다.
- 한 프로세스에서 여러 화면을 함께 유지하려면 `ExDoc::buildIsolated()`를 사용합니다.
  부모는 살아 있는 윈도우에 연결되어 있어야 합니다.
  기본 `load()`와 `build()`는 윈도우에서 분리된 부모도 허용하며, 새 트리를 완성한 뒤
  공유 리소스를 교체합니다.
- [ExDoc](exdoc.h)의 `find()`와 `get<T>()`는 현재 트리에서 ID를 찾습니다.
  `ExBasic::setId()`가 실패하면 `false`를 반환하고 이전 이름과 ID를 유지합니다.
  화면을 교체하거나 위젯을 파괴하면 기존 포인터를 다시 사용하지 않도록 주의해주세요.

### 팔레트와 C++ 위젯 연결

[위젯 갤러리](../../extkbldr/ui/widgets.xml)에서 화면에 배치할 수 있는 20종과 문서 루트 `Screen`을
확인하면 됩니다.
팔레트에서 `+ Screen`을 누르면 새 문서가 열립니다.
아래 위젯은 XML을 읽을 때와 C++ 코드를 생성할 때 같은 클래스를 사용합니다.

| XML 태그 | C++ 클래스 | 사용법 |
| --- | --- | --- |
| `<Image>` | [ExLabel](exbasic.h) | `src`로 이미지 리소스를 선택하고 `fit`으로 배치합니다. 이미지가 없으면 빈 이미지 표식을 표시합니다. |
| `<Label>` | [ExLabel](exbasic.h) | 이미지 위에 `text`를 표시합니다. `src`를 생략하면 텍스트만 표시합니다. |
| `<ListView>` | [ExXmlListView](exxmllistview.h) | `items`에 세로줄로 구분한 문자열을 지정합니다. `selected`는 0부터 시작하고 선택이 없으면 -1입니다. 사용자가 선택을 바꾸면 `onChange`로 행 번호가 전달됩니다. `view()`로 내부 리스트뷰에 접근합니다. |
| `<TextEditor>` | [ExTextEditor](extexteditor.h) | `wrap`으로 자동 줄바꿈을 설정합니다. `onChange` 핸들러에서 `text()`로 문서를 읽습니다. |
| `<Surface>` | [ExXmlSurface](exxmlsurface.h) | GUI에서 얻은 `producer()` 핸들을 작업 스레드에 복사합니다. 작업자가 프레임을 발행하고 GUI에서 처음으로 `present()`가 성공하면 `placeholder`가 사라집니다. |
| `<Dialog>` | [ExXmlDialog](exxmldialog.h) | `title`을 표시하고 자식 위젯을 담습니다. `open()`으로 모달 상태가 되면 부모 영역을 배경으로 덮습니다. `accept()`와 `reject()`로 닫으면 각각 1과 0이 `onChange`에 전달됩니다. |

갤러리의 대화상자를 모달로 표시하려면 [ExDoc](exdoc.h)에 화면을 읽은 뒤 다음 함수를 호출해주세요.
처음부터 숨기려면 XML에 `visible="false"`를 지정해주세요.
다른 화면 파일을 여는 프로젝트의 `<Dialog file="…">` 선언은 [ExProjectView](exprojectview.h)에서
처리합니다.

```cpp
#include <exbuilder.h>

bool openCameraDialog(ExDoc& doc) {
    auto* dialog = doc.get<ExXmlDialog>("sampleDialog");
    auto* apply = doc.get<ExXmlButton>("btnApply");
    if (!dialog || !apply) return false;
    apply->on(ExEvent::Click, [dialog](ExBasic&, int32) { dialog->accept(); });
    return dialog->open(apply);
}
```

### 윈도우와 이벤트 루프 실행

X11과 Windows에서 [ExHost::runGui()](../../docs/refdoc/ko/api/ExHost.md#rungui)를 사용하면
Main Watch는 공통 입출력을 처리하고 GUI 스레드는 윈도우를 열어 입력과 그리기를 처리합니다.
메인 스레드에서 `ExHost app(argc, argv)`로 초기화하고 Main Watch를 잠그지 않은 상태로
`ExHost::runGui()`를 호출해주세요.

콜백 안에서 `ExHost host;`로 호스트를 만들고 `open()`과 `run()`을 호출합니다.
GUI 스레드가 윈도우와 위젯을 정리하고 종료하면 메인 스레드에서 `app.finish(rc)`를 호출합니다.
[게임의 실행 경로](../../apptetris/src/main.cpp)와
[편집기의 명령 처리](../../extkbldr/src/main.cpp)에서 두 스레드의 역할을 확인하면 됩니다.

### 디스플레이 없이 PNG 저장

`ExApp`을 초기화한 프로그램에서 [ExHost](exhost.h)에 화면을 연결하면 윈도우를 표시하지 않고 이미지
파일을 만들 수 있습니다.
헤드리스 작업은 별도 GUI 스레드를 시작하지 않고 메인 스레드에서 처리할 수 있습니다.
`resizeHeadless()`는 크기가 달라진 경우에만 `onResize`에 연결한 수신자를 호출합니다.
`renderPng()`는 캔버스 메모리를 재사용해도 현재 화면 영역만 저장합니다.
두 함수는 헤드리스 `ExWindow`가 열려 있어야 사용할 수 있습니다.

```cpp
#include <exbuilder.h>

bool renderPreview(const ExModel& model, const std::string& output) {
    if (!model.ok()) return false;
    ExHost host;
    ExDoc doc;
    return host.open("preview", model.root->intProp("w", 0),
                     model.root->intProp("h", 0), ExHost::Headless)
        && doc.buildIsolated(model, host.window())
        && host.resizeHeadless(480, 272)
        && host.renderPng(output);
}
```

## 빌드와 검증

확장 위젯은 EXGL로 그리며 [글자 배치](../../docs/refdoc/ko/api/ExTextLayout.md#shape)에는
`libexux` 내부의 [ExHanShape](exhanshape.h)를 사용합니다.
[appdemo2](../../appdemo2/src/view/drawing.cpp)도 두 구성에서 같은 모듈을 사용합니다.
`CONF_CAIRO`는 앱이 Cairo를 사용할지 선택합니다.
`n`에서도 공용 위젯의 FreeType, HanShape와 ICU를 유지합니다.

| 빌드 환경 | ICU | FreeType |
| --- | --- | --- |
| Visual Studio 2022·2026 | 기본 Windows SDK 또는 [외부 ICU](../../appdemo2/README.md#windows에서-빌드하기) | 별도로 빌드한 x64 라이브러리 |
| Linux·i.MX8·MSYS2 | 대상 환경의 ICU 개발 패키지 | 대상 환경의 FreeType 개발 패키지 |

Visual Studio 2022·2026에서 `libexux`를 빌드하면 위젯 헤더를 각 솔루션의
`extk/include/exux/`에 복사합니다.
복사한 헤더를 사용하는 외부 프로젝트에서는 이 경로를 포함 디렉터리에 지정해주세요.

x86-64 Linux에서 X11용 앱을 `libexux`와 `libex2`에 동적으로 링크했다면
`libexux_x11_x64.so`와 `libex2_x11_x64.so`를 함께 배포해주세요.
[appdemo2](../../appdemo2/Makefile)는 실행 파일이 있는 디렉터리에서 두 파일을 찾습니다.
[빌더가 생성한 Makefile](../../extkbldr/src/projectgen.cpp)은 정적 라이브러리를
`libexux`, `libex2` 순으로 링크하고 `-lfreetype -licui18n -licuuc -licudata`를 포함합니다.
MSYS2 빌드는 [공통 설정](../../mkcore/extk-win32.mk)에서 `pkg-config`로 라이브러리 이름을 찾습니다.
변경한 공개 헤더와 일치하도록 앱과 두 라이브러리를 함께 다시 빌드해주세요.

`extk-1.2/`에서 다음 명령을 실행합니다.
[X11 데모 테스트](tests/ex.sh)에는 X 서버와 `appdemo/res`가 필요합니다.
라이브러리 테스트와 [fb0 터치 테스트](tests/appdemo2/touch.cpp)는 화면 장치 없이 호스트에서 실행할
수 있습니다.

```sh
make -j8 CONF_X11=y libexux
make -j8 -C libex2/exux test
make -j8 -C libex2/exux CONF_X11=y test
make -j8 -C appdemo2 test
make -j8 CONF_X11=y appdemo2
xvfb-run -a make -C appdemo2 CONF_X11=y test
```

- 기본 백엔드는 fb0입니다.
  `CONF_X11=y`로 X11을 선택합니다.
  i.MX8 교차 빌드는 별도 셸에서 [SDK 환경](../../appdemo2/README.md#빌드)을 적용한 뒤
  `make CONF_SDK=MX8 CONF_X11=n libexux`를 실행합니다.
  fb0용 라이브러리 이름에는 `_fb0_a64`가 붙습니다.
  기본 이미지 디코더에는 PNG와 JPEG 개발 패키지가 필요합니다.
- 기본 위젯만 쓰는 앱은 `<extk2.h>`와 libex2를 사용합니다.
  `extk-1.2/`에서 직접 컴파일하면 `-Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk`를 지정합니다.
  확장 위젯은 `-Ilibex2/exux`를 추가하고 `<exux2.h>`를 포함합니다.
  정적 링크 순서는 libexux, libex2, 시스템 라이브러리 순입니다.
- 기본 산출물은 `out/dbg/`에 둡니다.
  `make -C libex2/exux release`를 실행하거나 환경 변수·명령줄에 `RELEASE_BUILD=y`를 지정하면
  `out/rel/`을 사용합니다.
  두 구성에서 라이브러리 파일명이 같으므로 `OUTDIR`를 직접 지정할 때는 구성별로 경로를 구분합니다.
- `make libex2`와 `make libexux`는 각각 정적 라이브러리(`.a`)와 공유 라이브러리(`.so`)를
  모두 빌드합니다.
- `appdemo2`는 기본적으로 정적 링크하며 실행 파일은 `appdemo2_x11_x64_a.bin`처럼 `_a.bin`으로
  끝납니다.
  `LINK_LIBEX2_AR=n`으로 빌드한 `appdemo2_x11_x64.bin`은 두 공유 라이브러리를 실행 파일과 같은
  디렉터리에서 찾습니다.
- 타이머 예약에 레드블랙 트리를 도입하면서 `ExTimer`와 `ExWatch`의 메모리 배치가 바뀌었습니다.
  `ExWidget`과 `ExWindow` 등 공개 타입의 크기와 배치가 일치하도록 `libex2`, `libexux`와 앱을
  같은 헤더와 빌드 설정으로 다시 빌드해주세요.

## 버튼 그룹과 레이아웃

아래 코드는 `libexux`의 `ExButton` 두 개를 `ExButtonGroup`으로 묶습니다.
부모 초기화 직후 `initOptions()`를 한 번 호출하고, 부모의 `Ex_CbLayout`에서 `layoutOptions()`를
호출해주세요.

```cpp
#include <exux2.h>

struct Options : ExWidget {
    ExButton day, night;
    ExButtonGroup theme;

    void initOptions() {
        day.init(this, "day", "Day");
        night.init(this, "night", "Night");
        theme.addButton(&day, 0);
        theme.addButton(&night, 1);
        theme.setCheckedId(0);
    }

    void layoutOptions(ExRect bounds) {
        ExHBoxLayout row;
        row.setSpacing(8);
        row.addWidget(&day);
        row.addWidget(&night);
        row.apply(bounds);
    }
};
```

그룹과 레이아웃은 버튼의 소유권을 갖지 않습니다.
[`ExButtonGroup::addButton()`](exbuttongroup.cpp)은 [`ExButton::linkGroup()`](exbutton.h)으로
선택 이벤트를 연결합니다.
버튼이 이미 다른 그룹에 속해 있으면 `addButton()`은 `false`를 반환합니다.
기존 그룹이 소멸하면 다른 그룹에 등록할 수 있습니다.
선택이 없으면 `checkedId()`는 `-1`을 반환합니다.
`setExclusive(false)`로 다중 선택을 켰다면 `isChecked(id)`로 각 버튼의 상태를 조회해주세요.

`ExButton`은 [ExLabel](exbasic.h)의 이미지 표시 기능과 `setText()`, `getText()`를 상속합니다.
`setText()`는 `std::string_view`나 C 문자열을 받아 문구가 달라질 때만 복사합니다.
`nullptr`을 전달하면 문구를 지웁니다.
`getText()`는 위젯이 보관한 문자열의 상수 참조를 반환합니다.
기본 빌드에서 [ExRes::loadImage()](../../docs/refdoc/ko/api/ExRes.md#loadimage)로
`photo.gif`를 `photo`라는 ID에 등록하면 두 위젯 모두 첫 프레임을 정지 이미지로 표시합니다.
같은 ID에 Classic TIFF인 `photo.tif`를 등록하면 첫 페이지를 표시합니다.
두 위젯 모두 `setSrc("photo")`로 이미지 리소스를 지정하고 `setFit(ExFitContain)`으로
가로세로 비율을 유지하면서 영역에 맞춥니다.
이미지 위에 텍스트를 그리며 `setSrc("")`를 호출하면 텍스트만 표시합니다.
앱에서 모양을 바꾸려면 초기화한 뒤 `drawFunc`를 지정해주세요.
버튼의 `Ex_CbActivate` 리스너는 누름과 반복도 받으므로 실제 클릭을 처리할 때는
`info->type == Ex_CbActivate`와 `isEnabled()`를 확인해주세요.
[설정 화면](../../appdemo2/src/view/wgtsettings.cpp)에서 두 그룹과 그리드 배치를 함께 사용합니다.

## 이벤트와 수명

고정 풀에서 가져온 위젯은 파괴 전에
[`setReclaimer(owner, fn)`](../../docs/refdoc/ko/api/ExWidget.md#destroy)으로
반환 함수를 등록합니다.
`Ex_FreeMemory` 플래그가 있거나 이미 파괴 또는 수거 목록에 든 위젯은 등록에 실패합니다.
`destroy()`를 호출한 뒤에도 반환 함수가 실행될 때까지 소유자와 슬롯을 유지합니다.
이름, 이미지와 갱신 영역의 수명은
[GUI 저장소](../../../DESIGN.md#35-소유자가-제공하는-gui-저장소)를 참고합니다.

`ExWidget::link()`는 리스너 한 건을 가리키는 [ExLink](../excu/exlink.h)를 반환합니다.
아래 코드는 [기본 헤더](../extk/extk2.h)만 사용해 위젯의 활성화 횟수를 집계합니다.
초기화한 위젯과 수신자를 GUI 스레드에서 `countActivations()`로 연결해주세요.

```cpp
#include <extk2.h>

struct Counter : ExWidget {
    int activations = 0;

    uint32 onActivate(ExWidget* source, ExCbInfo* info) {
        if (info->type == Ex_CbActivate && !source->getFlags(Ex_Ghost | Ex_Blocked)) {
            ++activations;
        }
        return Ex_Continue;
    }
};

ExLink countActivations(ExWidget& source, Counter& counter) {
    return source.link(&counter, &Counter::onActivate, Ex_CbActivate);
}
```

- GUI 스레드에서 `unlink()`를 호출하면 연결을 끊습니다.
  핸들을 복사할 수 있으며 핸들을 버려도 연결은 유지됩니다.
  송신자나 수신자가 파괴되면 연결이 끊어집니다.
  기존 `addListener()`는 호출자가 수신자의 수명을 관리합니다.
- 위젯 트리를 해제할 때는 GUI 스레드에서 루트 위젯의 `destroy()`를 호출해주세요.
- `timer.initBound(nullptr, this, &Owner::onTimer)`는 위젯의 수명에 타이머를 연결합니다.
  일반 객체는 `ExLife` 멤버의 `weak()`가 반환하는 `ExWeakLife`를 명시적으로 넘겨주세요.
  [수명과 타이머 테스트](tests/connection.cpp)에서 두 방식의 사용 예를 확인할 수 있습니다.
- 같은 워치에서 만료 시각이 같은 타이머는 예약한 순서대로 실행합니다.
  같은 만료 시각으로 다시 예약하면 그 시각에 먼저 예약한 타이머 뒤로 이동합니다.
  반복 주기와 예약 순서는 [ExTimer::start()](../../docs/refdoc/ko/api/ExTimer.md#start)에서
  확인하면 됩니다.
- 다른 스레드에서 GUI로 보낼 때는 메시지를 완성한 뒤 `ExPostMessage(msg)`의 성공 여부를 검사합니다.
  수신자에 종속된 작업에는 GUI에서 미리 받은 토큰으로 `ExPostMessage(msg, token)`을 사용합니다.
  메시지의 포인터가 가리키는 데이터는 호출자가 관리합니다.
  연속 이동만 합쳐도 되는 입력은 `ExPostMessage(msg, true)`로 보냅니다.
- [윈도우 필터](../../appdemo2/src/view/wndmain.cpp)는 `ExDialog::active(window)`로 입력 범위를
  구합니다.
  `ExFocusScope::dispatchKey()`가 처리하지 않은 키는 팝업의 `onKeyDown()`이나 윈도우의 단축키
  처리기로 전달합니다.
  모달 위젯은 부모 전체를 덮도록 배치해주세요.
  `open()`의 완료 함수는 포커스 복원 뒤 실행됩니다.
  [`exec(watch, initialFocus)`](../../docs/refdoc/ko/api/ExDialog.md#exec)를 호출할 때는
  GUI 스레드가 잠근 `*exWatchDisp`를 전달해주세요.
  다른 워치를 전달하면 `exec()`는 팝업을 표시하지 않고 `false`를 반환합니다.
  `accept()`와 `reject()`는 모달 루프를 등록한 워치에 응답을 보냅니다.
  `exec()`는 승인 후 대화상자가 여전히 살아 있을 때만 `true`를 반환합니다.
- 리스트뷰에 넘기는 `ExListModel`이나 `setItems()`의 문자열 배열은 화면에 연결된 동안 유지합니다.
  행 수나 내용이 바뀌면 `refresh()`를 호출합니다.
  [사용자 리스트뷰](../../appdemo2/src/view/wgtuserlistpopup.cpp)는 편집 중인 데이터를
  모델로 직접 사용합니다.
- [출력 처리](../../appdemo2/src/lcdout.cpp)에서 `window.render(painted)`가 성공하면
  `painted`에 기록된 사각형만 복사합니다.
  [터치 입력](../../appdemo2/src/message.cpp)은 물리 좌표를 `toLogical()`로 변환합니다.
  캡처 PNG는 논리 좌표를 유지합니다.
