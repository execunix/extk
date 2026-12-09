# libextk 작업 메모 (채팅 기록)

libextk: extk 표준 위젯, 프로퍼티 리플렉션, UI 문서(XML) 로더, 코드 생성, 데스크톱 호스트 라이브러리.

- Claude Code 대화 기록(transcript)에서 사용자 요청과 화면에 표시된 응답 텍스트만 옮겼습니다. 도구 호출, 명령 출력, 파일 내용은 생략했습니다.
- 시각은 로컬 시간입니다. 응답 안의 파일 링크는 당시 작업 디렉터리 기준 상대 경로입니다.
- 마지막 절은 2026-12-09 후속 대화의 원문 대신 확정된 변경과 검증 결과를 정리한 요약입니다.

| 세션 | 범위 |
|---|---|
| `443aead8-1874-4dd9-bd5f-399a2b3c3ea4` | 빌더 코드 생성과 libextk 분리, extkbldr로 이름 변경 |
| `de553a10-2818-4415-8cc8-8a8a6f81daf3` | 표준 위젯 15종 구현 |
| `de553a10-2818-4415-8cc8-8a8a6f81daf3` | Windows(Visual Studio) 조건 컴파일 분리 |
| 2026-12-09 후속 작업 | XML 프로젝트·모달, PhAB 방식의 빌더, Linux 실행과 리뷰 결과 반영 |

## 세션 `443aead8`: 빌더 코드 생성과 libextk 분리, extkbldr로 이름 변경

### 1. develop-builder 브랜치를 생성하고 빌더 코드를 만들어줘.

*2026-12-08 22:46*

**요청**

> develop-builder 브랜치를 생성하고 빌더 코드를 만들어줘.

**응답**

먼저 빌드 시스템과 앱 구조를 확인하겠습니다.

호스트(x64, X11) 빌드 환경이 있습니다. 작업 전에 기준 빌드가 되는지 먼저 확인하겠습니다.

X11 초기화, 이벤트 루프, flush 흐름까지 파악했습니다. 이제 위젯 API와 폰트 로딩 방식을 확인하겠습니다.

ExWidget/ExCairo API와 포인터 이벤트 흐름 파악을 마쳤습니다. 다음으로 libex2의 라이브러리 Makefile을 확인하고 바로 구현에 들어가겠습니다.

구현 직전 단계입니다. 타이머와 ExWatch API만 확인한 뒤 바로 코드를 작성하겠습니다.

이제 라이브러리 코드를 작성합니다. 첫 번째는 외부 의존성 없는 XML 파서입니다.

Now the core header (types, property descriptors, class registry, resources, theme).

Next, the widget layer (base class + 9 standard widgets).

Now the document model (parse + validate), runtime builder, and diagnostics.

Next, the C++ code generator (generated base class + user stub split, so regeneration never clobbers user code).

Rejecting C++ keywords as ids/handlers (they'd break generated code):

Now the library Makefile, following libex2's target-ar conventions:

X11 헤더가 `Bool`을 매크로로 정의하고 있습니다. 열거자 이름을 바꾸겠습니다.

The macro parameter `s` collides with the `v.s` member access inside the macro body. Renaming the parameters:

Library builds cleanly. Now the builder app. Checking two lifecycle details first:

Writing the app: CLI dispatch + headless render first.

The widget destructor owns the canvas, so the manual delete plus nulling is safe. Now the X11 live preview with hot reload:

Builds cleanly. Now a sample document exercising every widget:

Rendering works. There's an assertion message at shutdown. Checking that, and looking at the output:

Overrides and outline mode both work. Next, a regression test: broken documents, codegen, and compiling and running the generated code.

Now wiring into the top-level Makefile and verifying the framebuffer (non-X11) build too, which is what ARM targets use:

Both variants build. Re-running the full test on both after the literal change:

Both the X11 and framebuffer builds pass the full test, and both preview fallback paths fail with clear messages. Next is the widget reference output, which I'll also commit as a generated document:

The reference is generated straight from the reflection tables, so it can't drift from the code. Checking git hygiene (build outputs must not show up as new files):

Build outputs are ignored. Last piece is the README for developers using the builder:

`develop-builder` 브랜치를 만들고 빌더 코드를 작성했습니다. 앞서 제안한 로드맵의 1단계와 S1 범위로, 새로 쓴 C++ 코드는 약 3,700줄입니다. **X11 미리보기 창(`preview`)은 이 환경에 X 디스플레이가 없어 실제로 실행해 보지 못했습니다.** 빌드는 되고, 디스플레이가 없을 때 안내 메시지로 종료하는 것까지만 확인했습니다. 아직 커밋하지 않았습니다.

##### 만든 것

**[libextk/](extk-1.2/libextk/): 빌더의 기반이 되는 위젯 라이브러리**
- **위젯 9종:** Screen, Panel, Label, Button, Image, CheckBox, Switch, Slider, ProgressBar. 모두 `ExWidget` 위에서 동작하므로 기존 부분 갱신과 가림 처리(Ex_Opaque)를 그대로 씁니다.
- **프로퍼티 리플렉션:** 각 위젯의 속성(타입, 범위, 기본값, setter)을 표로 정의했습니다. 문서 검증, 미리보기, 코드 생성, 위젯 목록 출력이 모두 이 표 하나를 참조합니다.
- **문서 처리:** 외부 라이브러리 없는 XML 파서를 넣었고, 문서를 읽을 때 `파일:줄` 형식의 오류와 경고를 냅니다.
- **런타임 로드:** `EtDoc`으로 앱 실행 중에 XML을 바로 읽어 화면을 만들 수 있습니다(재컴파일 불필요).
- **코드 생성:** 생성 파일(`demo_ui.h/.cpp`)과 사용자 코드(`demo.h/.cpp`)를 분리했습니다. 다시 생성해도 사용자 코드는 덮어쓰지 않습니다.

**[appbuilder/](extk-1.2/appbuilder/): 명령줄 도구**

| 명령 | 동작 |
|---|---|
| `check` | 문서 검증 |
| `render` | 디스플레이 없이 PNG로 렌더링 |
| `preview` | X11 창에 표시하고, 파일을 저장하면 자동으로 다시 불러옴 |
| `gen` | C++ 코드 생성 |
| `classes` | 위젯과 속성 목록 출력 |

추가로 예제 [ui/demo.xml](extk-1.2/appbuilder/ui/demo.xml), 사용 안내 [README.md](extk-1.2/appbuilder/README.md), 위젯 레퍼런스 [WIDGETS.md](extk-1.2/appbuilder/WIDGETS.md)가 들어 있습니다. 상위 [Makefile](extk-1.2/Makefile)에 두 디렉터리를 추가했습니다.

##### 검증 결과

`make -C appbuilder test`는 X11 빌드와 프레임버퍼 빌드 모두에서 통과합니다.
- **잘못된 문서 9종:** 모두 정확한 줄 번호와 메시지로 거부됩니다.
- **render:** demo.xml을 PNG로 뽑아 직접 확인했습니다. 한글, 이미지, 체크박스, 스위치, 슬라이더, 진행 바, 비활성 버튼이 모두 정상으로 나옵니다.
- **코드 생성:** 생성된 코드를 실제로 컴파일하고 실행해 확인했습니다. 위젯 트리가 만들어지고, 클릭과 체크박스 입력이 사용자 핸들러까지 전달되며, 다시 생성해도 사용자가 수정한 파일이 남아 있습니다.

##### 남은 일

- **preview 확인 (직접 실행 필요):** 데스크톱에서 `make CONF_X11=y` 후 `out/appbuilder_x11_x64.bin preview appbuilder/ui/demo.xml`로 실행해 보시면 됩니다.
- **작업 중 수정한 것:**
  - X11 헤더의 `Bool` 매크로와 이름이 겹쳐 속성 타입 이름을 `Boolean`으로 바꿨습니다.
  - 생성 코드의 문자열은 C++20에서도 컴파일되도록 `u8` 접두사 없이 출력합니다.
- **아직 없는 기능:** 레이아웃 엔진(앵커, flex), 텍스트 입력 위젯, 스타일 클래스. 드래그 앤 드롭 편집기는 다음 단계입니다.
- **커밋에서 제외할 파일:** 작업 전부터 있던 `appdemo/ex2demo.ini`는 건드리지 않았습니다.

변경 사항(libextk/, appbuilder/, Makefile)을 develop-builder 브랜치에 커밋할까요?

---

### 2. appbuilder를 extkbldr로 수정

*2026-12-08 23:05*

**요청**

> appbuilder를 extkbldr로 수정

**응답**

디렉터리가 아직 git에 추적되지 않아서 `git mv`가 조용히 건너뛰었습니다. 일반 `mv`로 옮기고 참조를 일괄 수정하겠습니다.

남은 참조가 없습니다. 다시 빌드하고 두 구성에서 테스트를 돌리겠습니다.

`appbuilder`를 `extkbldr`로 모두 바꿨습니다. 다시 빌드하고 테스트한 결과 X11 빌드와 프레임버퍼 빌드 모두 통과했습니다.

- **디렉터리:** `extk-1.2/appbuilder/` → [extk-1.2/extkbldr/](extk-1.2/extkbldr/)
- **실행 파일:** `out/extkbldr_x11_x64.bin`, `out/extkbldr_fb0_x64.bin`
- **상위 [Makefile](extk-1.2/Makefile):** 빌드 대상과 의존성을 `extkbldr`로 바꿨습니다.
- **이름이 들어간 곳:** 사용법 출력, 미리보기 창 제목, 테스트 스크립트, README, 예제 XML 주석, 생성 코드 머리 주석(`// Generated by extkbldr from demo.xml.`)
- **이전 산출물:** `out/appbuilder_*`는 지웠습니다.

라이브러리 이름(`libextk`)과 내부 클래스 이름(`BuilderWatch` 등)은 그대로 두었습니다. 아직 커밋하지 않았습니다.

변경 사항(libextk/, extkbldr/, Makefile)을 develop-builder 브랜치에 커밋할까요?

---

## 세션 `de553a10`: 표준 위젯 15종 구현

### 3. 한글로 이어서

*2026-12-08 23:07*

**요청**

> 한글로 이어서

**응답**

이전 대화 내용이 이 세션에는 남아 있지 않아서, 어떤 작업을 이어서 하면 될지 알 수 없습니다. 현재 작업 트리 상태만 확인해 봤습니다.

**현재 상태 (브랜치 `develop-builder`)**
- [extk-1.2/Makefile](extk-1.2/Makefile)이 수정되어 있습니다. `SUBDIRS`에 `libextk`와 `extkbldr`가 추가되었고, 빌드 순서는 `libex2 → libextk → extkbldr`로 걸려 있습니다.
- 커밋되지 않은 새 디렉터리가 두 개 있습니다.
  - [extk-1.2/libextk/](extk-1.2/libextk/): UI 문서 모델, XML 처리, 위젯, 코드 생성 (`etdoc`, `etxml`, `etwidget`, `etcodegen`, `etcore`)
  - [extk-1.2/extkbldr/](extk-1.2/extkbldr/): 빌더 앱 (`src`, `ui`, `test`, `README.md`, `WIDGETS.md`)
- [extk-1.2/appdemo/ex2demo.ini](extk-1.2/appdemo/ex2demo.ini)도 새 파일로 추가되어 있습니다.

어떤 작업을 이어서 할지 알려 주세요. 예를 들면 다음과 같은 것들이 있습니다.
- 빌드해서 에러 확인 및 수정
- extkbldr 기능 구현 계속하기 (어느 부분인지도 알려 주세요)
- 문서(README, WIDGETS.md) 작성
- 변경 사항 커밋

---

### 4. libextk에 표준 위젯 15종을 전부 구현해줘

*2026-12-08 23:08*

**요청**

> libextk에 표준 위젯 15종을 전부 구현해줘

**응답**

9종이 이미 구현되어 있어 나머지 6종을 추가하려고 합니다. 먼저 문서 로더·코드 생성기·libex2 입력 API를 확인하는 중입니다.

입력 이벤트 흐름(press/repeat/release/activate) 확인을 끝냈고, 이제 문서 로더와 빌더 쪽 위젯 의존 부분을 확인하는 중입니다.

기존 빌드와 테스트가 통과하는 걸 확인했습니다. 팝업(ComboBox)을 위해 위젯 삭제 API를 확인하는 중입니다.

헤더를 작성했고, 이제 구현부를 작성합니다. cairo 래퍼의 선 끝 모양 상수명을 먼저 확인합니다.

Now the base helpers and the `drawText` font-size override:

Now the six widgets themselves, inserted before the registration block:

Building now:

빌드와 기존 회귀 테스트가 통과했습니다. 15종 전체를 쓰는 갤러리 문서를 만들어 렌더링 결과를 눈으로 확인하겠습니다.

Hooking it into `run.sh`:

테스트 코드 쪽 문제입니다(팝업을 닫은 뒤 이미 분리된 위젯의 형제를 계속 순회). 반복문을 고칩니다.

The test passes. Let me look at the final frame with the drop-down open and run it under valgrind to check the popup destruction path:

valgrind가 설치되어 있지 않아 AddressSanitizer로 대신 확인합니다(libextk와 테스트를 ASan으로 다시 컴파일).

ASan에서도 메모리 오류 없이 통과했습니다. 문서를 갱신합니다. WIDGETS.md는 `classes --md` 출력으로 다시 생성합니다.

Now the README: the widget list, the item-list syntax, the gallery, and the constraints section.

Blocked parents do block input, so I'll make that README line precise:

libextk의 표준 위젯을 15종으로 채웠습니다. 기존 9종에 6종을 새로 추가했습니다. X11 빌드, 프레임버퍼 빌드, `make -C extkbldr CONF_X11=y test` 모두 통과합니다.

이전 대화 내용이 없어서 15종 목록은 제가 정했습니다. 원래 정해 둔 목록이 따로 있었다면 알려 주세요. 바꿔 넣겠습니다.

**새로 추가한 6종**

| 위젯 | 동작 | 이벤트 |
|---|---|---|
| RadioButton | 부모와 `group`이 같은 버튼끼리 하나만 선택 | onChange(1), onClick |
| SpinBox | -/+ 버튼, 누르고 있으면 반복 증감, `min`~`max`로 제한, `suffix`(단위) | onChange(값) |
| ListBox | 드래그하면 스크롤, 탭하면 선택, 스크롤 표시 막대, 선택한 행이 보이도록 자동 스크롤 | onClick(행), onChange(행) |
| ComboBox | 탭하면 화면 최상위에 드롭다운이 열림. 아래 공간이 부족하면 위로 열리고, 목록 밖을 탭하면 닫힘 | onChange(인덱스) |
| TabBar | 너비가 같은 탭이 나란히 있는 세그먼트 컨트롤 | onChange(인덱스) |
| Gauge | 270° 원호 게이지, 가운데에 값 표시, 읽기 전용 | - |

ListBox, ComboBox, TabBar의 `items`는 `items="자동|수동|예약"`처럼 `|`로 구분합니다.

**제외한 것:** 텍스트 입력 위젯은 넣지 않았습니다. libex2가 문자 키를 위젯까지 전달하지 않아서(X11에서 숫자·문자 키를 버림) 지금은 만들어도 입력을 받을 수 없습니다.

**테스트**
- [extkbldr/ui/widgets.xml](extk-1.2/extkbldr/ui/widgets.xml): 15종을 모두 배치한 갤러리 문서입니다. 렌더링 결과를 직접 확인했습니다.
- [extkbldr/test/widgets_main.cpp](extk-1.2/extkbldr/test/widgets_main.cpp): 라디오 배타 선택, SpinBox 반복과 최대값 제한, ListBox 탭 선택과 드래그 스크롤, TabBar 선택, ComboBox 열기·선택·바깥 탭으로 닫기를 포인터 입력을 흉내 내어 검증합니다. 드롭다운을 연 채로 문서를 내리는 경우도 포함했습니다.
- [test/run.sh](extk-1.2/extkbldr/test/run.sh)에 6단계로 연결했습니다. 갤러리 문서를 check·render·gen하고, 생성된 코드를 컴파일한 뒤 위 테스트를 실행합니다.
- 같은 테스트를 AddressSanitizer로 따로 빌드해 돌렸고 메모리 오류는 없었습니다.

**그 밖의 변경**
- [etwidget.h](extk-1.2/libextk/etwidget.h) / [etwidget.cpp](extk-1.2/libextk/etwidget.cpp): 기반 클래스에 `localY()`, `captureBegin()`/`captureEnd()`를 추가했습니다. `drawText()`에는 글자 크기를 직접 줄 수 있는 인자를 붙였습니다(Gauge 가운데 숫자용).
- [WIDGETS.md](extk-1.2/extkbldr/WIDGETS.md)를 `classes --md` 출력으로 다시 만들었습니다. 이 과정에서 표 칸 안의 `|`가 마크다운 표를 깨는 기존 문제(enum 표기 `left|center|right` 등)를 발견해, [main.cpp](extk-1.2/extkbldr/src/main.cpp)의 생성기에서 `\|`로 바꿔 쓰도록 고쳤습니다.
- [README.md](extk-1.2/extkbldr/README.md)에 표준 위젯 표와 위젯별 동작 설명을 추가했습니다. 제약 항목에는 텍스트 입력이 없는 이유를 덧붙이고, 컨테이너를 `enabled="false"`로 하면 자식 입력은 막히지만 자식이 흐리게 표시되지는 않는다는 점을 새로 적었습니다.

커밋은 하지 않았습니다. 원하시면 커밋하겠습니다.

---

## 세션 `de553a10`: Windows(Visual Studio) 조건 컴파일 분리

### 5. 윈도우 환경에서 Visual Studio 빌드 코드는 조건 컴파일 가능하게 분리해줘.

*2026-12-08 23:54*

**요청**

> 윈도우 환경에서 Visual Studio 빌드 코드는 조건 컴파일 가능하게 분리해줘.

**응답**

Let me look at the existing Visual Studio setup and how libex2 handles Windows.

The builder you had open has closed. I'll check its log quickly, then write the platform split.

That session ended normally without saving anything. Now the platform split. First, a small portable file/path/process API in libextk, with separate POSIX and Win32 implementations:

Now splitting `EtHost`: common logic stays in `ethost.cpp`, and each backend gets its own guarded file (X11, Win32, no-display). Updating the header's private part first:

That's only my own earlier script edits. I'll read the current file so I can move its X11 code into the new backend file:

Writing the X11 backend (moved from the old file, now behind `CONF_X11`):

Now replacing `ethost.cpp` with the platform-independent part:

Making the remaining libextk files use the platform API (existence checks, absolute paths, separators, and a guarded `M_PI`, which MSVC doesn't define by default):

Adding Windows system fonts to the default font fallback (Malgun Gothic for Hangul), and listing the new header in `et.h`:

Now rewiring `editwin` to use `FileDialog` and the platform API instead of its own POSIX calls:

Tidying the Windows branch of `writeMakefile` into `#ifdef … #else … #endif` (an early `return` leaves unreachable code that MSVC warns about):

Now `main.cpp` (Windows `ExApp::init` takes different arguments) and `preview.cpp` (use the portable file stamp):

Builds are clean. The test script lists the editor's source files explicitly, so it needs the new dialog files:

Both Linux variants build and all tests pass. To get a real check of the Windows code, I'll see whether any cross-compiler that ships Windows headers exists locally:

No local Windows-capable toolchain exists (no MSVC, MinGW, clang or zig), so the Windows code is reviewed but not compiled. Updating the README with the Windows build and the platform-file layout:

libextk와 extkbldr의 플랫폼 의존 코드를 파일 단위로 나누고, Visual Studio 솔루션에 두 프로젝트를 추가했습니다. Linux(X11·프레임버퍼) 빌드와 회귀 테스트는 모두 통과했고, 데스크톱에서 빌더가 정상적으로 열리고 닫히는 것도 확인했습니다. 다만 이 환경에는 Windows 컴파일러가 없어서, Windows 쪽 코드는 Visual Studio에서 아직 한 번도 컴파일하거나 실행해 보지 못했습니다.

**분리 방식**
각 파일 전체를 `#ifdef WIN32` / `CONF_X11`로 감쌌습니다. 해당하지 않는 플랫폼에서는 빈 파일로 컴파일되므로, Makefile과 vcxproj 모두 전체 파일을 그대로 나열하면 됩니다.

| 기능 | Linux X11 | Linux 프레임버퍼 | Windows |
|---|---|---|---|
| 창·입력 `EtHost` | [ethost_x11.cpp](extk-1.2/libextk/ethost_x11.cpp) | [ethost_none.cpp](extk-1.2/libextk/ethost_none.cpp) | [ethost_w32.cpp](extk-1.2/libextk/ethost_w32.cpp) |
| 파일·경로·앱 초기화 [etplat.h](extk-1.2/libextk/etplat.h) | [etplat_posix.cpp](extk-1.2/libextk/etplat_posix.cpp) | (같음) | [etplat_w32.cpp](extk-1.2/libextk/etplat_w32.cpp) |
| 파일 대화상자 [filedlg.h](extk-1.2/extkbldr/src/filedlg.h) | [filedlg_posix.cpp](extk-1.2/extkbldr/src/filedlg_posix.cpp) (zenity) | 없음 | [filedlg_w32.cpp](extk-1.2/extkbldr/src/filedlg_w32.cpp) |

공통 로직은 [ethost.cpp](extk-1.2/libextk/ethost.cpp)에 남겼습니다. 다른 코드(editwin, codegen, doc, main, preview)는 POSIX 호출 대신 `etplat.h`를 쓰도록 바꿨습니다.

**Windows 백엔드**
- **한글 입력:** libex2가 ANSI 창 클래스를 쓰기 때문에, 창 프로시저를 유니코드로 서브클래싱해 IME 한글을 UTF-16 `WM_CHAR`로 받습니다.
- **입력·창 처리:** 키, 마우스 휠, 오른쪽 클릭, 닫기 확인, 크기 변경을 처리합니다. 클라이언트 영역이 정확히 요청한 크기가 되도록 맞추고, 화면 출력은 libex2의 기존 출력 함수를 그대로 씁니다.
- **기타:** 기본 폰트로 맑은 고딕(`malgun.ttf`)을 찾고, 콘솔 출력은 UTF-8로 설정합니다. 경로 구분자는 `\`와 `/`를 모두 받습니다.
- **Windows에서 빠지는 것:** `preview`는 X11 전용이라 안내 메시지만 출력합니다(빌더의 테스트 모드를 쓰면 됩니다). 코드 생성 시 `.mk` 파일도 만들지 않습니다.

**Visual Studio 프로젝트**
- [libextk.vcxproj](extk-1.2/build-vs2026/libextk/libextk.vcxproj): 정적 라이브러리. 빌드 후 헤더를 `extk\include\et`로, 라이브러리를 `extk\x64\<구성>`으로 복사합니다(libex2와 같은 방식).
- [extkbldr.vcxproj](extk-1.2/build-vs2026/extkbldr/extkbldr.vcxproj): 콘솔 앱. 링크 라이브러리는 appdemo와 같게 맞추고 `comdlg32.lib`를 추가했습니다.
- 두 프로젝트 모두 `/utf-8`(소스의 한글 문자열), C++17, x64 Debug/Release, 기존 v145 도구 집합을 씁니다. CRLF 줄바꿈 등 기존 프로젝트 형식을 따랐고, [솔루션](extk-1.2/build-vs2026/extk-1.2-vs2026.sln)에는 12줄만 추가했습니다.

**검증한 것**
- Linux X11·프레임버퍼 빌드 경고 0개, 회귀 테스트 전부 통과.
- 데스크톱(`:0`)에서 빌더를 띄운 뒤 일반적인 창 닫기 요청을 보내 종료 코드 0으로 끝나는 것을 확인했습니다. 이때 빌더 창이 약 1초간 화면에 나타났습니다.
- Windows 코드는 눈으로만 검토했습니다. `<windows.h>` 매크로 충돌은 libex2가 이미 `NOMINMAX`와 `WIN32_LEAN_AND_MEAN`을 정의한 뒤 포함하는 것으로 확인했고, MSVC 비호환 부분(`M_PI` 등)도 처리했습니다.

Windows에서 빌드해 보시고 오류가 나면 메시지를 그대로 붙여 주세요. 바로 고치겠습니다.

README에 Windows 빌드 방법과 위 플랫폼 파일 표를 추가했습니다. 커밋은 하지 않았습니다.

---

## 2026-12-09 후속 작업 요약

**요청 요약**

커밋 전 코드와 문서를 검토하고, QNX PhAB의 편집·테스트·실행 흐름을 extkbldr와 비교했습니다. appdemo의 메뉴 구현을 참고해 빌더 도구 모음 위에 메뉴바를 추가하고, Linux에서 빌더와 생성 앱을 실제로 실행해 확인했습니다. 재검토에서 발견한 문제는 기존 프로그램 호환성을 필수 조건으로 두지 않고 수정했습니다.

**결정과 구현**

- **libex2와 X11 입력·창** — 포인터 이벤트를 큐에 넣을 때 Shift·Ctrl 상태를 함께 기록합니다. 크기 변경을 허용한 호스트는 윈도 관리자가 적용한 `ConfigureNotify`에 맞춰 창 내부와 캔버스를 갱신합니다. 창을 줄인 뒤 오른쪽·아래쪽에 잔상이 남던 문제를 이 경로에서 수정했습니다.
- **libextk와 XML 프로젝트** — 단일 `<Screen>` 형식은 유지하고 `<Project>`에 시작 `Window`와 `Dialog`를 묶었습니다. 선언형 `onClick` 링크로 같은 창 안의 모달을 열고 닫으며, 모듈별 폰트·이미지 리소스는 분리됩니다. `Group`과 가장자리 앵커를 추가했습니다. 표준 위젯은 16종입니다.
- **extkbldr 편집·실행** — 메뉴바, 다중 선택·정렬·분배·부모 변경, 혼합 앵커 편집, 반응형 미리보기를 추가했습니다. `Ctrl+T`는 빌더 안에서 시험하고, Linux X11의 **빌드 및 실행**과 `build-run`은 검증 → 생성 → 컴파일 → 별도 앱 실행을 연결합니다. `--build-only`는 컴파일까지만 수행합니다. 다시 생성해도 사용자 진입점과 Makefile은 유지합니다.
- **커밋 전 리뷰 반영** — 저장 중 한 파일의 교체가 실패하면 이미 교체한 화면을 복원하며, 복원까지 실패하면 원본 백업 경로를 알립니다. 강제 종료까지 포함한 다중 파일 원자적 저장을 보장하지는 않습니다. 모달 교체나 파괴 콜백이 뷰를 다시 만들 때 새 상태를 보호하고, 상위 컨테이너의 표시 경계 밖 클릭을 막지 않도록 수정했습니다. 빌드에서는 상위 Make의 모의 실행 설정을 분리하고, 컴파일에 실패하면 기존 바이너리를 실행하지 않습니다. 편집기에서는 다중 선택한 위젯의 다른 앵커를 보존하며 숨겨진 컨테이너를 드롭 대상에서 제외합니다.
- **문서** — `libex*`의 라이선스 주석을 기존 C 블록 형식에 맞추고 저작권 문구와 SPDX 표기는 유지했습니다. [libextk 사용법](README.md), [extkbldr 사용법과 PhAB 비교](../extkbldr/README.md), [LVGL·MiniGUI·Qt for MCUs 비교](../../EMBEDDED_GUI_TOOLKITS.md)를 정리했습니다. 네이티브 다중 창과 생성 앱의 `Menu` 모듈은 현재 범위에 포함하지 않습니다.

**검증과 범위**

- x86-64 Linux에서 X11과 프레임버퍼 구성의 빌드와 헤드리스 회귀 테스트를 각각 통과했습니다. `classes --md` 출력은 [위젯 레퍼런스](../extkbldr/WIDGETS.md)와 일치했습니다.
- 실제 X11에서 `test-x11`로 창·화면·캔버스 크기와 큐에 들어온 포인터 보조키를 확인했습니다. [설정 예제](../extkbldr/ui/settings-project/settings-demo.xml)는 빌더 테스트와 메뉴·명령줄 실행 양쪽에서 대화상자 열기·체크·닫기를 확인했습니다. 생성 앱에서 창을 줄였다 늘려도 열린 대화상자의 체크 상태는 유지됐습니다.
- 임시 파일을 사용한 저장 오류 테스트에서 원본 복원과 재시도, 복원 불가 시 백업 유지도 확인했습니다. 이번 테스트에는 프레임버퍼 장치 직접 출력과 Windows 빌드·실행을 포함하지 않았습니다.
- 변경은 저수준 `libex2`, `libextk` 런타임, `extkbldr`와 예제·테스트, 문서와 작업 메모 순으로 나눕니다. appdemo의 로컬 실행 설정 `ex2demo.ini`는 커밋 대상에서 제외합니다.
