# apptetris

[앱 색인](README.md) · [API 색인](../api/README.md) · [사용 예제](#examples) · [구현 따라가기](#구현-따라가기) · [English](../../en/app/apptetris.md)

X11이나 Windows에서 떨어지는 블록을 움직여 가로줄을 채우는 게임입니다. 첫 화면만 확인하려면 윈도우를 열지 않고 PNG로 저장하면 됩니다.

## 구현 따라가기

| 코드 해설 | 주요 함수 |
| --- | --- |
| [01 · 시드로 첫 화면 재현하기](apptetris-01.md) | `restart()` · `spawnPiece()` |
| [02 · 키보드와 버튼의 입력 경로](apptetris-02.md) | `dispatchKey()` · `handleKey()` |
| [03 · 블록 좌표와 충돌·회전 판정](apptetris-03.md) | `rotate()` · `collides()` |
| [04 · 착지와 잠금, 줄 삭제와 점수](apptetris-04.md) | `hardDrop()` · `lockPiece()` |
| [05 · 자동 낙하 타이머와 화면 수명](apptetris-05.md) | `gravityMs()` · `GameView::tick()` |
| [06 · 크기 조절과 부분 다시 그리기](apptetris-06.md) | `damageShape()` · `checkRedraw()` |

## Synopsis

```text
./out/dbg/apptetris_x11_x64_a.bin [--seed N] [--snapshot FILE.png]
./out/dbg/apptetris_fb0_x64_a.bin [--seed N] --snapshot FILE.png
./out/dbg/apptetris_x11_x64_a.bin --help
.\build-vs2026\apptetris\x64\Debug\apptetris.exe [--seed N] [--snapshot FILE.png]
.\build-vs2022\apptetris\x64\Debug\apptetris.exe [--seed N] [--snapshot FILE.png]
```

## Options

| 옵션 | 동작 |
| --- | --- |
| `--seed N` | 0부터 4294967295까지의 십진 정수로 난수 생성기를 초기화합니다. 같은 빌드에서 블록 순서를 재현할 때 사용합니다. 생략하면 실행할 때 임의의 시드를 고릅니다. |
| `--snapshot FILE.png` | 게임 윈도우를 열지 않고 초기 화면을 720 × 720 PNG로 저장한 뒤 종료합니다. 출력 디렉터리는 미리 만들어 두어야 합니다. 같은 이름의 파일이 있으면 덮어씁니다. |
| `-h`, `--help` | 실행 방법을 출력하고 종료합니다. |

배포판의 Visual Studio 빌드에서는 `wmain()`이 UTF-16 명령줄을 UTF-8로 변환합니다. 변환에 실패하면 사용법을 처리하기 전에 종료 코드 `1`을 반환합니다. 한글이나 공백이 있는 출력 경로는 `--snapshot "첫 화면.png"`처럼 따옴표로 묶어주세요. [PNG 저장 조건](../api/ExHost.md#renderpng)을 확인해주세요.

## Description

실행하면 `libexux Tetris` 윈도우에서 바로 게임을 시작합니다. 초기 크기는 720 × 720픽셀입니다. 윈도우 크기를 바꿔도 블록이 정사각형으로 표시되며 점수와 일시 정지 상태가 유지됩니다. 화면 왼쪽에 가로 10칸, 세로 20칸의 보드를 표시합니다. 블록 아래의 반투명 윤곽선은 현재 위치에서 바로 떨어뜨렸을 때 블록이 놓일 자리입니다. 오른쪽에는 점수(`SCORE`), 지운 줄 수(`LINES`), 레벨(`LEVEL`), 다음 블록(`NEXT`)을 표시합니다.

![시드 7의 첫 화면에서 가로로 놓인 하늘색 I 블록, 맨 아래 착지 윤곽선, NEXT의 노란색 정사각형](img/apptetris-seed7.png)

위 화면은 Linux에서 `--seed 7`로 시작한 예입니다. `Space`를 누르면 하늘색 가로 막대가 맨 아래 윤곽선 위치에 고정되고 `NEXT`에 보이는 노란색 정사각형이 나옵니다. 같은 시드를 사용해도 C++ 표준 라이브러리에 따라 블록 순서가 달라질 수 있습니다.

블록이 고정되면 빈칸이 없는 가로줄을 지웁니다. 한 번에 1줄, 2줄, 3줄, 4줄을 지우면 각각 100점, 300점, 500점, 800점에 현재 레벨을 곱해 더합니다. 누적 10줄마다 레벨이 1씩 오릅니다. 자동 낙하 간격은 레벨 1에서 500밀리초이며 레벨이 오를 때마다 35밀리초씩 줄어듭니다. 최소 간격은 90밀리초입니다. 점수판 아래 막대는 다음 레벨까지 지운 줄 수를 나타냅니다. 일시 정지와 게임 종료 시 낙하 타이머가 멈추고, 재개하거나 새 블록이 나오면 한 주기 뒤에 자동 낙하합니다.

새 블록을 놓을 자리가 없거나 보드 위쪽 경계를 넘은 채 블록이 고정되면 `GAME OVER`를 표시합니다. 이때 윈도우는 열린 상태로 남으므로 `R`로 다시 시작하거나 `Esc`로 종료합니다.

## Controls

게임 윈도우에 키보드 포커스를 두고 조작합니다.

| 키 | 동작 |
| --- | --- |
| `←`, `→` | 블록을 왼쪽 또는 오른쪽으로 한 칸 이동합니다. |
| `↑` | 블록을 시계 방향으로 90도 회전합니다. 정사각형 블록은 회전하지 않습니다. |
| `↓` | 블록을 한 칸 내립니다. 더 내려갈 수 없으면 그 자리에 고정합니다. |
| `Space` | 윤곽선 위치까지 즉시 떨어뜨려 고정합니다. 낙하 거리 한 칸당 2점을 더합니다. |
| `P` | 일시 정지하거나 재개합니다. `PAUSED` 상태에서는 이동, 회전, 낙하 입력을 무시합니다. |
| `R` | 보드를 비우고 점수와 지운 줄 수를 초기화한 뒤 레벨 1에서 다시 시작합니다. 게임 중에도 확인을 묻지 않습니다. |
| 마우스 왼쪽 버튼 | **Pause**, **Resume**, **Restart** 버튼을 실행합니다. 게임이 끝나면 일시 정지 버튼은 비활성화됩니다. |
| `Tab`, `Shift+Tab`, `Enter` | 사용 가능한 버튼 사이를 이동하고 선택한 버튼을 실행합니다. 버튼에 포커스가 있어도 `Space`는 즉시 낙하에 사용합니다. |
| `Esc` | 게임을 종료합니다. 윈도우 관리자의 닫기 요청으로도 종료할 수 있습니다. |

배포판의 Windows 빌드에서는 `WM_CHAR`로 전달된 한 글자도 처리합니다. `P`와 `R`은 대소문자를 구분하지 않습니다. `Ctrl`이나 `Alt`를 누른 상태에서는 게임의 이동·회전·낙하와 일시 정지·재시작 키를 처리하지 않습니다.

## Environment

기본값 `CONF_CAIRO=n`에서는 EXGL로 그립니다. `CONF_CAIRO=y`에서는 보드 배경과 격자에 Cairo를 사용하므로 Cairo 개발 파일도 필요합니다. 블록과 점수판, 텍스트는 두 구성 모두 EXGL로 그립니다. Linux에서는 C++17 컴파일러와 FreeType, ICU, zlib, libpng, libjpeg 개발 파일이 필요합니다. X11 구성에는 X11 개발 파일도 필요합니다. [앱 Makefile](../../../../apptetris/Makefile)의 `LIBS`와 `ALIBS`에서 링크할 라이브러리를 확인하면 됩니다. [Windows 기본 구성](#windows에서-빌드하고-실행하기)은 Windows 10 버전 1903 이상에서 내장 ICU를 사용합니다.

| 항목 | 설명 |
| --- | --- |
| `DISPLAY` | X11에서 [`ExApp::initX11()`](../../../../libex2/extk/exapp.cpp)이 접속할 X 서버를 지정합니다. 변수가 설정되지 않으면 `:0.0`에 접속을 시도합니다. 기본 화면의 색 깊이는 24비트 또는 32비트이고 기본 비주얼은 `TrueColor`여야 합니다. |
| `EX_FONT` | 글꼴 파일을 지정합니다. 비워 두면 기본 빌드 위치를 기준으로 [나눔스퀘어](../../../../appdemo/res/font/NanumSquareEB.ttf)를 먼저 찾습니다. 지정한 글꼴을 열 수 없거나 기본 글꼴이 없으면 [ExRes](../../../../libex2/exux/excore.cpp)가 다른 후보를 찾습니다. |
| `CONF_X11` | Linux에서 `y`는 윈도우와 헤드리스 출력을 지원합니다. `n`은 윈도우 없이 PNG를 생성할 때 사용합니다. 두 구성에서 모두 모델과 UI 테스트를 실행할 수 있습니다. |

## Files

| 경로 | 용도 |
| --- | --- |
| [`apptetris/README.md`](../../../../apptetris/README.md) | 빌드와 기본 조작법을 설명합니다. |
| [`apptetris/src/main.cpp`](../../../../apptetris/src/main.cpp) | 명령줄을 해석합니다. X11과 Windows에서는 [`ExHost::runGui()`](../api/ExHost.md#rungui)로 GUI 스레드에서 윈도우를 열고, `--snapshot`을 지정하면 메인 스레드에서 PNG를 저장합니다. |
| [VS2022 프로젝트](../../../../build-vs2022/apptetris/apptetris.vcxproj) · [VS2026 프로젝트](../../../../build-vs2026/apptetris/apptetris.vcxproj) | x64용 `apptetris.exe`를 빌드합니다. |
| [`apptetris/src/gameview.cpp`](../../../../apptetris/src/gameview.cpp) | [ExScreen](../../../../libex2/exux/exbasic.h)의 하위 위젯으로 점수, 진행 막대와 버튼을 배치합니다. [ExTimer::initBound()](../api/ExTimer.md#initbound)로 타이머를 화면 수명에 연결하고 [damage()](../api/ExWidget.md#damage)로 갱신할 영역을 지정합니다. |
| [`apptetris/src/tetris.h`](../../../../apptetris/src/tetris.h) · [`tetris.cpp`](../../../../apptetris/src/tetris.cpp) | 게임 상태와 블록 이동, 충돌, 줄 삭제, 점수 계산을 구현합니다. |
| [`apptetris/tests/tetris_test.cpp`](../../../../apptetris/tests/tetris_test.cpp) | 초기 상태, 이동과 회전, 즉시 낙하, 일시 정지, 재시작을 검사합니다. |
| [`apptetris/tests/view_test.cpp`](../../../../apptetris/tests/view_test.cpp) | 키와 마우스 입력, 윈도우 크기 변경, 갱신 영역, 전체 렌더링과의 픽셀 일치, 화면 파괴 후 콜백을 검사합니다. |
| `out/dbg/libexux_x11_x64.a`, `out/dbg/libex2_x11_x64.a` | x86-64 X11 빌드에서 순서대로 정적 링크합니다. |

## Exit status

| 값 | 의미 |
| --- | --- |
| `0` | 도움말 출력, PNG 저장 또는 정상 종료에 성공했습니다. |
| `1` | 옵션이나 시드가 잘못됐거나 이벤트 루프, 화면, 글꼴 초기화 또는 PNG 저장에 실패했습니다. |

## Examples

각 예제는 `extk-1.2/`에서 시작합니다.

### Windows에서 빌드하고 실행하기

[Visual Studio 2022](../../../../build-vs2022/extk-1.2-vs2022.sln) 또는 [Visual Studio 2026](../../../../build-vs2026/extk-1.2-vs2026.sln) 솔루션에서 `apptetris`를 시작 프로젝트로 지정해주세요. `Debug | x64` 또는 `Release | x64`를 선택하고 `F5`를 누르면 게임 윈도우가 열립니다. 디버거의 작업 디렉터리는 `extk-1.2/`입니다.

Visual Studio 2026의 개발자 PowerShell에서 다음 명령으로 빌드하고 초기 화면을 저장해주세요.

```powershell
msbuild .\build-vs2026\extk-1.2-vs2026.sln /t:apptetris /p:Configuration=Debug /p:Platform=x64 /m
.\build-vs2026\apptetris\x64\Debug\apptetris.exe --seed 7 --snapshot .\build-vs2026\apptetris\x64\Debug\initial.png
```

실행 파일과 같은 폴더에 `initial.png`가 생깁니다. Visual Studio 2022에서는 `build-vs2022\extk-1.2-vs2022.sln`을 빌드하고 `build-vs2022` 아래의 실행 파일을 사용합니다. 릴리스 구성에서는 명령의 `Debug`를 `Release`로 바꿔주세요.

[공통 설정](../../../../mkcore/msvc/extk-text.props)에서 `ExtkUseExternalIcu=true`를 선택하면 외부 ICU를 링크합니다. MSBuild에 `/p:CONF_CAIRO=y`를 전달하면 ICU 설정과 관계없이 보드에 Cairo를 사용합니다. PNG 저장은 EXGL을 사용합니다.

### X11에서 실행하기

```sh
make -j4 CONF_X11=y apptetris
./out/dbg/apptetris_x11_x64_a.bin --seed 7
```

`P`를 눌러 `PAUSED`를 확인합니다. 윈도우 크기를 바꾼 뒤 **Resume**을 클릭해 재개합니다. `Space`로 블록을 고정하고 `Esc`로 종료합니다.
헤더 의존성은 빌드할 때 생성한 `.d` 파일로 추적합니다. `make CONF_X11=y RELEASE_BUILD=y apptetris`는 `out/rel/apptetris_x11_x64_a.bin`을 만듭니다.

### X 서버 없이 초기 화면 저장하기

```sh
make -j4 CONF_X11=n apptetris
./out/dbg/apptetris_fb0_x64_a.bin --seed 7 --snapshot out/apptetris.png
```

이 구성은 실제 `/dev/fb0`에 출력하지 않습니다. X11 실행 파일도 같은 옵션으로 PNG를 만들 수 있습니다.

### 같은 시드로 초기 화면 재현하기

`DISPLAY`를 해제한 상태에서 같은 X11 실행 파일로 화면을 두 번 저장해 비교합니다. X 서버에 연결하지 않고도 캡처할 수 있는지 함께 확인합니다.

```sh
bin=./out/dbg/apptetris_x11_x64_a.bin
work=$(mktemp -d)
env -u DISPLAY "$bin" --seed 7 --snapshot "$work/first.png"
env -u DISPLAY "$bin" --seed 7 --snapshot "$work/repeat.png"
cmp "$work/first.png" "$work/repeat.png" && printf 'OK\n'
```

같은 빌드와 글꼴 환경에서 두 720 × 720 PNG가 일치하면 `OK`를 출력합니다. [위 화면](#description)과 대조할 때는 첫 블록, 착지 위치와 `NEXT`를 확인합니다.

### 모델과 화면 검사하기

```sh
make -C apptetris test
make -C apptetris CONF_X11=y test-ui
make -C apptetris CONF_X11=n test-ui
```

`test`는 GUI 라이브러리 없이 게임 모델만 빌드합니다. `test-ui`는 [헤드리스 `ExWindow`](../../../../libex2/exux/README.md#디스플레이-없이-png-저장)에서 실행합니다.

## Classification

Linux와 Windows용 C++17 게임 예제입니다. `libexux`와 `libex2`를 사용합니다.

## See also

[appdemo](appdemo.md) · [appdemo2](appdemo2.md) · [extkbldr](extkbldr.md)

[ExFocusScope](../api/ExFocusScope.md) · [ExTimer::start()](../api/ExTimer.md#start) · [ExWindow::render()](../api/ExWindow.md#render)
