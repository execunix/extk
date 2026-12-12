# appdemo2

`appdemo2`는 `appdemo`의 장치 처리 구조를 바탕으로 libex2 위젯과 입력 자동화를
보여 주는 예제다. Linux에서는 X11과 프레임버퍼 백엔드를, Windows에서는 GDI 백엔드를
지원한다.

- 화면: 제목 바(시계) + 왼쪽 2단 메뉴 + 본문 페이지 3개 + 상태 바
- 입력: X11 키보드·마우스, fb0 evdev 터치, Windows 키보드·마우스
- 출력: X11 `XPutImage`, `/dev/fb0` mmap, Windows `SetDIBitsToDevice`
- 부분 갱신: 변경 영역을 다시 그린다. X11과 fb0는 그 영역을 감싸는 사각형을 복사하고,
  Windows는 GDI에 전체 캔버스를 전달한다. 애니메이션은 stage를 20Hz로 갱신한다.

[libex2 API 사용 패턴 도식](doc/README.md)에서 위젯 구성, 입력, 그리기, 타이머,
모달, 자동화가 실제 코드에서 어떻게 연결되는지 유형별로 볼 수 있다.

## 디렉터리

```
appdemo2/
  Makefile              빌드 규칙 (mkcore/config.mk, mkcore/depend.mk 사용)
  doc/                  유형별 libex2 API 사용 패턴과 흐름도
  deploy-remote-arm.sh  타깃 보드에 실행 파일과 리소스를 배포한 뒤 gdbserver 실행
  deploy-local-x86.sh   호스트에서 실행 중인 인스턴스 정리
  .vscode/              빌드 태스크, GDB 설정, IntelliSense 설정
  src/
    appdemo2.h/.cpp     앱 식별 매크로, 시그널 핸들러, 기동/종료, 실행 옵션과 명령
    env.h/.cpp          전역 환경값(Env), ini 로드/저장
    res.h/.cpp          폰트/색/이미지/문자열 리소스
    message.h/.cpp      WM_COMMAND id, 사용자 콜백 타입, 터치 보정, 입력 메시지 발행
    watch.h/.cpp        WatchApp(gui watch), X11·evdev·명령 입력 처리
    inputrecording.h/.cpp 입력 이벤트 녹화 파일과 타이머 기반 재생
    widgetcommand.h/.cpp 위젯 이름으로 활성화 및 포커스 명령 실행
    lcdout.h/.cpp       캔버스 출력과 PNG 캡처, 창 크기 변경 시 캔버스 교체
    osal/osal.h         플랫폼 헤더 묶음과 Windows용 POSIX 대체 정의
    view/
      cursorfeedback.h/.cpp 포인터 위치 표시와 타이머 페이드
      drawing.h/.cpp      공통 그리기 도우미(패널, 버튼, 메뉴 항목, 리스트 행,
                          스크롤 바, 텍스트, 게이지)
      popupdrag.h/.cpp    모달 제목 드래그와 화면 안에서의 위치 제한
      wgtbutton.h/.cpp    WgtButton (Ex_Selectable / Ex_AutoHighlight / Ex_FocusRender)
      wgtmenu.h/.cpp      WgtMenu, 표로 정의한 2단 메뉴
      wgtlist.h/.cpp      WgtList, 스크롤 가능한 리스트
      wgtlistpopup.h/.cpp WgtListPopup, 리스트를 담은 모달 대화상자
      wgtpages.h/.cpp     본문 페이지 3개 (위젯, 애니메이션, 정보)
      wgtpopup.h/.cpp     모달 메시지 상자 (ExModalBlock / ExModalUnblock)
      wgtsettings.h/.cpp 스킨과 언어를 선택하는 모달 대화상자
      wgtuseredit.h/.cpp  이름과 역할을 편집하는 모달 대화상자
      wgtuserlistpopup.h/.cpp 사용자 프로필 목록과 추가·편집·삭제
      wndmain.h/.cpp      메인 윈도우, 레이아웃, 포커스 이동, 메시지 필터/핸들러
```

`res.cpp`의 `Res::Colors` 초기화 값은 Day/Night 스킨에 사용한다. `Res::Strings` 초기화 값은
영어·한국어 메뉴, 상태 메시지, 팝업 문구, 리스트 샘플을 제공한다. 그리기와 레이블 갱신에는
현재 선택된 `res.c`와 `res.s`를 참조한다.

## 메뉴

메뉴는 코드가 아니라 `WgtMenu::entries[]` 표가 정의한다. `depth`가 1이면 바로
위 그룹의 하위 항목이고, 그룹 줄을 누르면 하위 항목이 열리거나 닫히면서 아래
줄들이 따라 움직인다. 닫힌 하위 항목은 숨김 상태라 포커스 순회에서도 빠진다.

```
Widgets        depth 0, 페이지 0
Toy Animation  depth 0, 페이지 1
About          depth 0, 페이지 2
Demos          depth 0, 그룹 (열기/닫기, 오른쪽에 삼각형 표시)
  List demo    depth 1, 모달 리스트 데모 열기
Edit users     depth 0, 사용자 프로필 열기
Settings       depth 0, 스킨과 언어 설정 열기
Quit           depth 0, 종료 확인 열기
```

항목은 윈도우를 직접 부르지 않고 메시지만 낸다(`WM_COMMAND`/`CMD_PAGE_SHOW`,
`WM_APP_SHOW`/`POPUP_LIST`·`POPUP_USER_EDIT`·`POPUP_SETTINGS`·`POPUP_QUIT_ASK`).
맨 아래 `Quit` 또는 `종료`와 정보 페이지의 종료 버튼은 같은 확인 팝업을 연다.
`widget menu/menu_7`로도 이 항목을 실행할 수 있다.

## 설정

왼쪽 `Settings` 또는 `설정` 메뉴에서 Day/Night 스킨과 English/한국어 표시 언어를 선택한다.
기본값은 Night와 English다. Save를 누르면 열려 있는 화면에 바로 적용하고 실행 디렉터리의
`appdemo2.ini`에 `ui.theme`과 `ui.language`를 저장한다. Cancel이나 Esc는 변경을 버린다.

## 위젯 데모

- **터치 영역**에서 작은 버튼 바깥의 점선 안쪽을 눌러도 입력 횟수가 올라간다.
  버튼의 배치는 `layout()`으로 정하고, `ExWidget::setSelect(ExBox)`로 터치 판정 영역을
  확장한다. `widget PageWidgets/hit_target`는 같은 활성화 콜백을 실행한다.
  [터치 영역 설정](src/view/wgtpages.cpp#L377)
- **입력 필터 설치**를 누르면 창에 임시 필터를 등록한다. 위젯 페이지에서 버튼을
  누르면 창 기준 좌표가 표시되고 해당 누름은 필터에서 처리된다. **입력 필터 해제** 또는
  Esc로 정상 입력을 복원한다. 다른 페이지로 이동하거나 팝업을 열면 필터가 자동으로
  해제된다. `widget PageWidgets/input_filter`로도 필터를 켜고 끌 수 있다.
  [필터 구현](src/view/wgtpages.cpp#L255)

## 토이 애니메이션

`Toy Animation` 또는 F2에서 태엽 로봇을 볼 수 있다. Start/Stop과 Slower/Faster 버튼으로
재생과 속도를 제어한다. 다른 페이지에서는 타이머를 멈추고, 수동 정지 상태도 기억한다.

## 사용자 편집

왼쪽 `사용자 편집` 메뉴에서 최대 100명의 프로필을 관리할 수 있다. Add로 새 프로필을
만들고, 행을 선택해 Edit 또는 Delete를 누른다. 목록의 Save가 변경 사항을
`appdemo2.ini`에 UTF-8로 저장하고, Cancel이나 Esc는 목록에서 한 변경을 모두 버린다.
기존 설정에 사용자 한 명이 있으면 목록의 첫 항목으로 불러온다. 목록의 Save를 누르면
그대로 둔 기존 프로필도 현재의 목록 형식으로 저장된다.
목록을 편집하는 동안 다른 인스턴스가 프로필을 변경하면 저장 충돌이 상태 바에 표시된다.
팝업을 다시 열면 최신 목록에서 편집을 이어갈 수 있다.

Add와 Edit는 이름·역할 편집창을 연다. 표시 이름은 영문·숫자·한글을 포함해 최대 32자를
입력할 수 있다. 역할 버튼은 Operator와 Observer 사이를 전환한다.

- **English**는 일반 영문 키보드다.
- **두벌식**은 화면 자판과 X11 키보드에서 자모를 조합한다. Shift로 된소리와 이중 모음을 입력한다.
- **천지인**은 `ㅣ`, `ㆍ`, `ㅡ`로 모음을 조합한다. 같은 자음 키를 빠르게 다시 누르면 자음이
  바뀐다. `확정`은 조합 중인 글자를 마친다. X11 키보드의 1–0도 화면 숫자 키 순서에 대응한다.

Tab과 Shift+Tab으로 필드와 버튼을 이동하고, F6으로 입력 모드를 바꾼다. Backspace는 조합 중인
자모부터 지운다. 편집창의 Save는 현재 행에 적용하고, Cancel이나 Esc는 그 행의 편집을 버린다.

## 리스트 데모

`WgtList`는 항목마다 위젯을 만들지 않는다. 보이는 줄 수(7개)만큼 행 위젯을 두고
`offset + 행 id` 번째 항목을 그린다. 스크롤은 `offset`만 바꾸고 행과 스크롤 바만
repair 하므로, 항목이 아무리 많아도 비용이 일정하다. 36개 샘플 데이터가 들어 있다.

| 입력 | 동작 |
| --- | --- |
| 행 탭 | 해당 항목 선택 |
| 행을 끌기 | 리스트 스크롤. 끈 제스처는 선택으로 처리하지 않는다 |
| 마우스 휠 | Windows·X11에서 목록 위에 포인터를 두고 한 눈금당 세 줄씩 스크롤 |
| 스크롤바 트랙 클릭 | 누른 위치로 점프 |
| 스크롤바 손잡이 끌기 | 왼쪽 버튼을 누른 상태에서 스크롤 |
| `^` / `v` 버튼 | 한 줄씩. 누르고 있으면 라이브러리 자동 반복으로 계속 |
| `v` 버튼을 누른 채 끌기 | 포인터 이동 방향으로 스크롤 |
| 위/아래, PgUp/PgDn, Home/End | 선택 이동. 선택이 화면 밖이면 따라 스크롤 |

`WgtListPopup::askModal()`은 선택한 항목의 인덱스를 돌려주고, 취소하면 -1이다.
결과는 상태 바에 표시된다.
[플랫폼별 휠 이벤트 처리](doc/08-custom-event-handler.md)

## 빌드

`extk-1.2/`에서 `make appdemo2 CONF_X11=y`로 이 프로그램을 빌드하거나,
`appdemo2/`에서 아래 명령을 실행한다. 필요한 `libex2`는 같은 백엔드와 아키텍처로 함께
빌드된다. 기본 산출물 경로는 `extk-1.2/out/`이며 `OUTDIR`로 바꿀 수 있다.

| 명령 | 산출물 | 비고 |
| --- | --- | --- |
| `make CONF_X11=y -j$(nproc)` | `out/appdemo2_x11_x64.bin` | 호스트 X11, 개발용 |
| `make -j$(nproc)` | `out/appdemo2_fb0_x64.bin` | 호스트 fb0 백엔드 |
| `make CONF_SDK=MX6 -j$(nproc)` | `out/appdemo2_fb0_arm.bin` | i.MX6, 32bit armv7 |
| `make CONF_X11=y LINK_LIBEX2_AR=n -j$(nproc)` | `out/appdemo2_x11_x64_shared.bin` | 호스트 X11, 같은 디렉터리의 `libex2_x11_x64.so`를 사용 |
| `make RELEASE_BUILD=y ...` | `..._rel.bin` | `-O2`, 일반 `dprint` 로그 제거. 명령 응답과 `dp msg`·`dp cbtrk` 추적은 지원 |
| `make release` | `..._rel.bin` | 위와 같고 strip까지 |

ARM 빌드는 SDK 환경을 먼저 적용해야 한다.

```
. /opt/fsl-imx-xwayland/5.15-kirkstone/environment-setup-cortexa9t2hf-neon-poky-linux-gnueabi
make CONF_SDK=MX6 -j$(nproc)
```

오브젝트 디렉터리와 산출물 이름 모두 `RELEASE_BUILD=y`일 때 `_rel` 접미사가 붙는다.
디버그와 릴리스를 번갈아 빌드해도 `make clean`이 필요 없고, 두 바이너리가 공존한다.
`make release`는 `RELEASE_BUILD=y`로 다시 들어가서 빌드한 뒤 strip 한다
(`mkcore/config.mk`는 목표 이름에서 `RELEASE_BUILD`를 유도하지 않는다).

### Windows 빌드

Visual Studio 솔루션을 열고 `appdemo2` 프로젝트를 빌드한다. 의존하는 `libex2`와
cairo, freetype, libpng, libz, libpixman은 솔루션 안에서 함께 빌드된다.

| 솔루션 | 도구 집합 | 산출물 |
| --- | --- | --- |
| [build-vs2022/extk-1.2-x64.sln](../build-vs2022/extk-1.2-x64.sln) | v143 (Visual Studio 2022) | `build-vs2022/appdemo2/x64/<구성>/appdemo2.exe` |
| [build-vs2026/extk-1.2-vs2026.sln](../build-vs2026/extk-1.2-vs2026.sln) | v145 (Visual Studio 2026) | `build-vs2026/appdemo2/x64/<구성>/appdemo2.exe` |

#### Visual Studio 2022에서 빌드 및 실행

1. 저장소의 [`extk-1.2/build-vs2022/extk-1.2-x64.sln`](../build-vs2022/extk-1.2-x64.sln)을 연다.
2. 도구 모음에서 `Debug | x64`를 확인한다. 솔루션 탐색기에서 `appdemo2` 프로젝트를
   오른쪽 클릭하고 **Set as Startup Project**(시작 프로젝트로 설정)를 선택한다.
3. `F7`을 눌러 솔루션을 빌드한다. **Output**(출력) 창의 **Build**(빌드) 결과를 확인한다.
4. `F5`를 눌러 **Local Windows Debugger**(로컬 Windows 디버거)로 `appdemo2`를 실행한다.

**실행 검증 (2026-12-12)** · Windows 11 Pro, Visual Studio 2022 Community 17.14, `Debug | x64`.
`F7`의 빌드 결과는 실패 0개, 최신 상태 10개였다. `F5`로 데모 창을 열어 `+` 버튼으로
카운터가 40에서 41로 바뀌는 것을 확인했다. 디버그 출력에 `wil::ResultException` 알림이
있었으며, `Alt+F4`로 창을 닫은 뒤 프로세스 종료 코드 `0`을 확인했다.

#### 명령줄 빌드

Visual Studio 2022 개발자 명령 프롬프트에서 `extk-1.2/`로 이동한 뒤 실행한다.

```bat
msbuild build-vs2022\extk-1.2-x64.sln -t:appdemo2 -p:Configuration=Debug -p:Platform=x64 -m
```

프로젝트는 `/utf-8`로 컴파일한다. 소스와 문자열 리터럴이 UTF-8이므로 이 옵션이 없으면
시스템 코드 페이지로 읽혀 한국어 문구와 괘선 문자가 깨진다.

Linux는 `--record` / `--replay` 입력 녹화·재생을 지원한다. evdev 터치와 `fb0_rotate`
출력 회전은 Linux의 fb0 빌드에서 사용한다. Windows에서 명령은 명명 파이프나
리다이렉션된 표준 입력으로 전달한다.

## 패키지 설치

`extk-1.2/`에서 `make install CONF_X11=y`를 실행하면 기존 예제와 함께 설치한다.
`appdemo2`만 설치하려면 같은 디렉터리에서 아래 명령을 실행한다.

```sh
make -C appdemo2 install CONF_X11=y
cd pkg/bin_x11_x64
./appdemo2_x11_x64.bin
```

설치 디렉터리 안의 `res/`에는 나눔고딕 두 파일과 About 이미지가 들어간다.
`LINK_LIBEX2_AR=n`으로 설치하면 실행 파일 옆에 `libex2` 공유 라이브러리도 복사한다.
`PKGDIR`로 설치 경로를 바꿀 수 있다.

## 실행

```
DISPLAY=:0 ../out/appdemo2_x11_x64.bin        # 호스트
./appdemo2_fb0_arm.bin                        # 타깃 (fb0 + evdev)
```

Windows IDE에서는 [Visual Studio 2022 실행 절차](#visual-studio-2022에서-빌드-및-실행)를
따른다. 실행 파일을 직접 부를 때는 [Windows 콘솔에서 로그 보기](#windows-콘솔에서-로그-보기)를 참고한다.

- 설정은 작업 디렉터리의 `appdemo2.ini`에 저장된다. 파일을 저장할 때 `appdemo2.ini.lock`을
  잠그고 최신 INI에 변경한 항목을 합친 뒤 임시 파일로 기존 파일을 대체한다. 변경 없이
  종료하면 기존 파일이 그대로 유지된다. 잠금과 대체는 Linux에서 `flock`과 `rename`,
  Windows에서 `LockFileEx`와 `MoveFileEx`를 사용한다. Windows에서 시작 시 INI를
  읽을 때도 같은 잠금을 사용한다.
- 명령 입력 지점은 Linux에서 FIFO `/tmp/appdemo2.fifo`, Windows에서 명명 파이프
  `\\.\pipe\appdemo2`이다. 둘 다 한 인스턴스만 이름을 차지하며, 이미 쓰고 있으면 추가
  인스턴스는 표준 입력으로만 제어한다. FIFO는 만든 인스턴스가 종료할 때 지우고, 명명
  파이프는 프로세스가 끝나면 사라진다.
- 바이너리 리소스를 따로 가지고 있지 않다. 폰트와 이미지는 `appdemo/res`를 재사용한다.
  탐색 순서는 `res`, `../res`, `../../res`, `appdemo/res`, `../appdemo/res`, `../../appdemo/res`,
  `../../../appdemo/res`이다. Linux에서는 작업 디렉터리, Windows에서는 실행 파일의
  디렉터리가 기준이므로, Windows 빌드는 `../../../../appdemo/res`와
  `../../../../../appdemo/res`도 찾는다. Linux 타깃에 배포할 때는 실행 파일 옆에 `res`를
  두고 그 디렉터리에서 실행한다.
- X11 창과 Windows 창은 크기를 바꾸면 캔버스를 새 크기로 맞추고 페이지와 열린 대화상자를
  다시 배치한다. X11에서는 화면 백버퍼도 함께 교체한다. 최소 크기는 640×360이다.
  Windows 창은 INI의 `wnd.w`·`wnd.h`가 클라이언트 영역이 되도록 테두리만큼 넓혀서 연다.
- `fb0_rotate`는 프레임버퍼 출력에만 적용된다. 같은 INI를 읽는 X11 창과 Windows 창은 창
  좌표를 사용한다.
- Windows에서 물리 키보드의 WM_CHAR는 libex2가 ANSI 창 클래스를 등록하므로 시스템 코드
  페이지의 바이트로 들어온다. 사용자 편집창의 한글은 화면 자판으로 입력한다.

ARM 디버깅은 `./deploy-remote-arm.sh <보드 IP> appdemo2_fb0_arm.bin`으로 시작한다.
스크립트는 바이너리와 `appdemo/res` 전송을 마친 뒤 기존 배포 경로의 앱과 디버거를 종료하고
새 파일을 설치한다. 다른 프로세스가 명령 FIFO를 사용 중이면 설치를 중단한다.

### Windows 콘솔에서 로그 보기

PowerShell에서 `appdemo2.exe`를 직접 실행하면 앱 창과 함께 시작 로그와 명령 응답을
실행한 콘솔에서 볼 수 있다. `Debug | x64` 빌드 후 저장소 루트에서 다음을 실행한다.
작업 디렉터리는 `appdemo2.ini`가 있는 프로젝트 폴더로 맞춘다. Visual Studio 2026으로
빌드했다면 아래 경로에서 `build-vs2022`를 `build-vs2026`으로 바꾼다.

```powershell
Set-Location .\extk-1.2\build-vs2022\appdemo2
.\x64\Debug\appdemo2.exe
```

앞서 실행한 앱을 닫고 같은 디렉터리에서 다음을 실행하면, 새 앱의 표준 입력에 명령을
전달하고 콘솔에서 `help` 응답과 `dp`의 현재 로그 설정을 확인할 수 있다.
PowerShell에서는 `cmd.exe`로 `<` 리다이렉션을 처리한다.

```powershell
@('help', 'dp', 'quit') | Set-Content -Encoding ascii stdin-test.actions
cmd.exe /d /c 'x64\Debug\appdemo2.exe < stdin-test.actions'
```

앱의 로그와 명령 응답은 콘솔에서 유니코드로 표시되고 표준 출력을 리다이렉션하면 UTF-8로
기록된다. 아래 예제는 표준 오류도 같은 파일에 모은다.

```powershell
cmd.exe /d /c 'x64\Debug\appdemo2.exe < stdin-test.actions > appdemo2.log 2>&1'
Get-Content -Encoding utf8 .\appdemo2.log
```

## 조작

| 입력 | 동작 |
| --- | --- |
| 화살표, Tab / Shift+Tab | 포커스 이동(런타임에 수집한 포커스 링) |
| Space, Enter | 포커스 위젯 활성화 |
| F1 ~ F3 | 페이지 전환 |
| F4 | 리스트 데모 열기 |
| F6 | 사용자 편집의 입력 모드 전환 |
| Home | 현재 페이지의 메뉴 항목으로 포커스 이동 |
| Esc | 열린 팝업을 닫거나 임시 입력 필터를 해제. 평소에는 종료 |
| 터치/마우스 | 버튼 누름, 길게 누르면 자동 반복 |
| 마우스 이동·클릭 / 터치 | 포인터 위치에 원을 표시한 뒤 마지막 입력에서 약 1초 안에 사라짐 |
| About 이미지 누른 채 끌기 | 이미지가 본문 영역 안에서 이동 |
| 팝업 제목 누른 채 끌기 | 팝업이 창 안에서 이동 |

대화상자가 떠 있으면 모든 키가 대화상자로 간다. 리스트 대화상자에서는 위/아래와
PgUp/PgDn, Home/End가 리스트로 간다. Enter와 Space는 포커스된 버튼을 실행하고,
Esc는 취소한다. Tab과 좌우 키는 OK와 취소 사이의 포커스를 이동한다.
팝업 패널 안에서는 뒤 화면이 약 5% 비친다.

## 명령 입력

실행 중인 앱의 명령 입력 지점 또는 실행할 앱의 표준 입력(`stdin`)으로 같은 명령을 보낼
수 있다. 명령은 줄바꿈으로 구분한다. 앱은 읽어 둔 명령을 GUI 이벤트 루프에서 한 줄씩
처리한다. 예를 들어 `click` 다음 줄에 `capture`를 보내면 클릭으로 열린 팝업이 PNG에
담긴다. 응답은 명령을 보낸 쪽이 아니라 앱의 표준 출력으로 나간다.

Linux는 FIFO를 쓴다.

```sh
echo 'page 1' > /tmp/appdemo2.fifo
printf 'page 2\ncapture about.png\nquit\n' | ../out/appdemo2_x11_x64.bin
```

Windows에서는 명명 파이프 `\\.\pipe\appdemo2`를 쓴다. 앞의 콘솔 예제와 같이
프로젝트 폴더를 작업 디렉터리로 사용한다. PowerShell 실행 정책이 스크립트 실행을
허용하면 `appdemo2ctl.ps1`로 한 연결에 여러 명령을 보낼 수 있다.

```powershell
.\appdemo2ctl.ps1 'page 1' 'capture anim.png'
```

스크립트 실행이 제한된 환경에서는 `cmd.exe`로 실행 중인 앱에 한 줄을 보내거나
표준 입력을 리다이렉션해 새 앱에 여러 줄을 보낼 수 있다. 명령 파일을 표준 입력에
직접 연결할 때는 BOM 없는 UTF-8로 저장한다.

```bat
rem 실행 중인 앱에 한 줄 보내기
echo page 1> \\.\pipe\appdemo2

rem 앞에서 만든 표준 입력 테스트 파일 실행
x64\Debug\appdemo2.exe < stdin-test.actions

rem 파이프로 새 앱에 여러 줄 보내기
(echo page 2^& echo capture about.png^& echo quit) | x64\Debug\appdemo2.exe
```

**콘솔 검증 (2026-12-12)** · Visual Studio 2022의 `Debug | x64` 빌드에서 표준 입력
파일로 보낸 `help`와 `dp` 응답을 콘솔과 `appdemo2.log`에서 확인했다. 위 `cmd.exe` 파이프
예제는 `about.png`를 저장했다. 명명 파이프로 설정 화면 열기와 캡처를 한 번에 보내는
예제는 `settings view.png`를 저장했다. 테스트한 앱은 모두 `quit`에 종료 코드 `0`을 반환했다.
[명명 파이프 캡처 예제](doc/07-command-automation.md#windows)

| 명령 | 동작 |
| --- | --- |
| `help` | 명령 목록 출력 |
| `page <n>` | 0~2번 페이지로 전환 |
| `about` | 정보 모달 대화상자 표시 |
| `list` | 리스트 데모 대화상자 표시 |
| `user` | 사용자 프로필 목록 대화상자 표시 |
| `settings` | 스킨과 언어 설정 대화상자 표시 |
| `capture <파일 경로>` | 현재 앱 창을 새 PNG 파일로 저장 |
| `enum` | 위젯 트리와 각 위젯의 기하 정보 출력 |
| `widget [activate] <경로>` | 이름으로 위젯을 찾아 활성화 |
| `widget focus <경로>` | 이름으로 위젯을 찾아 키보드 포커스 이동 |
| `key <이름>` | 합성 키 입력. up, down, left, right, tab, shift+tab, home, end, pgup, pgdn, backspace, delete, enter, space, esc, f1~f4, f6, 또는 숫자 |
| `click <x> <y>` | 합성 터치 한 번(누름 + 뗌) |
| `drag <x> <y> <x2> <y2>` | 합성 드래그. 누름 + 이동 8회 + 뗌 |
| `dp` | 현재 로그 레벨 조회 |
| `dp evt [level]` | 입력 이벤트 로그 레벨 설정 |
| `dp fps [level]` | flush(전송) 로그 레벨 설정 |
| `dp msg [level]` | 메인 창에 전달된 앱 정의 메시지와 `WM_COMMAND` 추적 레벨 설정 |
| `dp cbtrk [level]` | 뷰 콜백 추적 레벨 설정 |
| `dp <level>` | `dprint_verbose` 설정 |
| `quit` | `WM_QUIT`로 정상 종료 |
| `halt` | watch 루프 즉시 중단 |

`help`, `enum`, `dp` 조회 응답은 Debug와 Release 모두에서 출력된다.
로그 레벨의 절댓값이 `dprint_verbose` 이하이면 출력된다. `dprint_verbose`의 기본값은
Debug 3, Release 0이다. INI의 `dp_evt`, `dp_fps`, `dp_msg`, `dp_cbtrk`는 기본값 9로
기본 상세도에서는 출력되지 않는다. `dp evt`, `dp fps`, `dp msg`, `dp cbtrk`에 레벨을
생략하면 0으로 켜며, 변경한 항목은 정상 종료 시 `appdemo2.ini`에 저장된다.
`dp <level>`로 바꾼 `dprint_verbose`는 현재 실행에만 적용된다.

입력 이벤트와 flush 로그는 Debug에서, 메시지와 콜백 추적 로그는 두 빌드에서 볼 수 있다.
`dp msg 0`은 메시지 번호와 `wParam`·`lParam` 값을 기록한다. `dp cbtrk 0`은 뷰의 창 필터,
핸들러, 위젯 콜백의 함수 이름, 대상 위젯과 콜백 유형을 기록한다. 이벤트로 호출된 경우에는
수신 메시지 정보도 볼 수 있다. [명령 자동화와 로그 설정](doc/07-command-automation.md)

`key`/`click`/`drag`는 실제 입력과 같은 경로로 메시지를 넣기 때문에, 키보드도
터치 패널도 없는 보드에서 동작을 확인하거나 데모 진행을 스크립트로 만들 때 쓴다.
Windows에서도 `key`는 창의 키 처리기로 전달되고 `click`과 `drag`는 포인터 메시지 큐를 채운다.
`click`과 `drag`의 좌표는 현재 창의 클라이언트 영역 왼쪽 위를 `(0, 0)`으로 삼는다.
evdev 좌표 보정과 이동 이벤트 제한은 실제 터치 입력에 적용된다.

```
printf 'drag 362 280 362 100\n' > /tmp/appdemo2.fifo   # 리스트를 위로 훑기
printf 'key end\n'             > /tmp/appdemo2.fifo   # 마지막 항목 선택
printf 'key enter\n'           > /tmp/appdemo2.fifo   # OK
```

`enum`에 표시되는 위젯 이름을 `/`로 연결하면 경로가 된다. 위젯 트리에서 이름이
유일하면 이름만 쓸 수도 있다. 예를 들어 아래 스크립트는 설정을 열고 Day 스킨과 한국어를
선택한 뒤 저장한다. 활성화 명령은 포인터 위치와 창 크기에 관계없이 위젯의 기존 동작을
실행한다. 위젯은 현재 화면에서 보이고 활성화되어 있어야 한다. 모달 팝업이 열려 있으면
맨 앞 팝업의 위젯만 조작할 수 있다.

```sh
cat > settings.actions <<'EOF'
widget menu/menu_6
widget WgtSettings/settings_day
widget WgtSettings/settings_korean
widget WgtSettings/settings_save
EOF

cat settings.actions > /tmp/appdemo2.fifo
# 또는 새 인스턴스의 표준 입력으로 실행
../out/appdemo2_x11_x64.bin < settings.actions
```

Windows에서는 [콘솔 예제](#windows-콘솔에서-로그-보기)와 같은 프로젝트 폴더에서
PowerShell로 `settings.actions`를 만든다. 아래 명령은 ASCII 문자로 구성되어 있으므로
`-Encoding ascii`를 사용하면 표준 입력에 바로 연결할 수 있는 BOM 없는 파일이 만들어진다.

```powershell
@(
    'widget menu/menu_6'
    'widget WgtSettings/settings_day'
    'widget WgtSettings/settings_korean'
    'widget WgtSettings/settings_save'
) | Set-Content -Encoding ascii .\settings.actions
```

실행 중인 앱에는 명명 파이프로 보내고, 새 인스턴스에는 표준 입력으로 전달한다.
PowerShell 실행 정책이 `.ps1` 실행을 제한하면 `cmd.exe` 예제로 새 인스턴스를 실행한다.

```powershell
Get-Content -Encoding utf8 settings.actions | .\appdemo2ctl.ps1
# 또는 새 인스턴스의 표준 입력으로 실행
cmd.exe /d /c 'x64\Debug\appdemo2.exe < settings.actions'
```

### 명령으로 PNG 캡처

`capture`는 대기 중인 그리기를 반영하고 앱의 캔버스를 PNG로 저장한다. X11이나 Windows에서
창 크기를 바꾼 뒤에는 변경된 크기로 저장된다. 상대 경로는 작업 디렉터리를 기준으로 하고,
공백이 들어간 경로는 명령 뒤에 그대로 쓴다. 새 파일을 만들며 경로가 이미 있으면 표준
오류로 알린다. 저장되면 표준 출력에 `capture: saved <파일 경로>`가 표시된다.
[PNG 저장 구현](src/lcdout.cpp#L388)

```sh
printf '%s\n' 'widget menu/menu_6' 'capture settings view.png' > /tmp/appdemo2.fifo
printf 'page 2\ncapture about.png\nquit\n' | ../out/appdemo2_x11_x64.bin
```

## 입력 녹화와 재생

이 기능은 Linux 빌드에만 있다.

`--record FILE`로 실행하면 앱이 받은 입력을 지정한 새 파일에 계속 저장한다. X11
마우스의 왼쪽 버튼·이동·휠, 앱에 전달된 키와 문자, fb0 터치, 그리고 FIFO나 표준 입력의
`key`·`click`·`drag`로 합성한 입력이 포함된다. 파일에는 앱 창 기준 좌표와 첫 입력부터의
경과 시간이 기록된다. 기존 파일은 덮어쓰지 않는다. 녹화를 마치려면 창을 닫거나 FIFO에서
`quit`을 보내 정상 종료한다.

```sh
../out/appdemo2_x11_x64.bin --record demo.inputs
# UI에서 재현할 동작을 수행한 뒤 앱 종료
../out/appdemo2_x11_x64.bin --replay demo.inputs
```

`--replay`는 저장된 입력을 원래 순서와 간격에 맞춰 앱에 다시 전달한다. 데모 시연,
사용자 편집 절차, 팝업 드래그 같은 동작을 반복 실행하는 자동화에 쓸 수 있다.
좌표 입력을 재현할 때는 녹화와 같은 창 크기와 초기 화면 상태로 시작한다.
재생이 끝나면 결과를 확인할 수 있도록 창이 열린 상태로 남는다. 녹화에 앱을 닫는 키 입력이
들어 있으면 그 입력도 재생된다. `widget`·`page`처럼 동작을 직접 요청하는 명령은
위의 `settings.actions`처럼 별도 스크립트로 저장해 반복 실행한다.

## 반투명 위젯의 부분 갱신과 부하

appdemo2는 팝업 패널을 불투명도 95%, 패널 바깥의 어두운 배경을 55%로 합성한다.
리스트 선택 행과 About 이미지에도 알파를 적용한다. 반복 갱신의 합성 범위는 알파 값과
별개로 libex2가 계산한 변경 영역과 위젯의 가시 영역으로 제한된다.
[알파 값 초기화](src/res.cpp#L86) · [팝업 합성](src/view/drawing.cpp#L109)

1. `ExWidget::damage()`는 위젯의 가시 영역을 캔버스 갱신 영역에 합친다.
   레이아웃이나 표시 상태가 바뀌면 `ExRender`의 컬링 단계가 변경 전후 영역을 포함하고,
   위젯에 불투명 영역이 지정되어 있으면 그 뒤의 가시 영역을 제외한다.
   [ExWidget::damage](../libex2/exwidget.cpp#L506) · [ExRender 컬링](../libex2/exrender.cpp#L114) · [불투명 영역 계산](../libex2/exwidget.cpp#L577)
2. 그리기 단계는 변경 영역과 겹치지 않는 위젯의 그리기 콜백을 건너뛴다.
   `ExCairo`는 콜백에 전달된 영역의 사각형들을 `cairo_clip()`에 적용한다. 겹치는
   반투명 위젯은 그 클립 안에서만 아래 레이어와 합성된다.
   [ExRender 그리기](../libex2/exrender.cpp#L207) · [ExCairo 클립](../libex2/excairo.cpp#L1276) · [Cairo 클립 문서](https://www.cairographics.org/manual/cairo-cairo-t.html#cairo-clip)
3. Linux의 `LcdOut::onFlush()`는 변경 영역을 감싸는 사각형을 복사한다. X11에서는
   `XPutImage()`에 그 사각형을 전달한다. 위쪽 시계와 아래쪽 상태 표시가 동시에
   바뀌면 출력 사각형에는 두 영역 사이도 포함된다. Windows의 `ExWindow::onExFlush()`에서는
   그리기를 마친 빈 갱신 영역으로 GDI 클립을 요청하고, `SetDIBitsToDevice()`에는 전체
   캔버스 크기를 전달한다. Windows의 `dp fps` 로그는 그리기를 마친 뒤 남아 있는
   변경 영역의 경계를 표시한다.
   [Linux 출력 클립](src/lcdout.cpp#L195) · [X11 전송](src/lcdout.cpp#L54) · [시계 갱신](src/view/wndmain.cpp#L205) · [Windows 출력](../libex2/exwindow.cpp#L367)

팝업을 열거나 닫을 때는 창 전체에 걸친 어두운 배경도 바뀐다. 제목을 끌 때는 현재
구현이 창 전체 크기의 팝업 위젯을 다시 배치하므로 전체 화면이 갱신될 수 있다. X11
노출 이벤트에서는 준비된 마지막 프레임을 전체 전송하는 경로도 있다.
[팝업 레이아웃](src/view/wndmain.cpp#L163) · [제목 드래그](src/view/popupdrag.cpp#L89) · [X11 노출 처리](src/lcdout.cpp#L71)

### X11 갱신 면적 측정

두 X11 측정은 extk 배포 저장소에 추가하기 전의 appdemo2에서 수행했다.
커서 표시 기능을 추가하기 전의 Night 스킨 디버그 빌드를 별도 Xvfb에서
1142×622(710,324픽셀)로 실행했다.
임시 빌드의 `ExRender::render()`에서 그리기 직전 갱신 영역의 겹치지 않는 사각형 면적을
합산했고, `dp fps 0` 로그의 `onFlush: clip` 너비와 높이를 곱해 전송 면적을 구했다.
표의 면적은 한 번의 갱신 기준이다. 디버그 빌드에서 FIFO 또는 표준 입력에 `dp fps 0`을
보내면 전송 사각형을 재확인할 수 있다.
[갱신 영역 계측 위치](../libex2/exrender.cpp#L249)

| 동작 | 그리기 갱신 영역 | X11 전송 사각형 |
| --- | ---: | ---: |
| 대기 중 시계·상태 표시 갱신, 설정 팝업을 띄워 둔 상태에서도 동일 | 17,200 px (2.42%) | 280×622 (24.52%) |
| 설정의 Day 버튼 위로 포인터 이동 | 6,400 px (0.90%) | 160×40 (0.90%) |
| 반투명 리스트 팝업에서 휠 한 번 | 106,776 px (15.03%) | 476×231 (15.48%) |
| 토이 애니메이션 단독 프레임 | 339,648 px (47.82%) | 928×366 (47.82%) |
| 설정 열기·닫기 및 제목 드래그 중 위치 변경 | 710,324 px (100%) | 1142×622 (100%) |

팝업 대기 중에는 2.2초 동안 시계·상태 표시 갱신이 두 번 발생했다. 애니메이션의
2.2초 관측 구간에는 stage만 갱신한 프레임이 43회 있었고, 시계와 같은 프레임에서
갱신됐을 때는 합집합이 50.24%, 전송 경계가 83.71%로 커졌다. 팝업 제목을 60ms
간격으로 이동한 네 지점에서는 각각 전체 화면을 갱신했다.
[토이 애니메이션 타이머](src/view/wgtpages.cpp#L594) · [전송 클립 로그](src/lcdout.cpp#L220)

### X11 CPU 사용률 비교

`xmtlinux5`의 Ryzen 5 7535U(x86-64)에서 Cairo 1.18.0을 사용하는 appdemo2
디버그 빌드(`-O0`)를 실행했다. Xvfb 21.1.12의 화면은 1024×768×24, 앱 창은
960×600이었다. 팝업 대기는 `settings`, 애니메이션은
`page 1`, 애니메이션 위 팝업은 `page 1` 다음 `settings`로 재현했다. 장면을 바꾸고
0.8초 후부터 5초씩 세 번 측정했다. 전송은 `XPutImage()` 호출의 너비와 높이를 기록했다.
CPU 사용률은 각 프로세스의 `/proc/<PID>/task/<TID>/schedstat` 실행 시간 증가분을
스레드별로 합산해 경과 시간으로 나눴다. 논리 CPU 한 개가 100%다.

| 장면 및 갱신 방식 | 앱 CPU 중앙값 | Xvfb CPU 중앙값 | 두 프로세스 합계 중앙값 (최소–최대) | 평균 전송 면적 |
| --- | ---: | ---: | ---: | ---: |
| 95% 설정 팝업 대기 | 0.11% | 0.06% | 0.18% (0.16–0.18%) | 29.17% |
| 토이 애니메이션, 팝업 닫힘 | 3.49% | 1.62% | 5.11% (5.11–5.13%) | 43.82% |
| 애니메이션 위 95% 설정 팝업, 부분 갱신 | 4.57% | 1.59% | 6.15% (5.86–6.32%) | 43.82% |
| 애니메이션 위 100% 설정 패널, 부분 갱신 | 4.48% | 1.60% | 6.03% (5.98–6.17%) | 43.82% |
| 애니메이션 위 95% 설정 팝업, 매 애니메이션 틱에 전체 갱신 | 7.01% | 2.83% | 9.84% (9.81–9.90%) | 96.63% |

100% 패널 대조군은 `modal_pane.a`만 바꿨으며 패널 바깥의 어두운 배경은 55%를
유지했다. 전체 갱신 대조군은 애니메이션 타이머의 `stage.damage()`를
`getWindow()->damage()`로 바꿨다. 애니메이션 장면은 각 5초 동안 105회 전송했다.
전체 갱신 대조군의 전송 중 100회가 창 전체였다.
[패널 알파 설정](src/res.cpp#L88) · [타이머의 갱신 범위](src/view/wgtpages.cpp#L597)

95% 패널을 띄운 동일한 애니메이션에서 부분 갱신은 전체 갱신 대조군보다 평균 전송
면적을 약 55%, 앱과 Xvfb의 CPU 사용률 합계를 약 37% 줄였다. 부분 갱신에서는 패널의
95%와 100% 불투명도에서 전송 면적이 같았고 CPU 사용률의 반복 측정 범위가 겹쳤다.
CPU 비교 수치는 위 X11 환경의 앱과 Xvfb 프로세스에 해당한다. fb0의 변경 영역 복사는
같은 출력 경로에서 확인할 수 있다.
[fb0 출력 클립](src/lcdout.cpp#L235)

## 참고한 libex2 패턴

- `ExDrawFunc(this, &C::onDraw)` — `C`는 `ExWgtRes` 파생이어야 하고, 한 번의 그리기에
  `ExCairo`를 하나만 만든다(생성자가 `cairo_save`, 소멸자가 `cairo_restore`).
- `addListener(this, &C::m, type)` — `uint32 m(W*, ExCbInfo*)` 모양. 반환값은
  `Ex_Continue`, `Ex_Break`, `Ex_Remove`를 조합한다.
- `addFilter` / `addHandler` — 윈도우 단위 메시지 처리. `WM_SIZE`는 크기가 바뀔 때만
  레이아웃을 돌리므로, 최초 레이아웃은 `WM_CREATE` 필터에서 `window->layout(rc)`를
  호출하고 `Ex_Break | Ex_Remove`를 반환해 스스로 빠진다.
- `Ex_CbButRepeat`에서는 `cbinfo->exmsg`가 이미 사라진 메시지를 가리킨다. 역참조하지 않는다.
- Linux의 `flushFunc`에서는 `render()` 전에 갱신 필요 여부를 판단하고(`updateRgn` 비었는지 +
  `Ex_Rebuild | Ex_Exposed | Ex_Damaged`), `render()` 후에 `updateRgn->extent`로
  잘라서 전송한다. 컬링이 영역을 넓힐 수 있고, 그리기가 끝나면 박스 수만 0이 된다.
- X11 이벤트는 메인 윈도우를 만든 뒤 같은 `WatchApp`에 등록한다. `Expose`는
  `WM_PAINT`로 보내고, `paintFunc`는 마지막 프레임을 재전송한다.
- 입력 메시지는 필드를 채운 뒤 `ExEmitMessage(&em)`로 발행한다. 큐가 메시지를
  복사하고 GUI watch를 깨운다. evdev는 원시 좌표와 접촉 상태를 유지하고
  `SYN_REPORT`에서 보정된 메시지를 발행한다.
- `ExTimer::init(nullptr, this, &C::onTimer)`의 `nullptr`은 `exWatchLast`,
  즉 `ExInitProcess`가 지정한 gui watch를 뜻한다.
- 리스트 행과 스크롤 바는 `Ex_CbButPress`에서 `setCapture()`를 사용한다.
  포인터가 행 밖으로 나가도 같은 위젯이 이동과 릴리스를 받고, 릴리스에서 capture를 해제한다.
- 모달 제목 드래그도 포인터 capture를 사용한다. 이동할 때 패널과 자식 위젯의 배치를
  함께 갱신하고 창 크기가 바뀌면 위치를 다시 제한한다.
- 커서 표시는 포인터 메시지를 읽은 뒤 원래 처리로 넘긴다. `ExTimer`로 약 650ms 유지한
  뒤 약 350ms 동안 알파를 줄인다. 위치 이동에는 `setPos()`, 페이드에는 표시 위젯의
  `damage()`를 쓴다.
- 위젯 페이지의 임시 입력 필터는 `ExWindow::addFilter()`로 설치하고
  `removeFilter()`로 해제한다. 녹화와 커서 표시가 입력을 먼저 관찰한다.
- 스크롤 바의 thumb 위치는 `scrollThumbRect()` 한 곳에서만 계산하고, 그리기와
  끌기 계산이 그것을 함께 쓴다. 두 계산이 어긋나면 thumb가 손가락에서 달아난다.
