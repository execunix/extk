# [appdemo2-07] 리소스와 타이머

[전체 목록](README.md) · [게시글 14](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=14)

## 개요

설정에서 **한국어**를 고르고 저장하면 왼쪽 메뉴와 버튼의 글자가 함께 바뀝니다.
그 상태에서 **F2**를 누르면 태엽 로봇이 움직이고, 마우스를 잠시 멈추면 포인터를 따라오던
원이 서서히 사라집니다. 이 글에서는 화면이 참조하는 자원을 언제 바꾸는지, 각 동작에
맞는 타이머를 어떻게 예약하고 해제하는지 살펴보겠습니다.

**핵심 요약**

- `Env`는 사용자 설정과 장치 값을, `Res`는 색상·문자열·글꼴·이미지처럼 그리기 함수가 쓰는 자원을 담습니다.
- 설정 팝업은 `draft`를 편집하다가 저장할 때만 반영하고, `saveEnv()`는 잠금 후 다시 읽은 최신 값과 비교해 다른 인스턴스의 변경을 보존합니다.
- 시계 타이머는 1초, 로봇 타이머는 50ms 주기로 실행되고, 커서 표시는 마지막 입력 시각을 기준으로 단발 타이머를 다시 예약합니다.

## 1. 실행 설정과 그리기 자원 구분하기

[`Env`](../../../appdemo2/src/env.h)에는 사용자가 고른 설정과 장치에서 읽은 값이 들어갑니다.
[`Res`](../../../appdemo2/src/res.h)에는 위젯의 그리기 함수가 사용하는 색상, 문자열, 글꼴, 이미지가 들어갑니다.
예를 들어 `env.ui.language`를 읽으면 선택한 언어를 알 수 있고,
`res.s.menu_animation`을 읽으면 그 언어의 메뉴 문구를 얻습니다.

![시작 시 INI를 읽고 글꼴과 이미지를 불러온 뒤 위젯이 공용 자원을 사용하고, 종료 시 위젯·캔버스와 글꼴·이미지 자원을 정리하는 순서](img/appdemo2-07-01-resources.svg)

[`app_main_proc()`](../../../appdemo2/src/appdemo2.cpp)는 `initEnv()`와 `initRes()`를 순서대로 호출합니다.
[장치 초기화가 끝나면](../../../appdemo2/src/appdemo2.cpp) [`beginEnvSession()`](../../../appdemo2/src/env.cpp)이
저장 대상 설정의 기준값을 다시 기록합니다.
이렇게 하면 장치에서 처음 읽어 온 크기와 실행 중 사용자가 바꾼 크기를 구분할 수 있습니다.

| 보관 위치 | 예시 | 읽거나 바꾸는 시점 |
| --- | --- | --- |
| `env.ui` | `theme`, `language` | [기본값](../../../appdemo2/src/env.h)은 야간·영어입니다. [INI를 읽거나](../../../appdemo2/src/env.cpp) 설정을 저장할 때 바뀝니다. |
| `env.users` | 이름과 역할을 담은 사용자 프로필 | [사용자 리스트뷰](../../../appdemo2/src/view/wndmain.cpp)에서 저장을 누르면 파일에 반영합니다. |
| `env.flush_count`, `env.gui_tick` | 갱신 횟수, 마지막 갱신까지의 실행 시간 | 출력할 때 갱신하고 [상태 바](../../../appdemo2/src/view/wndmain.cpp)에서 읽습니다. INI에 기록하지 않습니다. |
| `res.c`, `res.s` | 강조색, 메뉴 문구, 상태 표시 형식 | 설정을 적용할 때 [색상표와 문자열 표를 교체](../../../appdemo2/src/res.cpp)합니다. |
| `res.f`, `res.i` | 나눔고딕 일반체·굵은체, 정보 화면의 로고 | [시작할 때 로드](../../../appdemo2/src/res.cpp)하고 여러 위젯이 재사용합니다. |

### 글꼴과 이미지를 어디에서 찾을까요?

[작업 디렉터리](../../../appdemo2/src/env.cpp)를 기준으로
[`find_res_path()`](../../../appdemo2/src/res.cpp)가 아래 후보를 차례로 검사합니다.

| 순서 | 경로 후보 |
| --- | --- |
| 1. 패키지와 상위 디렉터리 | `res` → `../res` → `../../res` |
| 2. 기존 예제의 리소스 | `appdemo/res` → `../appdemo/res` → `../../appdemo/res` → `../../../appdemo/res` |

- **Linux**에서는 위 경로에 리소스가 없으면 `/proc/self/exe`에서 구한 실행 파일 디렉터리를 기준으로 `res`와 `../../appdemo/res`를 확인합니다.
- **Windows**에서는 위 표의 마지막 후보 다음에 `../../../../appdemo/res`와 `../../../../../appdemo/res`도 확인합니다. 작업 디렉터리에서 찾지 못하면 `etExeDir()`로 구한 실행 파일 디렉터리를 기준으로 같은 순서로 다시 검색합니다.

처음 발견한 디렉터리를 `res.path`에 보관합니다. 그 안에 개별 파일이 빠져 있어도
다음 후보로 넘어가지 않습니다. `initRes()`의 반환값은 디렉터리를 찾았는지 알려 주며,
글꼴과 이미지는 각 객체의 로드 상태를 확인해야 합니다.
[`initRes()`](../../../appdemo2/src/res.cpp)는 디렉터리를 찾지 못해도 `applyUiSettings(env.ui)`로 색상표와 문자열을 준비합니다.

- **글꼴**은 `ExCairo::Face::initFtLib()` 호출 후 `font/NanumGothic.ttf`와
  `font/NanumGothicBold.ttf`에서 읽습니다. [`drawText()`](../../../appdemo2/src/view/drawing.cpp)는
  일반체와 굵은체 중 하나를 선택합니다. 글꼴 객체의 `crf`가 비어 있으면 Cairo가 기본 글꼴을 사용합니다.
  한글이 네모로 표시될 때는 정보 화면의 리소스 경로와 두 파일을 먼저 확인해주세요.
- **이미지**는 `ExImage::load()`로 `img/S01051.PNG`를 읽습니다.
  [정보 페이지](../../../appdemo2/src/view/wgtpages.cpp)는 이미지 위젯이 보이고 `res.i.logo.crs`가 유효할 때
  배치한 사각형에 맞춰 표면을 확대하거나 축소해 그립니다.

설정 파일 `./appdemo2.ini`는 **작업 디렉터리**에 둡니다.

### 한글의 폭과 위치를 결정하는 설정

[`drawText()`](../../../appdemo2/src/view/drawing.cpp)는 글꼴을 선택한 뒤 [`EtTextLayout::shape()`](../../refdoc/ko/api/EtTextLayout.md#shape)로 글자를 배치하고 `align()`으로 시작 위치를 구한 다음 `draw()`로 그립니다.
[사용자 이름 입력란](../../../appdemo2/src/view/wgtuseredit.cpp)에서도 같은 배치 결과를 사용해 커서 위치를 계산합니다.

- **배포판의 Visual Studio 기본 구성**은 Windows 내장 ICU로 글자 경계를 구하고 글자마다 NFC 정규화를 적용한 뒤 Cairo로 배치합니다.
- **Linux·i.MX8·MSYS2 MINGW64**와 **HarfBuzz를 켠 Visual Studio 구성**은 FreeType 글꼴을 선택하면 HarfBuzz로 배치합니다. FreeType 이외의 글꼴에는 Cairo를 사용합니다.

같은 글꼴이라도 커닝이나 결합 부호의 위치가 달라질 수 있습니다. 두 환경에서 화면을 비교할 때는 [빌드 설정](appdemo2-01.md#windows에서-시작하기)과 실제로 읽은 글꼴을 함께 확인해주세요.

## 2. 설정을 저장하고 화면에 반영하기

### 팝업의 선택값이 화면에 적용되는 시점

[`WgtSettings::askModal()`](../../../appdemo2/src/view/wgtsettings.cpp)은 기존 설정을 `draft`에 복사합니다.
주간·야간이나 언어 버튼을 누르면 팝업 안에서 선택 표시가 바뀝니다. 저장을 누르면 편집한 값이
호출자에게 전달됩니다. 취소나 Esc를 선택하면 이전 설정으로 돌아갑니다.

![설정 편집을 취소하거나 저장한 뒤 변경 여부를 검사하고, 최신 INI 병합과 파일 교체에 성공하면 화면에 적용하고 실패하거나 충돌하면 값을 복구하는 흐름](img/appdemo2-07-02-settings.svg)

[`WndMain::showSettings()`](../../../appdemo2/src/view/wndmain.cpp)는 이전 `env.ui`를 보관해 두고
저장에 실패하면 그 값으로 복구합니다. 저장에 성공한 뒤에 다음 코드가 실행됩니다. 스킨이 바뀌면 새 팔레트에 맞춰 배치와 불투명 영역을 다시 계산합니다.

```cpp
applyUiSettings(env.ui);
(void)setTitle(res.s.title);
if (env.ui.theme != previous.theme) {
    ExRect bounds(area);
    (void)layout(bounds);
}
pageWidgets.refreshStrings();
pageAnim.refreshStrings();
pageAbout.refreshStrings();
setStatus(res.s.settings_saved);
(void)damage();
```

`applyUiSettings()`가 [색상표](../../../appdemo2/src/res.cpp)와 [언어별 문구](../../../appdemo2/src/res.cpp)를 다시 만들면,
`setTitle()`이 선택한 언어로 윈도우 제목을 갱신합니다. [메뉴](../../../appdemo2/src/view/wgtmenu.cpp)는 다음에 그릴 때 `res.s.*e.label`로 새 문자열을 읽습니다.
[`EtButton::setText()`](../../../libextk/etbutton.cpp)는 문구를 버튼의 `label`에 복사합니다.
그래서 각 페이지의 `refreshStrings()`가 이미 만든 버튼에 새 문구를 넣어야 합니다.
[로봇 페이지](../../../appdemo2/src/view/wgtpages.cpp)는 재생 상태까지 확인해 ‘시작’과 ‘정지’ 중 하나를 표시합니다.

### 두 인스턴스에서 같은 INI를 수정할 때

[`saveEnv()`](../../../appdemo2/src/env.cpp)는 이 인스턴스가 마지막으로 기록한 기준값 `saved_local`,
지금 화면의 설정 `current`, 잠금을 얻고 파일에서 다시 읽은 `latest`를 비교합니다.
잠금은 두 프로세스가 파일을 동시에 쓰는 일을 막고, 세 값의 비교는 어느 항목을 반영할지 결정합니다.

| 상황 | 파일과 화면에 일어나는 변화 |
| --- | --- |
| 일반 저장 `ChangesOnly`에서 변경 없음 | 잠금이나 파일 쓰기를 건너뛰고 `Saved`를 반환합니다. |
| 한 인스턴스는 스킨, 다른 인스턴스는 언어를 변경 | 각각 변경한 항목만 최신 파일에 반영합니다. 이미 열린 다른 윈도우의 표시를 자동으로 바꾸지는 않습니다. |
| 사용자 리스트뷰에서 변경 없이 저장 `ConfirmUserList` | 최신 사용자 데이터를 현재 INI 형식으로 기록하고 이 인스턴스에도 반영합니다. |
| 두 인스턴스가 같은 사용자 데이터를 서로 다르게 수정 | 뒤에 저장하는 쪽에 `UserConflict`를 반환하고 최신 사용자 데이터를 메모리에 불러옵니다. |
| 파일 잠금·읽기·쓰기·교체 실패 | `Error`를 반환합니다. 설정 또는 사용자 데이터를 편집 전 상태로 복구하고 상태 바에 실패를 표시합니다. |

예를 들어 두 윈도우에서 같은 사용자를 편집하고, 첫 윈도우에서 이름을 바꾸고 둘째 윈도우에서 역할을 바꿨다고 가정해보면 됩니다.
[사용자 데이터 비교](../../../appdemo2/src/env.cpp)는 이름, 역할, 행 순서를 포함한 **전체 사용자 데이터**를 기준으로 합니다.
첫 윈도우가 저장한 뒤 둘째 윈도우가 저장하면 두 변경이 서로 다른 필드에 있어도
[충돌로 처리](../../../appdemo2/src/env.cpp)합니다. 둘째 윈도우에서 사용자 리스트뷰를 다시 열고 최신 내용에 변경을 적용해주세요.
두 윈도우의 편집 결과가 같으면 이 충돌 조건에 해당하지 않습니다.

저장 시 [EnvFileLock](../../../appdemo2/src/env.cpp)이 Linux에서는 `flock()`, Windows에서는 `LockFileEx()`로 `appdemo2.ini.lock`을 잠급니다.
`writeEnv()`는 프로세스 ID가 들어간 임시 파일을 작성하고 닫은 뒤 각각 `rename()`과 `MoveFileExW()`로 파일을 교체합니다.
INI를 직접 편집할 때는 저장 시 앱이 관리하는 항목만 다시 기록하므로 주석이나 별도 키가 사라질 수 있습니다.

## 3. GUI 루프에 타이머 연결하기

[`WndMain::start()`](../../../appdemo2/src/view/wndmain.cpp)에서 시계가 처음 표시되는 순서를 살펴보면 됩니다.

```cpp
clockTimer.initBound(nullptr, this, &WndMain::onClock);
(void)onClock(nullptr, nullptr);
clockTimer.start(1000U, 1000U);
```

`initBound()`는 콜백을 연결하고 윈도우의 수명에 맞춰 타이머를 관리합니다. 두 번째 줄은 첫 화면에 현재 시각을 표시하려고 직접 호출한 코드입니다.
세 번째 줄의 `start(1000, 1000)`이 첫 타이머 호출과 이후 반복을 각각 1초 간격으로 예약합니다.

첫 번째 인자에 `nullptr`을 전달하면 [`ExTimer::setup()`](../../../libex2/extimer.h)이
`exWatchLast`를 선택합니다. appdemo2에서는 [`ExInitProcess()`](../../../libex2/exthread.cpp)가
`exWatchLast`와 `exWatchDisp`에 같은 GUI Watch를 지정합니다.
따라서 시계 콜백이 GUI 스레드에서 위젯에 직접 갱신을 요청할 수 있습니다.

| API 또는 반환값 | 의미 | appdemo2에서의 사용 |
| --- | --- | --- |
| `initBound(watch, owner, callback)` | 소유 위젯의 수명과 연동합니다. | 시계는 메인 윈도우, 로봇은 애니메이션 페이지가 파괴되면 멈춥니다. |
| `initBound(watch, life, receiver, callback)` | 콜백을 받는 객체와 타이머의 수명을 결정하는 객체를 따로 지정합니다. | [커서](../../../appdemo2/src/view/cursorfeedback.cpp)는 `exWatchDisp`에서 실행하고 `window.lifetime()`에 맞춰 멈춥니다. |
| `init(watch, receiver, callback)` | 실행할 watch와 콜백을 지정합니다. | [대기 명령 타이머](../../../appdemo2/src/watch.cpp)는 `WatchApp::on_pending_command`를 호출합니다. |
| [`start(initial, repeat)`](../../../libex2/extimer.cpp) | 처음 기다릴 시간과 이후 주기를 밀리초로 받습니다. 기존 예약이 있으면 교체합니다. | 로봇은 `start(50, 50)`을 사용합니다. |
| `start(initial)` | 반복값이 0인 단발 예약입니다. | 커서 콜백이 다음 표시 시각에 맞춰 스스로 재예약합니다. |
| `Ex_Continue` | 반복 주기가 있고 콜백에서 중지하거나 다시 예약하지 않았으면 다음 호출을 예약합니다. | 시계와 로봇이 주기적으로 실행됩니다. |
| `Ex_Break`, `Ex_Remove` | [타이머 실행기](../../../libex2/extimer.cpp)가 자동 반복을 생략합니다. | 대기 명령을 모두 처리하면 `Ex_Break`를 반환합니다. |
| [`stop()`과 `fini()`](../../../libex2/extimer.cpp) | `stop()`은 대기 중인 예약을 지웁니다. `fini()`는 watch 연결까지 해제합니다. | 페이지 이동 시 로봇을 멈추고, 윈도우 파괴 시 커서 타이머를 정리합니다. |

[GUI 루프](../../../libex2/exwatch.cpp)는 메시지, 만료된 타이머, 화면 출력 순으로 실행합니다.
콜백이 오래 걸리면 다음 입력과 출력도 늦어지므로 타이머 주기는 보장된 간격이 아니라 목표 간격으로 이해해주세요.
반복 콜백 안에서 자동 재예약을 끝낼 때는 `Ex_Break`를 반환할 수 있습니다.
콜백 안에서 `stop()`을 호출해도 [타이머 실행기](../../../libex2/extimer.cpp)가 자동 재예약을 취소합니다. 이때 `Ex_Continue`를 반환해도 멈춘 예약은 되살아나지 않습니다.

## 4. 같은 1초를 세 가지 방식으로 사용하기

![시계는 1초마다 숫자를 바꾸고 로봇은 50ms 간격으로 움직이며, 커서는 마지막 입력 후 650ms를 유지하고 약 350ms 동안 사라지는 시간축](img/appdemo2-07-03-timers.svg)

시계와 로봇은 일정한 간격으로 동작합니다. 커서는 입력이 들어올 때마다 기준 시각을 바꾸고,
표시를 끝내면 다음 입력까지 예약을 쉬어도 됩니다.

| 대상 | 예약과 기준 시각 | 콜백에서 바꾸는 것 |
| --- | --- | --- |
| [시계](../../../appdemo2/src/view/wndmain.cpp) | 1000ms 주기로 `time()`을 읽습니다. | 현재 시각을 표시하고 제목 바와 상태 바의 오른쪽만 `damage(ExBox)`로 갱신합니다. |
| [태엽 로봇](../../../appdemo2/src/view/wgtpages.cpp) | 실행 중 50ms마다 위상을 한 단계 진행합니다. | `robot.present()`로 완성된 프레임을 표시하고 다음 자세를 요청합니다. |
| [커서 표시](../../../appdemo2/src/view/cursorfeedback.cpp) | 마지막 입력 시각을 기준으로 다음 단발 예약을 계산합니다. | 이동 시 `setPos()`, 불투명도 변경 시 `damage()`, 만료 시 `setVisible(false)`를 호출합니다. |

### 로봇의 속도를 바꾸면 어떤 값이 바뀔까요?

![야간 스킨의 한국어 장난감 애니메이션 화면에서 태엽 로봇이 20Hz로 틱당 6도씩 움직이고 무대 아래에 정지·느리게·빠르게 버튼이 배치된 모습](img/appdemo2-07-04-animation.png)

무대 위의 ‘재생 중, 20 Hz에서 틱당 6도’는 타이머의 목표 주기와 한 번 호출될 때마다 더할 각도를 나타냅니다.
[50ms로 예약한 타이머](../../../appdemo2/src/view/wgtpages.cpp)가 [`WgtPageAnim::onTimer()`](../../../appdemo2/src/view/wgtpages.cpp)를
호출할 때마다 위상을 한 단계 진행합니다.

위상은 `phase = (phase + step) % 360`으로 계산합니다.
[초깃값](../../../appdemo2/src/view/wgtpages.cpp)인 `step = 6`에서는 60회 호출되면 위상이 한 바퀴 돌아옵니다.
50ms 간격이 유지된다면 약 3초입니다. [빠르게·느리게 버튼](../../../appdemo2/src/view/wgtpages.cpp)은
`step`을 1~30도 범위에서 바꿉니다. 타이머 간격은 50ms로 유지됩니다.

### 로봇을 그리는 스레드와 표시하는 스레드

F2를 누른 뒤 `enum` 명령으로 `PageAnim/stage/robot`을 찾아보면 됩니다.
무대인 `stage`는 배경과 바닥선을 그립니다. 자식인 [EtSurface](../../../libextk/etsurface.h)는
투명한 이미지에 그린 로봇과 그림자를 그 위에 합성합니다.

1. GUI 스레드에서 [prepareFrame()](../../../appdemo2/src/view/wgtpages.cpp)이 다음 위상의 위치, 배율, 색상 값을 복사합니다.
   재생 속도나 스킨, 윈도우 크기가 바뀌면 가장 최근 요청만 남깁니다.
2. 작업 스레드의 [RobotWorker](../../../appdemo2/src/view/wgtpages.cpp)는 `EtSurface::Producer`로
   [publish()](../../../libextk/etsurface.cpp)를 호출합니다. 콜백 안에서만 빌린 이미지에 그리며 위젯이나 전역 리소스에는 접근하지 않습니다.
3. GUI 스레드의 타이머가 완성된 프레임을 `robot.present()`로 표시하고 위치를 조절합니다.
   [이전 위치와 새 위치](appdemo2-06.md)를 함께 갱신하므로 로봇이 지나간 자리에 잔상이 남지 않습니다.
4. 첫 화면이나 스킨·크기 변경 직후에는 무대에 직접 그립니다. 다음 프레임이 늦어도 타이머가 작업 완료를 기다리지 않고
   같은 자세를 직접 그립니다. 이때에도 [PNG 캡처](appdemo2-09.md)에 현재 자세가 담깁니다.

[페이지 전환](../../../appdemo2/src/view/wndmain.cpp)은 `setRunning(index == 1)`로 애니메이션 페이지의 표시 여부를 전달합니다.
[`setRunning()`](../../../appdemo2/src/view/wgtpages.cpp)은 페이지가 보이고 사용자가 일시 정지하지 않았을 때만
타이머를 시작합니다. 정지를 누른 뒤 다른 페이지에 다녀와도 멈춘 상태가 유지되는 이유입니다.

### 커서가 마지막 위치에서 사라지는 과정

1. [포인터 필터](../../../appdemo2/src/view/cursorfeedback.cpp)가 윈도우 안의 이동·누름·놓기를 관찰합니다.
   좌표와 표시 유지 기한을 갱신하고 `start(1)`을 호출합니다.
2. [단발 콜백](../../../appdemo2/src/view/cursorfeedback.cpp)이 32×32 마커를 맨 앞으로 올리고 최근 좌표에 배치합니다.
   입력 처리 도중에 팝업이 열려도 마커가 그 위에 표시됩니다.
3. 마지막 입력에서 650ms가 지나기 전에는 남은 시간만큼 기다립니다. 이후 약 350ms 동안
   33ms 간격으로 남은 시간의 비율을 계산해 불투명도를 낮춥니다.
4. 표시 시간이 지나면 마커를 숨기고 재예약을 끝냅니다. 새 입력은 유지 기한을 갱신하고,
   `PTR_CANCELLED`를 받으면 즉시 타이머를 멈추고 숨깁니다.

[`ExGetTickCount()`](../../../libex2/exwatch.cpp)의 반환값은 마이크로초 단위입니다.
[커서 시간 상수](../../../appdemo2/src/view/cursorfeedback.cpp)도 이에 맞춰 변환합니다.
`start()`에 남은 시간을 넘길 때는 밀리초로 올림합니다.

### 명령과 재생에도 타이머가 쓰입니다

| 용도 | 예약 | 중단·재시도 조건 |
| --- | --- | --- |
| [대기 명령 실행](../../../appdemo2/src/watch.cpp) | `start(1, 1)`로 한 번에 한 줄을 실행합니다. | 메시지 큐 공간을 기다리고, 남은 명령이 없으면 반복을 끝냅니다. |
| [리디렉션한 일반 파일 읽기](../../../appdemo2/src/watch.cpp) | 표준 입력이 일반 파일인 경우 1ms 주기로 확인합니다. | 기존 명령을 처리한 후 다음 묶음을 읽고 EOF에서 멈춥니다. |
| [Windows의 표준 입력 파이프](../../../appdemo2/src/watch.cpp) | 처음에는 1ms 뒤에, 이후에는 16ms마다 확인합니다. | `PeekNamedPipe()`로 읽을 데이터가 있는지 확인하고 파이프가 닫히면 멈춥니다. |
| [Linux와 Windows의 입력 재생](../../../appdemo2/src/inputrecording.cpp) | 다음 이벤트까지 남은 시간을 1~60,000ms로 제한해 단발 예약합니다. | 이른 호출은 다시 예약하고, 큐가 가득 차면 1ms 뒤에 같은 이벤트를 재시도합니다. |

## 5. 실습 · 설정 저장과 타이머 동작 확인하기

### 1단계. 별도 작업 디렉터리에서 실행

X11 화면에 연결된 Linux x86-64 터미널에서 `extk-1.2/appdemo2`로 이동해주세요.
기존 설정을 그대로 두기 위해 임시 디렉터리에 리소스 링크를 만들고 그 안에서 앱을 실행합니다.

```sh
make CONF_X11=y -j"$(nproc)"
demo="$PWD/../out/dbg/appdemo2_x11_x64_a.bin"
work=$(mktemp -d) &&
ln -s "$PWD/../appdemo/res" "$work/res" &&
(cd "$work" && "$demo")
```

### 2단계. 화면에서 상태 변화 관찰

| 순서 | 조작 | 예상 결과 |
| --- | --- | --- |
| 1 | Settings에서 Day와 한국어를 고르고 Cancel을 누릅니다. | 야간·영어 화면이 유지됩니다. |
| 2 | Settings에서 Night와 한국어를 고르고 Save를 누릅니다. | 메뉴와 버튼이 한국어로 바뀝니다. |
| 3 | F2를 누른 뒤 ‘빠르게’를 한 번 누릅니다. | 상태 문구가 틱당 6도에서 8도로 바뀝니다. |
| 4 | ‘정지’를 누른 뒤 F1, F2를 차례로 누릅니다. | 로봇이 멈춘 상태로 돌아오고 ‘시작’ 버튼이 보입니다. |
| 5 | 마우스를 움직이고 멈춥니다. | 로봇이 멈춰 있어도 커서 표시가 약 1초 뒤 사라지고 시계가 계속 움직입니다. |

### 3단계. 저장 결과와 종료 순서 확인

팝업이 닫힌 상태에서 Esc를 눌러 종료한 뒤 같은 터미널에서 실행해주세요.

```sh
grep '^ui\.' "$work/appdemo2.ini"
(cd "$work" && "$demo")
```

`ui.theme=night`와 `ui.language=ko`가 출력되고, 다시 연 앱은 야간·한국어로 시작합니다.
F2로 돌아가면 애니메이션은 초기 속도로 다시 재생됩니다. `paused`와 `step`은
실행 중인 페이지가 보관하는 값입니다. 자동화 명령으로 같은 화면을 캡처하려면
[09편](appdemo2-09.md)을 참고해주세요.

윈도우를 파괴하면 연결된 시계 타이머가 멈춥니다. 윈도우 파괴 콜백은 로봇을 멈추고
[커서 필터와 타이머](../../../appdemo2/src/view/cursorfeedback.cpp)를 정리합니다.
페이지가 소멸할 때 [로봇 작업 스레드](../../../appdemo2/src/view/wgtpages.cpp)도 종료합니다.
이어 [위젯과 캔버스를 정리한 뒤](../../../appdemo2/src/appdemo2.cpp) [`finiRes()`](../../../appdemo2/src/res.cpp)가
글꼴 객체를 해제하고 FreeType 라이브러리를 닫습니다. 전역 `Res`의 수명이 끝날 때
[`ExImage` 소멸자](../../../libex2/eximage.cpp)가 이미지 표면과 픽셀 저장 공간을 해제합니다.

## 마치며

설정(`Env`)과 그리기 자원(`Res`)을 나누어 두면 언어나 스킨을 바꿀 때 설정 값으로 색상표와 문구만 다시 만들면 됩니다.
타이머를 `initBound()`로 위젯의 수명에 묶어 두면 위젯이 파괴될 때 타이머도 멈추므로 해제를 빠뜨리는 실수를 줄일 수 있습니다.
다음 글에서는 입력을 먼저 가로채는 메시지 필터와 모달 팝업을 살펴봅니다.
읽어 주셔서 감사합니다.

[이전 · 그리기와 부분 갱신](appdemo2-06.md) · [목차](appdemo2-02.md#목차) · [다음 · 메시지 필터와 모달 팝업](appdemo2-08.md)
