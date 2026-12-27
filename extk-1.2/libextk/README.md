# libex2와 libextk 사용법

[English](README.en.md)

[QNX 형식 API 레퍼런스](../docs/refdoc/ko/api/README.md) ·
[App 색인](../docs/refdoc/ko/app/README.md) · [작업 메모](workmemo.md) ·
[변경 이력](../docs/refdoc/libextk.md)

`libex2`는 위젯 트리를 관리하고 사용자 입력과 화면 갱신을 처리합니다.
`libextk`는 이 기능을 바탕으로 버튼, 리스트뷰, 대화상자 등 공용 위젯을 제공합니다.
콘솔 앱의 이벤트 처리와 통신은 [libec2 사용법](../libex2/CORE.md)에서 확인하면 됩니다.

`libex2`와 `libextk`는 모두 C++17을 사용합니다.
Linux에서 `make libex2`의 기본 렌더러는 EXGL이고 `make libextk`의 기본 렌더러는 Cairo입니다.
Qt와 QNX Photon에서 참고한 기능을 기존 이벤트 루프와 위젯 트리에 맞춰 구현했습니다.
두 프레임워크를 설치할 필요는 없습니다.

연결과 수명 관리, 포커스 탐색, 화면 좌표 변환, 스트림과 소켓 입출력은 [libex2](../libex2/)에
있습니다.
기본 위젯만 사용하는 앱에서는 [`<ex2.h>`](../libex2/ex2.h)를 포함하고 `libex2`를 링크합니다.
버튼, 버튼 그룹, 레이아웃 등 확장 기능은 [extk.h](extk.h)로, XML 화면과 코드 생성은
[etbuilder.h](etbuilder.h)로 불러옵니다.

기본 API는 `ExLink`처럼 `Ex`를, 툴킷 API는 `EtButton`처럼 `Et`를 클래스 이름 앞에 붙입니다.
파일명과 독립 함수에는 각각 `ex`와 `et`를 사용합니다.
두 라이브러리의 헤더와 빌더가 생성한 헤더는 `__파일명_h__` 형식의 인클루드 가드를 사용합니다.
예를 들어 `exlink.h`의 가드는 `__exlink_h__`입니다.
[회귀 테스트](CHANGELOG.md#회귀-테스트)에서 기능별 동작과 테스트 코드를 확인할 수 있습니다.

| 빌드 대상 | 공개 API | 용도 |
| --- | --- | --- |
| [libex2](../libex2/ex2.h) | [ExLink, ExLife, ExWeakLife, ExGate](../libex2/exlink.h), [ExTimer](../libex2/extimer.h) | 콜백 해제와 수신자 수명에 맞춘 타이머 중단 |
| libex2 | [ExPostMessage](../libex2/exmessage.h) | 메시지 복사, 수신자 소멸 시 폐기, 선택적 포인터 이동 병합 |
| libex2 | [ExFocusScope](../libex2/exfocus.h) | 포커스 순회, 키 이벤트 전달과 활성화 |
| libex2 | [ExScreenTransform](../libex2/exscreen.h), [ExWindow](../libex2/exwindow.h) | 좌표 변환과 변경 영역별 출력 |
| libex2 | [ExStream, ExIoFifo](../libex2/exstream.h), [ExSerial](../libex2/exserial.h), [ExSocket, ExServer, ExDatagram](../libex2/exsocket.h) | 파이프·직렬 포트·소켓의 비차단 입출력, 버퍼 한도와 대기 시간 |
| [libextk](extk.h) | [EtButton](etbutton.h) | 텍스트 버튼과 상태 표시 |
| libextk | [EtButtonGroup](etbuttongroup.h) | 단일·다중 선택과 변경 알림 |
| libextk | [EtHBoxLayout, EtVBoxLayout, EtGridLayout, EtStackLayout](etlayout.h) | 여백, 간격, 최소 크기와 가중치에 따른 배치 |
| libextk | [EtDialog](etdialog.h) | 비동기 또는 동기 팝업, 중첩 실행과 포커스 복원 |
| libextk | [EtListModel, EtListView](etlistview.h) | 가시 행 재사용, 선택, 키보드와 터치 스크롤 |
| libextk | [EtRegistry, EtRes, EtTheme](etcore.h) | 위젯 클래스 등록, 폰트·이미지 관리, 테마 설정 |
| libextk | [EtWidget, EtLabel, EtSlider, EtXmlButton 등](etwidget.h) | C++와 XML에서 함께 쓰는 표준 위젯 |
| libex2 | [exiconv.h](../libex2/exiconv.h) | UTF-8 검사와 유니코드 변환 |
| libextk | [EtTextInput](ettextinput.h) · [EtHangulInput](ethangulinput.h) | 운영체제 입력기와 내장 두벌식·천지인 자판 |
| libextk | [EtTextField](ettextfield.h) · [EtTextLayout](ettextlayout.h) | 한 줄 UTF-8 편집, 글자 경계, 글리프 배치와 위치 계산 |
| libextk | [EtSurface](etsurface.h) | 작업자가 완성한 최신 ARGB32 프레임 표시 |

## C++에서 공용 위젯 사용

기본 Cairo 구성의 `<extk.h>`는 [etcore.h](etcore.h)와 [etwidget.h](etwidget.h)를 포함합니다.
XML 문서 없이도 기존 `ExWidget` 아래에 위젯을 만들 수 있습니다.

```cpp
#include <extk.h>

EtLabel* addTitle(ExWidget* parent) {
    auto* title = EtLabel::create(parent);
    title->setGeometry(12, 12, 140, 28);
    title->setText("설정");
    return title;
}
```

위젯의 `create(parent)`는 부모가 파괴될 때 함께 해제되는 객체를 만듭니다.
`ExFocusScope`로 입력을 전달하면 비활성·숨김 상태인 상위 컨테이너의 자식도 탐색에서 제외합니다.
`EtListView`와 `EtListBox`는 선택 이동과 가시 영역 계산을 공유합니다.
`EtListView`는 외부 모델을 참조하고, `EtListBox`는 XML의 `items` 문자열에서 읽은 항목을 보관합니다.

## 한글 입력과 편집

공용 문자열과 경로는 UTF-8로 전달해주세요.
[EtHost](../docs/refdoc/ko/api/EtHost.md)는 XIM과 Windows IME를 윈도우에 연결합니다.
직접 만든 편집기에서는 [EtTextInputTarget](../docs/refdoc/ko/api/EtTextInput.md#ettextinputtarget)을
구현하고 윈도우 기준 커서 사각형을 반환해주세요.
조합 중인 글자는 별도로 그리며 확정 시 선택 영역을 한 번 교체합니다.
[EtTextField::commit()](../docs/refdoc/ko/api/EtTextField.md#commit)은 필드 값의 검증과 확정을
담당합니다.

[내장 자판 예제](../docs/refdoc/ko/api/EtHangulInput.md#examples)는 OS 입력기가 없는 fb0에서도
사용할 수 있습니다.
[글자 배치 예제](../docs/refdoc/ko/api/EtTextLayout.md#examples)에서 너비 측정과 커서 이동에 같은
글자 경계를 사용하는 방법을 확인하면 됩니다.

## 버튼과 리스트뷰의 렌더러 선택

기본 Cairo 구성은 버튼마다 한 문구, 리스트뷰마다 화면에 표시하는 행 수만큼
[글리프 배치](etlabel_p.h)를 보관합니다.
문구나 글꼴 설정이 달라지면 다시 배치합니다.
UTF-8로 256바이트가 넘는 문구는 표시할 때마다 다시 배치합니다.

고정 문구를 표시하는 제품에서는 [EXGL 구성](extk.h)으로 `EtButton`, `EtButtonGroup`,
`EtLayout` 계열과 `EtListView`를 사용할 수 있습니다.
입력, XML, 표면과 대화상자를 쓰는 앱은 기본 구성을 유지합니다.
Linux에서 `extk-1.2/`를 기준으로 다음 명령을 실행합니다.

```sh
make -C libextk RENDERER=exgl CONF_X11=n all test
out/dbg/libextk_fb0_x64_exgl/tools/exgl_bake --widgets appdemo/res out/dbg/menu.fonts "설정 목록"
```

`RENDERER=both`를 지정하면 같은 출력 경로에 Cairo와 EXGL을 각각 빌드합니다.
호스트의 팩 생성 도구는 FreeType을 사용합니다.
`--widgets`는 일반 14·15px와 굵은 16px 글리프를 담은 `XGT1` 팩을 만듭니다.
ASCII 외에 화면에서 사용할 문구를 UTF-8로 전달합니다.
등록하지 않은 문자는 `?`로 표시하며 글자 조합과 복잡한 문자 배치는 지원하지 않습니다.

앱과 `libex2`, `libextk`의 렌더러, RTTI, 예외, 이미지 설정을 맞춥니다.
EXGL 앱은 `EX_RENDER_EXGL`을 정의하고 [extk.h](extk.h)를 포함합니다.
메인 루프 전에 `exglLoadFonts("out/dbg/menu.fonts")`의 성공 여부를 확인하고
모든 그리기를 마친 뒤에 `exglFreeFonts()`를 호출합니다.
위젯 생성, 문구 변경과 모델의 자원 준비도 반복 그리기와 분리합니다.
[위젯 시험](tests/exgl/widgets.cpp)에서 초기화와 종료 순서를 확인하면 됩니다.

Linux 정적 링크 순서는 `libextk_fb0_x64_exgl.a`, `libex2_fb0_x64_exgl.a`,
시스템 라이브러리 순입니다.
Visual Studio 2022·2026 솔루션에서는 `libextk_exgl`과 `libex2_exgl`을 함께 선택합니다.
두 구성은 위젯의 메모리 배치가 다르므로 사용하는 앱까지 함께 다시 빌드합니다.

## 작업 스레드의 영상 표시

[EtSurface](../docs/refdoc/ko/api/EtSurface.md#examples)를 부모 위젯에 붙이고 GUI 스레드에서
`producer()`를 호출합니다.
작업 스레드는 핸들 사본으로 `publish()`를 호출해 ARGB32 이미지 전체를 채웁니다.
GUI 타이머에서 `present()`를 호출하면 가장 최근에 완성된 프레임을 채택하고 위젯 갱신을 요청합니다.
중간 프레임을 생략할 수 있는 영상이나 지도 미리보기에 적합합니다.
각 입력을 모두 처리해야 하는 이벤트에는 [메시지 큐](../docs/refdoc/ko/api/Global.md#expostmessage)를
사용합니다.

기본 출력은 Cairo입니다.
EGL과 OpenGL ES 3 개발 환경이 있으면 별도의 96×64 오프스크린 합성 시험을 실행할 수 있습니다.
호스트의 기본 EGL 플랫폼은 `surfaceless`이며 환경 변수 `EGL_PLATFORM`으로 바꿀 수 있습니다.

```sh
make -C libextk CONF_X11=y test-gles
```

MX8 SDK 셸에서는 `make -C libextk CONF_SDK=MX8 CONF_X11=n gles-probe`로 시험 바이너리만 만듭니다.
실제 윈도우에 표시하거나 보드의 하드웨어 레이어를 설정하지 않습니다.

## XML 화면 빌더

[extkbldr 사용법](../extkbldr/README.md) · [XML 위젯과 속성](../extkbldr/WIDGETS.md) ·
[설정 프로젝트](../extkbldr/ui/settings-project/settings-demo.xml)

`extk-1.2/`에서 `make -j4 extkbldr`로 X11 편집기를 빌드합니다.
x86-64에서는 `out/dbg/extkbldr_x11_x64_a.bin edit extkbldr/ui/widgets.xml`로 갤러리를 엽니다.
기본 장치 빌드에 편집기 실행 파일은 포함하지 않습니다.

- [etbuilder.h](etbuilder.h)는 [extk.h](extk.h)를 포함하고 XML 문서, 화면 프로젝트, 코드 생성,
  윈도우 호스트를 제공합니다.
- 경로·파일·프로세스 함수는 `libextk/` 최상위의 [etplat.h](etplat.h)를 직접 포함하거나
  `<etbuilder.h>`를 거쳐 사용합니다.
- [입력과 포커스](../extkbldr/README.md#입력과-포커스)는 `ExFocusScope`를 사용합니다.
  `EtDialog`는 프로젝트 대화상자를 닫을 때 이전 포커스를 복원합니다.
- XML의 `<Button>`은 `EtXmlButton`으로 생성합니다.
  C++에서는 `EtButton`도 함께 쓸 수 있습니다.
- XML 런타임 소스는 `libextk/` 최상위에서 공용 위젯과 함께 빌드합니다.
  [편집기 소스](../extkbldr/src), [예제](../extkbldr/ui)와 [회귀 시험](../extkbldr/test)은
  `extkbldr/`에 있습니다.
- 한 프로세스에서 여러 화면을 함께 유지하려면 `EtDoc::buildIsolated()`를 사용합니다.
  기본 `load()`와 `build()`는 공유 리소스를 초기화합니다.

### 팔레트와 C++ 위젯 연결

[위젯 갤러리](../extkbldr/ui/widgets.xml)에서 화면에 배치할 수 있는 19종과 문서 루트 `Screen`을
확인하면 됩니다.
팔레트에서 `+ Screen`을 누르면 새 문서가 열립니다.
아래 위젯은 XML을 읽을 때와 C++ 코드를 생성할 때 같은 클래스를 사용합니다.

| XML 태그 | C++ 클래스 | 사용법 |
| --- | --- | --- |
| `<ListView>` | [EtXmlListView](etxmllistview.h) | `items`에 세로줄로 구분한 문자열을 지정합니다. `selected`는 0부터 시작하고 선택이 없으면 -1입니다. 사용자가 선택을 바꾸면 `onChange`로 행 번호가 전달됩니다. `view()`로 내부 리스트뷰에 접근합니다. |
| `<Surface>` | [EtXmlSurface](etxmlsurface.h) | GUI에서 얻은 `producer()` 핸들을 작업 스레드에 복사합니다. 작업자가 프레임을 발행하고 GUI에서 처음으로 `present()`가 성공하면 `placeholder`가 사라집니다. |
| `<Dialog>` | [EtXmlDialog](etxmldialog.h) | `title`을 표시하고 자식 위젯을 담습니다. `open()`으로 모달 상태가 되면 부모 영역을 배경으로 덮습니다. `accept()`와 `reject()`로 닫으면 각각 1과 0이 `onChange`에 전달됩니다. |

갤러리의 대화상자를 모달로 표시하려면 [EtDoc](etdoc.h)에 화면을 읽은 뒤 다음 함수를 호출해주세요.
처음부터 숨기려면 XML에 `visible="false"`를 지정해주세요.
다른 화면 파일을 여는 프로젝트의 `<Dialog file="…">` 선언은 [EtProjectView](etprojectview.h)에서
처리합니다.

```cpp
#include <etbuilder.h>

bool openCameraDialog(EtDoc& doc) {
    auto* dialog = doc.get<EtXmlDialog>("sampleDialog");
    auto* apply = doc.get<EtXmlButton>("btnApply");
    if (!dialog || !apply) return false;
    apply->on(EtEvent::Click, [dialog](EtWidget&, int32) { dialog->accept(); });
    return dialog->open(apply);
}
```

### 윈도우와 이벤트 루프 실행

X11과 Windows에서 [EtHost::runGui()](../docs/refdoc/ko/api/EtHost.md#rungui)를 사용하면
Main Watch는 공통 입출력을 처리하고 GUI 스레드는 윈도우를 열어 입력과 그리기를 처리합니다.
메인 스레드에서 `EtHost app(argc, argv)`로 초기화하고 Main Watch를 잠그지 않은 상태로
`EtHost::runGui()`를 호출해주세요.

콜백 안에서 `EtHost host;`로 호스트를 만들고 `open()`과 `run()`을 호출합니다.
GUI 스레드가 윈도우와 위젯을 정리하고 종료하면 메인 스레드에서 `app.finish(rc)`를 호출합니다.
[게임의 실행 경로](../apptetris/src/main.cpp)와
[편집기의 명령 처리](../extkbldr/src/main.cpp)에서 두 스레드의 역할을 확인하면 됩니다.

### 디스플레이 없이 PNG 저장

`ExApp`을 초기화한 프로그램에서 [EtHost](ethost.h)에 화면을 연결하면 윈도우를 표시하지 않고 이미지
파일을 만들 수 있습니다.
헤드리스 작업은 별도 GUI 스레드를 시작하지 않고 메인 스레드에서 처리할 수 있습니다.
`resizeHeadless()`는 크기가 달라진 경우에만 `onResize`에 연결한 수신자를 호출합니다.
`renderPng()`는 캔버스 메모리를 재사용해도 현재 화면 영역만 저장합니다.
두 함수는 헤드리스 `ExWindow`가 열려 있어야 사용할 수 있습니다.

```cpp
#include <etbuilder.h>

bool renderPreview(const EtModel& model, const std::string& output) {
    if (!model.ok()) return false;
    EtHost host;
    EtDoc doc;
    return host.open("preview", model.root->intProp("w", 0),
                     model.root->intProp("h", 0), EtHost::Headless)
        && doc.buildIsolated(model, host.window())
        && host.resizeHeadless(480, 272)
        && host.renderPng(output);
}
```

## 빌드와 검증

[글자 배치](../docs/refdoc/ko/api/EtTextLayout.md#shape)에 사용할 라이브러리는 빌드 환경에 따라
선택합니다.
모든 구성에서 ICU로 글자 경계를 구하고 NFC 정규화를 처리합니다.

| 빌드 환경 | FreeType 글꼴 배치 | 준비할 항목 |
| --- | --- | --- |
| Visual Studio 2022·2026 기본 구성 | Cairo | Windows 10 버전 1903 이상과 Windows SDK의 `icu.h`, `icu.lib` |
| Visual Studio에서 `/p:ExtkUseHarfBuzz=true` 지정 | HarfBuzz | FreeType을 지원하는 HarfBuzz와 ICU의 [x64 설치 경로](../appdemo2/README.md#windows에서-빌드하기)를 지정해주세요. |
| Linux·i.MX8·MSYS2 MINGW64 | HarfBuzz | 대상 환경의 ICU와 HarfBuzz 개발 패키지가 필요합니다. |

Linux에서 이전 빌더가 생성한 사용자 Makefile을 유지하는 경우 링크 목록의 `-lfontconfig` 뒤에
`-lharfbuzz -licui18n -licuuc -licudata`를 추가해주세요.
[새 생성 규칙](../extkbldr/src/projectgen.cpp)은 이 항목을 포함합니다.
MSYS2 빌드는 [공통 설정](../mkcore/extk-win32.mk)에서 `pkg-config`로 라이브러리 이름을 찾습니다.
변경한 공개 헤더와 일치하도록 앱과 두 라이브러리를 함께 다시 빌드해주세요.

`extk-1.2/`에서 다음 명령을 실행합니다.
[X11 데모 테스트](tests/et.sh)에는 X 서버와 `appdemo/res`가 필요합니다.
라이브러리 테스트와 [fb0 터치 테스트](tests/appdemo2/touch.cpp)는 화면 장치 없이 호스트에서 실행할
수 있습니다.

```sh
make -j8 CONF_X11=y libextk
make -j8 -C libextk test
make -j8 -C libextk CONF_X11=y test
make -j8 -C appdemo2 test
make -j8 CONF_X11=y appdemo2
xvfb-run -a make -C appdemo2 CONF_X11=y test
```

- 기본 백엔드는 fb0입니다.
  `CONF_X11=y`로 X11을 선택합니다.
  i.MX8 교차 빌드는 별도 셸에서 [SDK 환경](../appdemo2/README.md#빌드)을 적용한 뒤
  `make CONF_SDK=MX8 CONF_X11=n libextk`를 실행합니다.
  fb0용 라이브러리 이름에는 `_fb0_a64`가 붙습니다.
  기존 libex2의 JPEG와 GTK3 등 개발 패키지도 SDK에 필요합니다.
- 기본 위젯만 쓰는 앱은 `<ex2.h>`와 libex2를 사용합니다.
  확장을 쓰려면 두 경로를 헤더 검색 경로에 추가하고 `<extk.h>`를 포함합니다.
  정적 링크 순서는 libextk, libex2, 시스템 라이브러리 순입니다.
- 기본 산출물은 `out/dbg/`에 둡니다.
  `make -C libextk release` 또는 환경 변수·명령줄의 `RELEASE_BUILD=y`는 `out/rel/`을 사용합니다.
  두 구성에서 라이브러리 파일명이 같으므로 `OUTDIR`를 직접 지정할 때는 구성별로 경로를 구분합니다.
- `libex2`와 `libextk`의 `all`은 정적 라이브러리(`.a`)와 공유 라이브러리(`.so`)를 모두 빌드합니다.
- `appdemo2`는 기본적으로 정적 링크하며 실행 파일은 `appdemo2_x11_x64_a.bin`처럼 `_a.bin`으로
  끝납니다.
  `LINK_LIBEX2_AR=n`으로 빌드한 `appdemo2_x11_x64.bin`은 두 공유 라이브러리를 실행 파일과 같은
  디렉터리에서 찾습니다.
- 타이머 예약에 레드블랙 트리를 도입하면서 `ExTimer`와 `ExWatch`의 메모리 배치가 바뀌었습니다.
  `ExWidget`과 `ExWindow` 등 공개 타입의 크기와 배치가 일치하도록 `libex2`, `libextk`와 앱을
  같은 헤더와 빌드 설정으로 다시 빌드해주세요.

## 버튼 그룹과 레이아웃

아래 코드는 `libextk`의 `EtButton` 두 개를 `EtButtonGroup`으로 묶습니다.
부모 초기화 직후 `initOptions()`를 한 번 호출하고, 부모의 `Ex_CbLayout`에서 `layoutOptions()`를
호출해주세요.

```cpp
#include <extk.h>

struct Options : ExWidget {
    EtButton day, night;
    EtButtonGroup theme;

    void initOptions() {
        day.init(this, "day", "Day");
        night.init(this, "night", "Night");
        theme.addButton(&day, 0);
        theme.addButton(&night, 1);
        theme.setCheckedId(0);
    }

    void layoutOptions(ExRect bounds) {
        EtHBoxLayout row;
        row.setSpacing(8);
        row.addWidget(&day);
        row.addWidget(&night);
        row.apply(bounds);
    }
};
```

그룹과 레이아웃은 버튼의 소유권을 갖지 않습니다.
[`EtButtonGroup::addButton()`](etbuttongroup.cpp)은 [`EtButton::linkGroup()`](etbutton.h)으로
선택 이벤트를 연결합니다.
버튼이 이미 다른 그룹에 속해 있으면 `addButton()`은 `false`를 반환합니다.
기존 그룹이 소멸하면 다른 그룹에 등록할 수 있습니다.
선택이 없으면 `checkedId()`는 `-1`을 반환합니다.
`setExclusive(false)`로 다중 선택을 켰다면 `isChecked(id)`로 각 버튼의 상태를 조회해주세요.

`EtButton`은 레이블을 복사합니다.
앱에서 모양을 바꾸려면 초기화한 뒤 `drawFunc`를 지정해주세요.
버튼의 `Ex_CbActivate` 리스너는 누름과 반복도 받으므로 실제 클릭을 처리할 때는
`info->type == Ex_CbActivate`와 `isEnabled()`를 확인해주세요.
[설정 화면](../appdemo2/src/view/wgtsettings.cpp)에서 두 그룹과 그리드 배치를 함께 사용합니다.

## 이벤트와 수명

`ExWidget::link()`는 리스너 한 건을 가리키는 [ExLink](../libex2/exlink.h)를 반환합니다.
아래 코드는 [기본 헤더](../libex2/ex2.h)만 사용해 위젯의 활성화 횟수를 집계합니다.
초기화한 위젯과 수신자를 GUI 스레드에서 `countActivations()`로 연결해주세요.

```cpp
#include <ex2.h>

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
  반복 주기와 예약 순서는 [ExTimer::start()](../docs/refdoc/ko/api/ExTimer.md#start)에서
  확인하면 됩니다.
- 다른 스레드에서 GUI로 보낼 때는 메시지를 완성한 뒤 `ExPostMessage(msg)`의 성공 여부를 검사합니다.
  수신자에 종속된 작업에는 GUI에서 미리 받은 토큰으로 `ExPostMessage(msg, token)`을 사용합니다.
  메시지의 포인터가 가리키는 데이터는 호출자가 관리합니다.
  연속 이동만 합쳐도 되는 입력은 `ExPostMessage(msg, true)`로 보냅니다.
- [윈도우 필터](../appdemo2/src/view/wndmain.cpp)는 `EtDialog::active(window)`로 입력 범위를
  구합니다.
  `ExFocusScope::dispatchKey()`가 처리하지 않은 키는 팝업의 `onKeyDown()`이나 윈도우의 단축키
  처리기로 전달합니다.
  모달 위젯은 부모 전체를 덮도록 배치해주세요.
  `open()`의 완료 함수는 포커스 복원 뒤 실행됩니다.
  [`exec(watch, initialFocus)`](../docs/refdoc/ko/api/EtDialog.md#exec)에 GUI 스레드가 잠근
  `*exWatchDisp`를 전달합니다.
  다른 워치를 전달하면 팝업을 표시하지 않고 `false`를 반환합니다.
  `accept()`와 `reject()`는 등록할 때 받은 워치에 응답합니다.
  중첩 루프가 끝나면 `exec()`가 승인 여부를 반환합니다.
- 목록에 넘기는 `EtListModel`이나 `setItems()`의 문자열 배열은 화면에 연결된 동안 유지합니다.
  행 수나 내용이 바뀌면 `refresh()`를 호출합니다.
  [사용자 목록](../appdemo2/src/view/wgtuserlistpopup.cpp)은 편집 중인 데이터를 모델로 직접
  제공합니다.
- [출력 처리](../appdemo2/src/lcdout.cpp)는 `window.render(painted)`로 실제 갱신 영역을 받고 각
  사각형만 복사합니다.
  [터치 입력](../appdemo2/src/message.cpp)은 물리 좌표를 `toLogical()`로 변환합니다.
  캡처 PNG는 논리 좌표를 유지합니다.
