# apptetris

[앱 설명서](../docs/refdoc/ko/app/apptetris.md) · [API 색인](../docs/refdoc/ko/api/README.md)

`libextk`의 윈도우, 키 입력, 위젯과 `libex2`의 부분 갱신을 사용하는 게임 예제입니다.
게임 규칙은 [TetrisGame](src/tetris.h)에 있고, [GameView](src/gameview.cpp)는 모델이 제공하는 현재
블록과 착지 위치를 그립니다.

## 빌드와 실행

방향키로 이동·회전하고 Space로 즉시 떨어뜨립니다.
P는 일시 정지와 재개, R은 재시작, Esc는 종료입니다.
오른쪽 아래 버튼은 마우스 또는 Tab과 Enter로 선택하고 실행합니다.

### Windows

[Visual Studio 2022](../build-vs2022/extk-1.2-x64.sln) 또는
[Visual Studio 2026](../build-vs2026/extk-1.2-vs2026.sln) 솔루션을 열고 `apptetris`를 시작
프로젝트로 지정해주세요.
`Debug | x64` 또는 `Release | x64`를 선택하고 `F5`를 누르면 게임 윈도우가 열립니다.
디버거의 작업 디렉터리는 `extk-1.2`입니다.

Visual Studio 2026의 디버그 실행 파일은 `build-vs2026/apptetris/x64/Debug/apptetris.exe`입니다.
Visual Studio 2022는 `build-vs2022`, 릴리스 구성은 `Release` 폴더를 사용합니다.

기본 구성은 Windows 10 버전 1903 이상에서 내장 ICU와 Cairo를 사용합니다.
[Windows 실행 예제](../docs/refdoc/ko/app/apptetris.md#windows에서-빌드하고-실행하기)에서 HarfBuzz
선택 방법과 윈도우 없이 PNG를 저장하는 명령을 확인하면 됩니다.

### Linux

Linux x86-64에서 `extk-1.2`를 기준으로 실행합니다.

```sh
make -j4 CONF_X11=y apptetris
./out/dbg/apptetris_x11_x64_a.bin
```

`make -C apptetris release` 또는 `make RELEASE_BUILD=y apptetris`로 X11 릴리스를 빌드하면
`out/rel/apptetris_x11_x64_a.bin`이 생성됩니다.
두 구성의 파일명이 같으므로 `OUTDIR`를 직접 지정할 때는 디버그와 릴리스에 서로 다른 디렉터리를
사용합니다.

## 윈도우 없이 검증하기

Linux x86-64에서 `extk-1.2`를 기준으로 실행합니다.

```sh
make -C apptetris test
make -C apptetris CONF_X11=y test-ui
./out/dbg/apptetris_x11_x64_a.bin --seed 7 --snapshot out/apptetris.png
```

`test`는 게임 모델만 빌드합니다.
`test-ui`는 헤드리스 `ExWindow`에서 입력, 크기 변경, 부분 갱신, 종료 시 수명 관리를 확인합니다.
`CONF_X11=n` 구성에서는 [PNG 저장과 테스트](../docs/refdoc/ko/app/apptetris.md#examples)를 사용할 수
있습니다.
