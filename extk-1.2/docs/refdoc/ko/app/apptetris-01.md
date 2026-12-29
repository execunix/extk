# apptetris 01 · 시드로 첫 화면 재현하기

[apptetris](apptetris.md) · [앱 색인](README.md) · [English](../../en/app/apptetris-01.md)

## 개요

첫 블록이 같아도 `Space`를 누르는 시점에 따라 점수가 달라집니다. 자동 낙하가 시작되기 전에 화면을 캡처해주세요. 첫 블록과 착지 윤곽선, `NEXT`를 비교하면 난수 순서와 입력 시점이 각각 결과에 미치는 영향을 구분할 수 있습니다.

**핵심 요약**

- `--seed`로 난수 순서를 고정하고 출력 파일을 지정하면 X 서버 없이도 첫 화면을 PNG로 재현할 수 있습니다.
- 파일 출력 경로에서는 타이머 만료를 처리하지 않아 첫 블록의 높이가 일정합니다.
- `TetrisGame`은 시드로 `std::mt19937`을 초기화하고, `R`로 다시 시작하면 기존 생성기의 다음 값을 사용합니다.

## 첫 화면 두 장 비교하기

Linux x86-64의 Bash에서 `extk-1.2/`로 이동해 실행해주세요. C++17 컴파일러와 [빌드 의존성](../../../../apptetris/Makefile)이 필요합니다. X11 실행 파일을 만들지만 이 실습에는 X 서버가 필요하지 않습니다.

```sh
make -j4 CONF_X11=y apptetris
bin=./out/dbg/apptetris_x11_x64_a.bin
work=$(mktemp -d)
env -u DISPLAY "$bin" --seed 7 --snapshot "$work/first.png"
env -u DISPLAY "$bin" --seed 7 --snapshot "$work/again.png"
cmp "$work/first.png" "$work/again.png" && printf 'OK\n'
```

같은 실행 파일과 글꼴로 두 PNG가 일치하면 `OK`가 출력됩니다. 아래 Linux 예시는 맨 위 3~6열에 가로 막대가 있고 맨 아래 같은 네 칸에 윤곽선이 있습니다. 좌표는 0부터 셉니다. 오른쪽에는 노란 정사각형이 보입니다.

![시드 7로 시작한 720 × 720 화면. 하늘색 I 블록과 착지 윤곽선, NEXT의 노란 O 블록](img/apptetris-seed7.png)

## 실행 옵션이 결정하는 경로

[main.cpp](../../../../apptetris/src/main.cpp)는 인자를 왼쪽부터 검사합니다. `--seed` 값은 `std::from_chars`가 끝까지 읽은 부호 없는 32비트 십진수여야 합니다. 0도 유효합니다. 생략하면 `std::random_device`에서 시드를 얻습니다. 배포판의 Visual Studio 빌드에서는 `wmain()`이 UTF-16 인자를 먼저 UTF-8로 변환합니다.

| 단계 | 일반 실행 | `--snapshot` 지정 |
| --- | --- | --- |
| `runGame()` | [`ExHost::runGui()`](../api/ExHost.md#rungui)가 시작한 GUI 스레드에서 실행합니다. | 메인 스레드에서 바로 실행합니다. |
| `ExHost::open()` | `Resizable`로 캔버스와 윈도우를 엽니다. | `Headless`로 메모리 캔버스를 만듭니다. |
| `GameView::create()` | 글꼴, 게임 모델, 위젯, 입력과 타이머를 준비합니다. | 같은 화면 구성 과정을 거칩니다. |
| 출력 | `run()`이 이벤트 루프에 들어갑니다. | `renderPng()`로 한 번 그린 뒤 `finish()`로 종료합니다. |

[ExHost::renderPng()](../../../../libex2/exux/exhost.cpp)는 캔버스 픽셀 버퍼에서 현재 화면 크기에 맞는 영역을 `ExImage`로 참조해 PNG로 저장합니다. 이 경로에서는 타이머를 등록하더라도 루프에서 만료를 처리하지 않아 첫 블록의 높이가 일정합니다.

## 다시 시작할 때 달라지는 순서

[TetrisGame 생성자](../../../../apptetris/src/tetris.cpp)는 시드로 `std::mt19937`을 초기화한 뒤 `restart()`를 호출합니다. 이 함수는 보드와 점수를 지우고 0~6의 균등분포에서 첫 번호를 뽑습니다. `spawnPiece()`가 그 번호를 현재 블록으로 옮기고 다음 번호를 뽑습니다. 같은 번호가 연달아 나올 수 있습니다.

게임 중 `R`을 누르면 기존 난수 생성기의 다음 두 값을 사용합니다. 첫 장면을 재현하려면 프로그램을 같은 시드로 다시 실행해주세요. 표준 라이브러리가 달라지면 균등분포의 변환 방식도 달라질 수 있습니다. [모델 테스트](../../../../apptetris/tests/tetris_test.cpp)의 `testDropAndPreview()`는 같은 환경에서 생성한 두 번호를 모델과 비교합니다.

## 출력 실패 구분하기

`--seed 7x`처럼 잘못된 값을 넣거나 값을 받는 옵션을 두 번 지정하거나 값을 생략하면 앱은 사용법을 출력하고 종료 코드 1을 반환합니다. 출력 파일 인자가 `-`로 시작해도 마찬가지입니다. 출력 파일은 기존 디렉터리에 지정해주세요. 같은 이름의 파일은 덮어씁니다. 글꼴 오류라면 [GameView::create()](../../../../apptetris/src/gameview.cpp)의 `EX_FONT`와 번들 글꼴 탐색을 확인해주세요. 블록 위치는 같고 글꼴만 달라져도 PNG의 바이트 비교는 실패합니다.

## 마치며

실행 파일과 글꼴, 시드를 같게 맞춰 저장한 PNG 두 장을 비교하면 X 서버 없이도 첫 화면을 검증할 수 있습니다. `R`을 누르면 기존 난수 순서가 이어집니다. 처음부터 같은 순서로 블록이 나오게 하려면 같은 시드로 앱을 다시 실행하면 됩니다.

다음 글에서는 키보드와 버튼의 입력 경로를 살펴봅니다. 읽어 주셔서 감사합니다.

[앱 색인](README.md) · [앱 목차](apptetris.md) · [다음 · 02](apptetris-02.md)
