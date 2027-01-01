# apptetris

[English](README.en.md)

[앱 설명서](../docs/refdoc/ko/app/apptetris.md) · [API 색인](../docs/refdoc/ko/api/README.md)

apptetris는 `libexux`로 윈도우와 위젯을 만들고 키 입력을 처리합니다.
`libex2`는 부분 갱신으로 화면에서 달라진 영역만 다시 그립니다.
게임 규칙은 [TetrisGame](src/tetris.h)이 처리하고, [GameView](src/gameview.cpp)는 현재 블록과
모델이 계산한 착지 위치를 그립니다.
[일반 실행](src/main.cpp)에서는 [ExHost::runGui()](../docs/refdoc/ko/api/ExHost.md#rungui)가
시작한 GUI 스레드에서 키 입력과 낙하 타이머를 처리합니다.
`--snapshot`을 지정하면 메인 스레드에서 초기 화면을 그려 PNG로 저장합니다.

`GameView::build()`는 점수 표시용 `ExLabel`과 일시 정지·재시작용 `ExXmlButton`을 만듭니다.
두 버튼의 `ExEvent::Click` 콜백은 이벤트를 보낸 위젯을 `ExBasic&`로 받습니다.
입력 처리기와 타이머에서 상태를 바꾸고 갱신을 요청합니다.
`GameView::paint()`는 기본값 `CONF_CAIRO=n`에서 EXGL로 그립니다.
`CONF_CAIRO=y`에서는 보드 배경과 격자를 Cairo로 그립니다.
블록, 점수판과 텍스트는 두 구성 모두 EXGL로 그립니다.

## 빌드와 실행

←와 →로 블록을 옮기고 ↑로 회전합니다.
↓로 한 칸 내리거나 Space로 즉시 떨어뜨립니다.
P를 한 번 누르면 게임이 멈추고 다시 누르면 이어서 진행합니다.
R로 새 게임을 시작하고 Esc로 종료합니다.
오른쪽 아래 버튼은 마우스로 클릭하거나 Tab으로 포커스를 옮긴 뒤 Enter로 실행합니다.

### Windows

[Visual Studio 2022](../build-vs2022/extk-1.2-vs2022.sln) 또는
[Visual Studio 2026](../build-vs2026/extk-1.2-vs2026.sln) 솔루션을 열고 `apptetris`를 시작
프로젝트로 지정해주세요.
`Debug | x64` 또는 `Release | x64`를 선택하고 `F5`를 누르면 게임 윈도우가 열립니다.
디버거의 작업 디렉터리는 `extk-1.2/`입니다.

Visual Studio 2026의 디버그 실행 파일은 `build-vs2026/apptetris/x64/Debug/apptetris.exe`입니다.
Visual Studio 2022에서는 경로의 `build-vs2026`을 `build-vs2022`로 바꾸면 됩니다.
릴리스 빌드에서는 `Debug`를 `Release`로 바꾸면 됩니다.

Windows 10 버전 1903 이상에서는 기본적으로 내장 ICU를 사용합니다.
MSBuild에 `/p:CONF_CAIRO=y`를 전달하면 보드에 Cairo를 사용합니다.
[Windows 실행 예제](../docs/refdoc/ko/app/apptetris.md#windows에서-빌드하고-실행하기)에서
윈도우 없이 PNG를 저장하는 방법을 확인하면 됩니다.

### Linux

`extk-1.2/`에서 `make CONF_CAIRO=y CONF_X11=y apptetris`로 Cairo 구성을 빌드합니다.
두 구성은 같은 실행 파일명을 사용합니다.

x86-64 Linux에서 `extk-1.2/`로 이동해 실행합니다.

```sh
make -j4 CONF_X11=y apptetris
./out/dbg/apptetris_x11_x64_a.bin
```

`make -C apptetris CONF_X11=y release` 또는 `make CONF_X11=y RELEASE_BUILD=y apptetris`로
X11 릴리스를 빌드하면 `out/rel/apptetris_x11_x64_a.bin`이 생성됩니다.
두 구성의 파일명이 같으므로 `OUTDIR`를 직접 지정할 때는 디버그와 릴리스에 서로 다른 디렉터리를
사용합니다.

## 윈도우 없이 검증하기

x86-64 Linux에서 `extk-1.2/`로 이동해 실행합니다.

```sh
make -C apptetris test
make -C apptetris CONF_X11=y all test-ui
./out/dbg/apptetris_x11_x64_a.bin --seed 7 --snapshot out/apptetris.png
```

`test`는 게임 모델만 빌드합니다.
`all`은 스냅샷을 저장할 실행 파일을 빌드합니다.
`test-ui`는 헤드리스 `ExWindow`에서 입력, 크기 변경, 부분 갱신, 종료 시 수명 관리를 확인합니다.
`CONF_X11=n` 구성에서도
[PNG 저장과 테스트](../docs/refdoc/ko/app/apptetris.md#examples)를 지원합니다.
