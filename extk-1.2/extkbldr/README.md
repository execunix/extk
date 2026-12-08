# extkbldr: extk UI 빌더

위젯 팔레트에서 GUI 요소를 골라 화면에 배치하고, 속성을 편집하고, 콜백을 연결한 뒤
C++ 코드를 생성하는 GUI 앱 빌더입니다. 같은 문서(XML)를 명령줄에서 검증하고 렌더링하고 코드로 만들 수도 있습니다.
위젯과 프로퍼티 리플렉션은 `libexui` 라이브러리에 있습니다.

![extkbldr GUI 빌더](doc/editor.png)

```
extkbldr [ui.xml] ──▶ GUI 빌더: 팔레트 → 배치 → 속성/콜백 편집 → 저장 → 코드 생성
ui/demo.xml ──check──▶ 오류/경고 (파일:줄)
            ──preview─▶ X11 창, 저장하면 자동 재로드
            ──render──▶ PNG (헤드리스, CI용)
            ──gen─────▶ demo_ui.h/.cpp (생성) + demo.h/.cpp (사용자 코드)
앱 실행 중 ──ExUiDoc::load()──▶ 재컴파일 없이 XML을 직접 로드
```

## 빌드

```sh
cd extk-1.2
make CONF_X11=y -j$(nproc)          # GUI 빌더와 preview 포함 (호스트 X11)
make -j$(nproc)                     # 프레임버퍼 빌드: GUI 빌더와 preview 제외, 나머지 명령은 동일
make -C extkbldr CONF_X11=y test  # 회귀 테스트
```

산출물은 `out/extkbldr_x11_x64.bin`, `out/libexui_x11_x64.a`입니다.

### Windows (Visual Studio)

`build-vs2026/extk-1.2-vs2026.sln`을 열고 `extkbldr` 프로젝트를 빌드합니다(x64 Debug/Release).
`libexui`(정적 라이브러리)와 `extkbldr`(콘솔 앱) 프로젝트가 솔루션에 들어 있고, libex2·cairo 등 기존 라이브러리 프로젝트에 의존합니다.

```bat
build-vs2026\extkbldr\x64\Debug\extkbldr.exe extkbldr\ui\demo.xml
```

- 같은 소스를 조건 컴파일합니다. 플랫폼별 파일은 아래 표와 같고, 해당하지 않는 플랫폼에서는 빈 파일로 컴파일되므로 Makefile과 프로젝트 모두 전체 파일을 그대로 나열합니다.
- 컴파일 옵션: `/utf-8`(소스의 한글 문자열), C++17, `WIN32` 정의.
- Windows에서 GUI 빌더, check, render, gen, classes를 쓸 수 있습니다. `preview`는 X11 전용이므로 빌더의 테스트 모드를 쓰세요.
- 코드 생성은 `.mk`를 만들지 않습니다. 생성된 `<이름>_ui.cpp`, `<이름>.cpp`, `<이름>_main.cpp`를 Visual Studio 프로젝트에 추가하고 `libexui.lib`, `libex2.lib` 및 cairo 관련 라이브러리를 링크합니다(`extkbldr.vcxproj` 참고).

| 기능 | Linux (X11) | Linux (프레임버퍼) | Windows |
|---|---|---|---|
| 창, 입력 (`ExUiHost`) | `exuihost_x11.cpp` (XIM 한글 입력) | `exuihost_none.cpp` (Headless만) | `exuihost_w32.cpp` (IME 한글 입력, WM_CHAR) |
| 파일/경로/프로세스 (`exuiplat.h`) | `exuiplat_posix.cpp` | `exuiplat_posix.cpp` | `exuiplat_w32.cpp` |
| 파일 대화상자 (`filedlg.h`) | `filedlg_posix.cpp` (zenity/kdialog) | 없음(경로 입력란) | `filedlg_w32.cpp` (공용 파일 대화상자) |
| preview | `preview.cpp` | 안내 메시지 | 안내 메시지 |

## GUI 빌더

```sh
out/extkbldr_x11_x64.bin                        # 새 문서 (현재 디렉터리의 untitled.xml)
out/extkbldr_x11_x64.bin extkbldr/ui/demo.xml   # 기존 문서 열기 (없는 경로면 그 이름으로 새 문서)
```

창 구성:

| 영역 | 역할 |
|---|---|
| 도구 모음 | 새 문서, 열기, 저장, 다른 이름(으로 저장), 실행 취소/다시 실행, 복제, 삭제, 앞으로/뒤로(겹침 순서), 코드 생성, 테스트. 지금 할 수 없는 동작의 버튼은 흐리게 표시됩니다(예: 화면 선택 중 복제/삭제). 오른쪽 입력란은 현재 문서의 파일 경로입니다 |
| 위젯 팔레트 | 배치할 위젯 종류를 고릅니다(다시 누르면 해제) |
| 위젯 트리 | 문서의 위젯 계층입니다. 누르면 그 위젯이 선택됩니다 |
| 캔버스 | 실제 화면이 그대로 그려집니다. 모든 위젯에 옅은 테두리가 표시되고, 선택한 위젯에는 크기 조절 핸들 8개가 붙습니다 |
| 속성 탭 | 선택한 위젯의 모든 프로퍼티. 정수/문자열/색은 입력란, bool은 스위치, enum과 폰트/이미지 리소스는 드롭다운입니다. 문서에 직접 지정한 값은 이름이 파란색이고 × 로 기본값으로 되돌립니다 |
| 콜백 탭 | 위젯이 지원하는 이벤트(onClick 등)에 핸들러 이름을 적습니다. + 를 누르면 `btnOkClicked`처럼 이름을 제안해 넣습니다. 문서의 콜백 함수 목록과 코드 생성 버튼도 여기 있습니다 |
| 상태 줄 | 결과와 오류, 드래그 중 좌표/크기, 테스트 모드의 이벤트 로그 |

조작:

| 입력 | 동작 |
|---|---|
| 팔레트 선택 후 캔버스 드래그 | 그 크기로 배치합니다. 클릭만 하면 기본 크기로 배치합니다. 누른 지점의 가장 안쪽 컨테이너(Panel/Screen)에 들어갑니다 |
| 위젯 클릭 / 드래그 | 선택 / 이동 (4px 격자) |
| 핸들 드래그 | 크기 조절 |
| 방향키 (Shift: 10px) | 선택한 위젯 이동 |
| `Delete` | 삭제 |
| `PageUp` / `PageDown` | 앞으로 / 뒤로 |
| `Esc` | 배치 취소, 또는 부모 위젯 선택 |
| `Tab`, `↑` `↓` | 속성 입력란 사이 이동 (입력 중 `Enter` 적용, `Esc` 취소) |
| `Ctrl+Z` / `Ctrl+Y` | 실행 취소 / 다시 실행 |
| `Ctrl+S` / `Ctrl+Shift+S` | 저장 / 다른 이름으로 저장 |
| `Ctrl+O` / `Ctrl+N` | 열기 / 새 문서 |
| `Ctrl+D` | 복제 |
| `Ctrl+G` | 코드 생성 |
| `Ctrl+T` | 테스트 모드 전환 |
| 마우스 휠 | 속성 패널, 위젯 트리 스크롤 |

- **입력 검증:** 잘못된 값(정수 범위, 색 형식, 예약어 id, 중복 id, 지원하지 않는 이벤트)은 적용되지 않고 상태 줄에 이유가 표시됩니다. 문서는 항상 유효한 상태로 유지됩니다.
- **한글 입력:** 입력기(XIM, 예: ibus/fcitx의 XIM 모드)가 실행 중이면 조합된 한글이 입력됩니다.
- **테스트 모드:** 캔버스의 위젯이 실제로 동작합니다. 이벤트가 발생하면 `[테스트] btnOk.onClick value=0 → btnOkClicked()`처럼 상태 줄에 표시됩니다. 편집으로 돌아가면 문서 상태로 복원됩니다.
- **파일 열기/저장:** zenity(없으면 kdialog)가 있으면 파일 대화상자로 고릅니다. 대화상자가 열려 있는 동안에도 빌더 창은 계속 그려집니다. 둘 다 없으면 위쪽 경로 입력란에 경로를 적고 열기/저장을 누릅니다.
- **새 문서:** `untitled.xml`(이미 있으면 `untitled2.xml` …)이라는 이름으로 시작합니다. 처음 저장할 때 파일 대화상자에서 이름을 정하고, 대화상자가 없으면 그 이름 그대로 저장합니다. 저장하지 않은 문서에서 코드 생성을 누르면 먼저 이름을 정한 뒤 이어서 코드를 생성합니다.
- **저장되지 않은 변경:** 제목 표시줄에 `*`가 붙습니다. 새 문서/열기/창 닫기는 한 번 더 눌러야 변경 사항을 버립니다.
- **저장 형식:** 문서의 XML을 그대로 다시 씁니다. 속성 순서는 정리되고, XML 주석은 저장하면 사라집니다.

### 코드 생성

코드 생성을 누르면(저장하지 않았으면 먼저 저장) 문서와 같은 디렉터리에 아래 파일이 생깁니다.

| 파일 | 내용 | 다시 생성하면 |
|---|---|---|
| `<이름>_ui.h/.cpp` | 위젯 멤버, `build()`, 빈 가상 핸들러 | 항상 덮어씀 |
| `<이름>.h/.cpp` | 핸들러 override (사용자 코드) | 덮어쓰지 않음. 그 사이 새로 추가한 콜백만 선언과 빈 함수로 덧붙임 |
| `<이름>_main.cpp` | `main()`: `ExUiHost` 창을 열고 UI를 만든 뒤 실행 | 없을 때만 생성 |
| `<이름>.mk` | 빌드 파일 | 없을 때만 생성 |

```sh
cd ui && make -f main.mk && ./main    # ui/main.xml에서 생성한 앱을 빌드하고 실행
```

콜백 함수 본문은 `<이름>.cpp`에 작성합니다. 빌더에서 콜백을 추가하고 다시 코드를 생성해도 작성한 코드는 유지됩니다.

## 명령

| 명령 | 설명 |
|---|---|
| `extkbldr [edit] [ui.xml]` | GUI 빌더를 엽니다(X11 빌드). `--snapshot out.png [--select id] [--tab props\|callbacks] [--arm Widget]`을 주면 디스플레이 없이 빌더 화면을 PNG로 저장합니다 |
| `extkbldr check ui.xml` | 문서를 검증하고 `파일:줄: error/warning:` 형식으로 출력합니다. 오류가 있으면 종료 코드 1 |
| `extkbldr preview ui.xml [--outline]` | 미리보기 창을 엽니다. 파일을 저장하면 0.3초 안에 다시 로드합니다. 오류가 있으면 이전 화면을 유지하고 하단 배너에 첫 오류를 표시합니다 |
| `extkbldr render ui.xml -o out.png [--outline]` | 디스플레이 없이 PNG로 렌더링합니다 |
| `extkbldr gen ui.xml [-o dir] [--class Name] [--no-stub] [--main] [--force]` | C++ 코드를 생성합니다. `--main`은 `<이름>_main.cpp`도 만듭니다. 사용자 코드가 이미 있으면 새 핸들러만 덧붙입니다(`updated`) |
| `extkbldr classes [--md]` | 위젯과 프로퍼티 목록을 출력합니다 ([WIDGETS.md](WIDGETS.md)는 이 출력으로 만든 파일입니다) |

`--set id.prop=value` 옵션은 preview와 render에서 쓸 수 있고, 여러 번 지정할 수 있습니다.
코드를 실행하지 않고 특정 상태를 확인할 때 씁니다.
예: `--set btnStop.enabled=true --set chkBt.checked=true`

preview 조작:

| 입력 | 동작 |
|---|---|
| `Esc` | 종료 |
| `o` | 위젯 경계선 표시 전환 |
| `r` | 강제로 다시 로드 |
| 마우스 오른쪽 클릭 | 포인터 아래 위젯의 프로퍼티와 핸들러를 출력 |

이벤트가 발생하면 `[event] btnApply.onClick value=0 -> applyClicked`처럼 로그가 출력됩니다.

## 문서 형식

```xml
<Screen id="mainScreen" w="800" h="480" bg="#1E1F24">
  <Resources>
    <Font id="body" file="font/NanumGothic.ttf" default="true"/>
    <Image id="logo" file="img/logo.png"/>
  </Resources>
  <Panel id="header" x="0" y="0" w="800" h="56" bg="#2B2D35">
    <Label id="title" x="20" y="0" w="460" h="56" text="제목" fontSize="22"/>
  </Panel>
  <Button id="btnApply" x="20" y="400" w="160" h="48" text="적용" onClick="applyClicked"/>
</Screen>
```

- **루트 요소:** 반드시 `<Screen w h>`이어야 합니다.
- **좌표:** 부모 기준 절대 좌표(`x y w h`)입니다. 레이아웃 엔진은 아직 없습니다.
- **리소스:** `<Resources>`는 `<Screen>` 바로 아래에만 둘 수 있습니다. 파일 경로는 문서 위치를 기준으로 합니다.
  - 폰트가 하나도 없으면 다음 순서로 기본 폰트를 찾습니다: `EXUI_FONT` 환경 변수 → `<문서>/font/NanumGothic.ttf` → 시스템 폰트.
- **색:** `#RGB`, `#RRGGBB`, `#RRGGBBAA` 형식이나 이름(`white`, `transparent` 등)을 씁니다.
- **id:** C++ 식별자여야 합니다(예약어 불가). 생성 코드에서 멤버 이름이 됩니다. id가 없는 위젯은 `label1` 같은 지역 변수가 됩니다.
- **이벤트:** `onClick`, `onChange`, `onPress`, `onRelease` 속성으로 핸들러 이름(C++ 식별자)을 지정합니다. 위젯마다 지원하는 이벤트는 [WIDGETS.md](WIDGETS.md)에 있습니다.
- **항목 목록:** ListBox, ComboBox, TabBar의 `items`는 `|`로 구분합니다(예: `items="자동|수동|예약"`).

## 표준 위젯

| 분류 | 위젯 |
|---|---|
| 컨테이너 | Screen, Panel |
| 표시 | Label, Image, ProgressBar, Gauge |
| 버튼/선택 | Button, CheckBox, RadioButton, Switch, TabBar |
| 값 입력 | Slider, SpinBox |
| 목록 | ListBox, ComboBox |

프로퍼티와 이벤트는 [WIDGETS.md](WIDGETS.md)에 있습니다. [ui/widgets.xml](ui/widgets.xml)은 15종을 모두 배치한 갤러리입니다.

- **RadioButton:** 부모가 같고 `group`이 같은 버튼끼리 하나만 선택됩니다. `onChange`는 새로 선택된 버튼에서 값 1로 발생합니다.
- **SpinBox:** -/+ 버튼을 누르고 있으면 반복해서 증감합니다. 값은 `min`~`max`로 제한됩니다.
- **ListBox:** 드래그하면 스크롤하고, 탭하면 선택합니다. `onClick`은 탭할 때마다, `onChange`는 선택이 바뀔 때만 발생합니다.
- **ComboBox:** 탭하면 화면 최상위에 드롭다운 목록이 열립니다. 아래 공간이 부족하면 위로 열립니다. 목록 밖을 탭하면 선택 없이 닫힙니다.
- **Gauge:** 270° 원호 게이지입니다(읽기 전용). `fg`로 원호 색을 지정합니다.

## 생성 코드 사용

`extkbldr gen ui/demo.xml -o src/view`를 실행하면 아래 파일이 만들어집니다.

| 파일 | 내용 | 재생성 시 |
|---|---|---|
| `demo_ui.h/.cpp` | `class DemoUi`: 위젯 멤버, `build()`, 빈 가상 핸들러 | **항상 덮어씀.** 수정 금지 |
| `demo.h/.cpp` | `class Demo : public DemoUi`: 핸들러 override | 파일이 없을 때만 생성. 사용자 코드 |

```cpp
#include "demo.h"

Demo ui;
ui.build(window, resDir);           // resDir: 문서가 있던 디렉터리(리소스 경로의 기준)
ui.sldBright->setValue(50);         // 멤버로 바로 접근

void Demo::applyClicked(ExUiWidget& sender, int32 value) {
    prgDownload->setValue(0);       // 핸들러 구현은 demo.cpp에 (멤버 직접 사용)
}
```

컴파일하려면 `-I libexui -I libex2`를 추가하고 `libexui*.a`, `libex2*.a`를 링크합니다.
실제 예시는 [test/gen_main.cpp](test/gen_main.cpp)에 있습니다.
런타임 로드와 위젯 입력 처리 예시는 [test/widgets_main.cpp](test/widgets_main.cpp)에 있습니다.

## 런타임 로드 (코드 생성 없이)

```cpp
ExUiDoc doc;
if (!doc.load("ui/demo.xml", window)) {
    fputs(doc.report().c_str(), stderr);
}
doc.bind("applyClicked", [](ExUiWidget& w, int32 v) { /* ... */ });
doc.get<ExUiSlider>("sldBright")->setValue(50);
```

## 위젯 추가

1. `ExUiWidget`를 상속하고 `EXUI_DECLARE_CLASS(MyWidget)`를 선언합니다.
2. `paint()`를 구현하고, 입력이 필요하면 `onInput()`도 구현합니다.
3. `ExUiProp` 테이블을 만듭니다. [exuiwidget.cpp](../libexui/exuiwidget.cpp)의 `EXUI_P_*` 매크로를 참고하세요.
4. `const ExUiClass MyWidget::klass`를 정의합니다.
5. `main()`에서 `ExUiRegistry::add(&MyWidget::klass)`를 호출합니다.

이렇게 하면 check, preview, render, gen, classes가 새 위젯을 자동으로 인식합니다.

## 현재 제약

- **레이아웃:** 절대 좌표만 지원합니다(앵커, flex 없음).
- **스타일:** 위젯별 색과 테마(`ExUiTheme`)만 있습니다. 스타일 클래스나 상태별 스타일은 없습니다.
- **입력:** libexui에는 텍스트 입력 위젯과 키보드 포커스 이동이 없습니다. 키 입력은 `ExUiHost::onKey`로 앱에 전달됩니다. 빌더의 입력란은 빌더 내부 위젯입니다.
- **enabled 상속:** 컨테이너에 `enabled="false"`를 주면 자식 위젯의 입력은 막히지만, 자식은 흐리게 표시되지 않습니다.
- **GUI 빌더:** 한 번에 위젯 하나만 선택할 수 있습니다. 드래그로 다른 컨테이너에 옮기는(부모 변경) 기능과 리소스(`<Resources>`) 편집 화면은 아직 없습니다. 리소스는 XML에서 추가합니다.
- **생성된 앱:** `ExUiHost`는 X11과 Windows를 지원합니다. 프레임버퍼 대상에서는 `main()`을 직접 작성해야 합니다.
- **Windows 빌드:** 이 저장소의 Linux 환경에는 Windows 컴파일러가 없어 Windows 쪽 코드는 Visual Studio에서 아직 컴파일·실행 검증을 하지 못했습니다.
- **Image 위젯:** `radius`를 지정해도 이미지 자체는 둥근 모서리로 잘리지 않습니다.
