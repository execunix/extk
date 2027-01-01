# [appdemo2-07] 리소스와 타이머

[English](en/appdemo2-07.md)

[전체 목록](README.md) · 게시글 24 · [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=24) · [블로그 원문](https://www.execunix.net/2026/12/extk-appdemo2-07.html)

## 개요

설정에서 **한국어**를 고르고 저장하면 왼쪽 메뉴와 버튼의 글자가 함께 바뀝니다.
그 상태에서 **F2**를 누르면 태엽 로봇이 움직이고, 마우스를 잠시 멈추면 포인터를 따라오던
원이 서서히 사라집니다. 이 글에서는 화면이 참조하는 자원을 언제 바꾸는지, 메인 스레드가 타이머로
계산한 값을 GUI 스레드가 어떻게 화면에 반영하는지 살펴봅니다.

**핵심 요약**

- `Env`는 사용자 설정과 장치 값을, `Res`는 색상·문자열·글꼴·이미지처럼 그리기 함수가 쓰는 자원을 담습니다.
- 설정 팝업에서 바꾼 값은 저장할 때만 적용합니다. `saveEnv()`는 파일을 잠근 뒤 최신 설정을 다시 읽어 이번에 바꾼 항목만 합칩니다.
- 시계와 로봇, 커서 표시는 메인 스레드의 타이머 하나를 공유합니다. GUI 스레드는 대기 중인 알림 하나로 세 항목의 최신 값을 받습니다.

## 1. 실행 설정과 그리기 자원 구분하기

[`Env`](../../../appdemo2/src/env.h)에는 사용자가 고른 설정과 장치에서 읽은 값이 들어갑니다.
[`Res`](../../../appdemo2/src/res.h)에는 위젯의 그리기 함수가 사용하는 색상, 문자열, 글꼴, 이미지가 들어갑니다.
예를 들어 `env.ui.language`를 읽으면 선택한 언어를 알 수 있고,
`res.s.menu_animation`에는 선택한 언어의 메뉴 문구가 들어 있습니다.

![시작 시 INI를 읽고 글꼴과 이미지를 불러온 뒤 위젯이 공용 자원을 사용하고, 종료 시 위젯·캔버스와 글꼴·이미지 자원을 정리하는 순서](img/appdemo2-07-01-resources.svg)

[`WatchApp::runApp()`](../../../appdemo2/src/appdemo2.cpp)은 GUI 스레드를 시작하기 전에 메인 스레드에서 [`initEnv()`](../../../appdemo2/src/env.cpp)로 설정을 읽고 [`initRes()`](../../../appdemo2/src/res.cpp)로 그리기 자원을 준비합니다.
GUI 스레드의 [`WatchGui::runGui()`](../../../appdemo2/src/appdemo2.cpp)에서 장치와 출력을 초기화한 뒤 [`beginEnvSession()`](../../../appdemo2/src/env.cpp)이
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

- **Linux**에서는 위 경로에 리소스가 없으면 `ExModule::getPath()`가 `/proc/self/exe`에서 구한 실행 파일 디렉터리를 기준으로 `res`와 `../../appdemo/res`를 확인합니다.
- **Windows**에서는 위 표의 마지막 후보 다음에 `../../../../appdemo/res`와 `../../../../../appdemo/res`도 확인합니다. 작업 디렉터리에서 찾지 못하면 `ExModule::getPath()`로 실행 파일 디렉터리를 구한 뒤 같은 순서로 다시 검색합니다.

처음 발견한 디렉터리를 `res.path`에 보관합니다. 그 안에 개별 파일이 빠져 있어도
다음 후보로 넘어가지 않습니다. `initRes()`의 반환값은 디렉터리를 찾았는지 알려 주며,
글꼴과 이미지는 각 객체의 로드 상태를 확인해야 합니다.
[`initRes()`](../../../appdemo2/src/res.cpp)는 디렉터리를 찾지 못해도 `applyUiSettings(env.ui)`로 색상표와 문자열을 준비합니다. 이때 반환값은 `false`이지만 `WatchApp::runApp()`은 실행을 계속합니다.

- **글꼴**은 `font/NanumGothic.ttf`와 `font/NanumGothicBold.ttf`에서 읽습니다.
  Cairo 구성은 `AppGl::Face::initFtLib()`로 FreeType을 초기화하고 `crf`가 비어 있으면 Cairo의 기본 글꼴을 사용합니다.
  EXGL 구성은 `ExRes`로 글꼴을 관리합니다. [`drawText()`](../../../appdemo2/src/view/drawing.cpp)는 일반체와 굵은체 중 하나를 선택합니다.
  한글이 네모로 표시될 때는 정보 화면의 리소스 경로와 두 파일을 먼저 확인해주세요.
- **이미지**는 `ExImage::load()`로 `img/S01051.PNG`를 읽습니다.
  [정보 페이지](../../../appdemo2/src/view/wgtpages.cpp)는 이미지 위젯이 보이고 `res.i.logo.bits`가 유효할 때
  배치한 사각형에 맞춰 이미지를 확대하거나 축소해 그립니다.

설정 파일 `./appdemo2.ini`는 **작업 디렉터리**에 둡니다.

### 한글의 폭과 위치를 결정하는 설정

[`drawText()`](../../../appdemo2/src/view/drawing.cpp)는 글꼴을 선택한 뒤 내부 함수 [`exDrawText<AppTextLayout>()`](../../../libex2/exux/extextdraw_p.h)에 한 줄을 전달합니다.
이 함수는 [`AppTextLayout::shape()`](../../../appdemo2/src/view/drawing.h)로 글자를 배치합니다. [버튼](../../../appdemo2/src/view/wgtbutton.cpp)의 문구와 글꼴 설정이 같고 글꼴 등록 상태가 바뀌지 않았으면 저장한 배치를 재사용합니다.
그릴 때마다 `align()`으로 기준선 시작점을 구하고 `draw()`로 글자를 그립니다.
[사용자 이름 입력란](../../../appdemo2/src/view/wgtuseredit.cpp)에서도 `AppTextLayout`으로 글자를 배치하고 `xAt()`으로 커서의 가로 위치를 구합니다.

- **글자 경계**는 ICU로 구합니다. 예를 들어 `한`은 원문에서 9바이트를 차지하지만 표시할 때는 NFC로 정규화해 `한`으로 그립니다. 커서를 한 글자 옮기면 원문의 9바이트를 한 번에 건너뜁니다.
- **글리프 배치**에는 `libexux`의 [HanShape](../../../libex2/exux/exhanshape.cpp)를 사용합니다. 지원하는 FreeType 글꼴로 현대 한글, 라틴 문자와 숫자를 왼쪽에서 오른쪽으로 배치합니다. Cairo 구성에서는 지원하지 않는 글꼴을 Cairo로 배치합니다. EXGL 구성에서 `AppTextLayout`은 `libexux`의 [ExTextLayout](../../../libex2/exux/extextlayout.h)을 가리킵니다.

화면을 비교할 때는 [빌드 설정](appdemo2-01.md#windows에서-시작하기)과 실제로 읽은 글꼴을 함께 확인해주세요. 글꼴에 따라 글자 간격이나 결합 부호의 위치가 달라질 수 있습니다.

## 2. 설정을 저장하고 화면에 반영하기

### 팝업의 선택값이 화면에 적용되는 시점

[`WndMain::showSettings()`](../../../appdemo2/src/view/wndmain.cpp)는 `env.ui`를 지역 변수 `edited`에 복사한 뒤
[`WgtSettings::askModal()`](../../../appdemo2/src/view/wgtsettings.cpp)에 넘깁니다.
스킨이나 언어를 고르면 팝업 안의 선택 표시가 바뀝니다. **저장**을 누르면 선택한 두 값이 `edited`에 반영됩니다.
**취소**나 Esc로 닫으면 `env.ui`와 화면은 그대로입니다.

`showSettings()`는 이전 설정을 `previous`에 보관하고 `env.ui`에 `edited`를 대입한 뒤 `saveEnv()`를 호출합니다.
저장에 실패하면 이전 설정으로 복구하고 상태 바에 실패를 표시합니다.
저장에 성공하면 다음 코드가 실행됩니다. 스킨이 바뀌면 새 팔레트에 맞춰 배치와 불투명 영역을 다시 계산합니다.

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
버튼은 [ExLabel](../../../libex2/exux/exbasic.h)에서 상속한 [`setText()`](../../../libex2/exux/exbasic.cpp)로 표시할 문구를 복사합니다.
그래서 각 페이지의 `refreshStrings()`가 이미 만든 버튼에 새 문구를 넣어야 합니다.
[로봇 페이지](../../../appdemo2/src/view/wgtpages.cpp)는 재생 상태까지 확인해 ‘시작’과 ‘정지’ 중 하나를 표시합니다.

### 두 인스턴스에서 같은 INI를 수정할 때

`appdemo2.ini`가 없는 같은 작업 디렉터리에서 `appdemo2`를 두 번 실행해주세요.
**첫 저장 전에 두 앱을 모두 열어 두는 것**이 중요합니다.
두 앱은 모두 야간 스킨과 영어로 시작합니다.

1. 앱 A의 **Settings**에서 **Day**만 선택하고 **Save**를 눌러주세요.
2. 앱 B의 **Settings**에서 **한국어**만 선택하고 **Save**를 눌러주세요.
3. 두 앱의 화면을 비교한 뒤 두 앱을 종료하고 같은 디렉터리에서 다시 실행해주세요.

![앱 A에서 주간 스킨을 저장하고 앱 B에서 한국어를 저장하면 두 화면은 서로 다르지만 다시 실행하면 주간 스킨과 한국어가 함께 적용됩니다.](img/appdemo2-07-02-settings.svg)

[그림 07-02 원본 보기](img/appdemo2-07-02-settings.svg)

Linux의 Xvfb에서 앱 명령으로 이 순서를 재현했습니다. 두 번째 저장 직후 A는 **주간·영어**, B는 **야간·한국어**로 표시됐습니다.
파일에는 `ui.theme=day`와 `ui.language=ko`가 함께 기록됐고, 다시 실행한 앱의 설정 팝업에서는 **주간**과 **한국어**가 선택돼 있었습니다.

[`saveEnv()`](../../../appdemo2/src/env.cpp)는 앱이 시작할 때나 마지막으로 저장했을 때의 기준값 `saved_local`과 현재 값 `current`를 항목별로 비교합니다.
앱 B에서 바뀐 항목은 언어뿐입니다. 파일을 잠근 뒤 다시 읽은 `latest`에 앱 A가 저장한 스킨 `day`를 그대로 두고 언어만 `ko`로 바꿉니다.
이미 열린 두 앱은 각자 메모리에 있는 `env.ui`로 화면을 표시합니다.

일반 저장(`ChangesOnly`)에서 바뀐 항목이 없으면 파일을 잠그거나 쓰지 않고 `Saved`를 반환합니다.
변경이 있으면 [EnvFileLock](../../../appdemo2/src/env.cpp)이 Linux에서는 `flock()`, Windows에서는 `LockFileEx()`로 `appdemo2.ini.lock`을 잠급니다.
`writeEnv()`는 프로세스 ID가 들어간 임시 파일을 작성하고 닫은 뒤 각각 `rename()`과 `MoveFileExW()`로 파일을 교체합니다.
파일 잠금·읽기·쓰기·교체에 실패하면 `Error`를 반환합니다.
INI를 직접 편집할 때는 저장 시 앱이 관리하는 항목만 다시 기록하므로 주석이나 별도 키가 사라질 수 있습니다.

스킨과 언어는 각각 변경 여부를 검사합니다. [사용자 리스트뷰에서 저장할 때](appdemo2-08.md#6-편집기와-사용자-리스트뷰의-저장-동작-구분하기)는 사용자 목록 전체를 비교합니다.

## 3. 메인 스레드에서 시각을 읽고 GUI 스레드에서 표시하기

[`run_window()`](../../../appdemo2/src/appdemo2.cpp)가 `window.start(gWatchApp)`을 호출합니다. [`WndMain::start(WatchApp& app)`](../../../appdemo2/src/view/wndmain.cpp)에서 윈도우를 표시한 뒤 타이머를 등록하는 부분입니다.

```cpp
clockDue = ExGetTickCount() / 1000U + 1000U;
displayTimer.init(&app, this, &WndMain::onDisplay);
displayTimer.start(1000U);
```

GUI 스레드가 `onClock(readClock())`으로 첫 시각을 표시합니다. 이어서 `WndMain`의 `displayTimer`를 인자로 받은 Main Watch에 연결하고 1초 뒤 첫 호출을 예약합니다.
이후에는 메인 스레드에서 `WndMain::onDisplay()`가 실행됩니다. `readClock()`은 호출마다 별도의 `tm`으로 현지 시각을 구하고 9바이트 배열에 `HH:MM:SS`로 기록합니다.

[`WndMain`](../../../appdemo2/src/view/wndmain.h)은 시각과 로봇의 틱 번호·위상, 커서의 불투명도를 `DisplayFrame` 하나에 보관합니다. 메인 스레드에서는 이 값들을 계산하고 위젯은 GUI 스레드에서만 변경합니다.
이미 알림을 보냈으면 최신 값만 바꿉니다. 알림을 보내지 못하면 1 ms 뒤에 다시 시도합니다.
Linux에서는 `gWatchGui.postFrame()`으로, Windows에서는 `PostMessageW()`와 `WM_APP_FRAME`으로 GUI 스레드에 알립니다. 두 경로 모두 세션 번호를 전달해 이전 윈도우의 알림을 걸러냅니다.
[`WndMain::presentFrame()`](../../../appdemo2/src/view/wndmain.cpp)은 값을 꺼내 잠금을 푼 뒤 위젯을 갱신합니다. Linux에서는 GUI 루프가 화면을 출력합니다. Windows에서는 이동·크기 조절 중에도 메시지를 받으면 바로 `flush()`를 호출합니다.

| API 또는 반환값 | 의미 | appdemo2에서의 사용 |
| --- | --- | --- |
| `init(watch, receiver, callback)` | 타이머를 등록할 워치와 콜백을 받을 객체, 호출할 함수를 지정합니다. | `WndMain`의 표시 타이머를 `gWatchApp`에 등록해 메인 스레드에서 `WndMain::onDisplay()`를 호출합니다. |
| `initBound(watch, life, receiver, callback)` | 콜백을 받는 객체와 타이머의 수명을 결정하는 객체를 따로 지정합니다. | [입력 재생](../../../appdemo2/src/inputrecording.cpp)은 `exWatchDisp`에서 실행하고 `window.lifetime()`에 맞춰 멈춥니다. |
| `start(initial)` | 일정 시간 뒤 한 번 호출합니다. | 표시 타이머는 다음 시계·로봇·커서 갱신 중 가장 이른 시각에 맞춰 다시 예약합니다. |
| [`start(initial, repeat)`](../../../libex2/excu/extimer.cpp) | 처음 기다릴 시간과 이후 주기를 밀리초로 받습니다. 기존 예약이 있으면 교체합니다. | [대기 명령 타이머](../../../appdemo2/src/watch.cpp)는 `gWatchGui`에서 `start(1U, 1U)`로 예약합니다. |
| `stop()` | 대기 중인 예약을 지웁니다. | Linux에서 표준 입력으로 연결한 일반 파일을 끝까지 읽으면 읽기 타이머를 멈춥니다. |
| `Ex_Continue` | 반복 주기가 있고 콜백에서 중지하거나 다시 예약하지 않았으면 다음 호출을 예약합니다. | 대기 명령이나 완료 알림이 남아 있으면 다음 호출에서 이어서 처리합니다. |
| `Ex_Break`, `Ex_Remove` | [타이머 실행기](../../../libex2/excu/extimer.cpp)가 자동 반복을 생략합니다. | 대기 명령을 모두 처리하고 완료 알림을 보내면 `Ex_Break`를 반환합니다. |
| [`fini()`](../../../libex2/excu/extimer.cpp) | 워치와의 연결까지 해제합니다. | `WndMain::stopDisplay()`에서 Main Watch의 잠금을 잡고 표시 타이머를 해제합니다. |

[GUI 루프](../../../libex2/extk/exmodal.cpp)는 메시지, 만료된 GUI 타이머, 화면 출력 순으로 실행합니다.
콜백이 오래 걸리면 다음 입력과 출력도 늦어질 수 있습니다. 표시 타이머의 주기는 계산의 기준이며 실제 표시 간격은 달라질 수 있습니다.
반복 콜백 안에서 자동 재예약을 끝낼 때는 `Ex_Break`를 반환할 수 있습니다.
콜백 안에서 `stop()`을 호출해도 [타이머 실행기](../../../libex2/excu/extimer.cpp)가 자동 재예약을 취소합니다. 이때 `Ex_Continue`를 반환해도 멈춘 예약은 되살아나지 않습니다.

## 4. 같은 1초를 세 가지 방식으로 사용하기

![시계는 1초마다 숫자를 바꾸고 로봇은 50 ms 간격으로 움직이며, 커서는 마지막 입력 후 650 ms 동안 불투명도를 유지한 뒤 약 350 ms에 걸쳐 사라지는 시간축](img/appdemo2-07-03-timers.svg)

시계와 로봇은 일정한 간격으로 값을 계산합니다. 커서는 입력이 들어올 때마다 기준 시각을 바꾸고,
표시를 끝내면 다음 입력까지 계산을 쉽니다.

| 대상 | 메인 스레드의 계산 | GUI 스레드의 처리 |
| --- | --- | --- |
| [시계](../../../appdemo2/src/view/wndmain.cpp) | 1000 ms 주기로 `time()`을 읽습니다. | 현재 시각을 표시하고 제목 바와 상태 바의 오른쪽만 `damage(ExBox)`로 갱신합니다. |
| [태엽 로봇](../../../appdemo2/src/view/wgtpages.cpp) | 재생 중 경과 시간을 50 ms 단위로 나눠 위상을 계산합니다. | 현재 틱에 맞는 프레임이면 `robot.present()`로 표시하고, 없으면 직접 그립니다. |
| [커서 표시](../../../appdemo2/src/view/cursorfeedback.cpp) | 마지막 입력 시각을 기준으로 불투명도를 계산합니다. | 이동 시 `setPos()`, 불투명도 변경 시 `damage()`, 만료 시 `setVisible(false)`를 호출합니다. |

### 로봇의 속도를 바꾸면 어떤 값이 바뀔까요?

![야간 스킨의 한국어 장난감 애니메이션 화면에서 태엽 로봇이 20 Hz로 틱당 6도씩 움직이고 무대 아래에 정지·느리게·빠르게 버튼이 배치된 모습](img/appdemo2-07-04-animation.png)

무대 위의 ‘재생 중, 20 Hz에서 틱당 6도’는 50 ms를 한 틱으로 삼아 틱마다 6도씩 진행한다는 뜻입니다.
[`WgtPageAnim::updateMotion()`](../../../appdemo2/src/view/wgtpages.cpp)은 재생을 시작하거나 속도를 바꿀 때 현재 위상과 틱당 각도를
[`WndMain::setMotion()`](../../../appdemo2/src/view/wndmain.cpp)에 전달합니다. 정지할 때는 각도를 0으로 보내 이전 계산 결과도 지웁니다.

메인 스레드는 경과 시간(ms)을 50으로 나눠 `tick`을 구하고 `(robotOrigin + (tick % 360) × robotStep) % 360`으로 위상을 계산합니다.
[초깃값](../../../appdemo2/src/view/wgtpages.cpp)인 `step = 6`에서는 60틱, 즉 3초에 위상이 한 바퀴 돌아옵니다.
예를 들어 GUI가 3틱 만에 갱신되면 18도 진행한 자세를 표시합니다. [빠르게·느리게 버튼](../../../appdemo2/src/view/wgtpages.cpp)은
`step`을 1~30도 범위에서 바꿉니다. 한 틱의 길이는 50 ms로 유지됩니다.

### 로봇을 그리는 스레드와 표시하는 스레드

F2를 누른 뒤 `enum` 명령으로 `PageAnim/stage/robot`을 찾아보면 됩니다.
무대인 `stage`는 배경과 바닥선을 그립니다. 자식인 [ExSurface](../../../libex2/exux/exsurface.h)는
투명한 이미지에 그린 로봇과 그림자를 그 위에 합성합니다.

1. GUI 스레드에서 [prepareFrame()](../../../appdemo2/src/view/wgtpages.cpp)이 다음 위상의 위치, 배율, 색상 값을 복사합니다.
   재생 속도나 스킨, 윈도우 크기가 바뀌거나 재생을 멈추면 요청 번호 `revision`이 바뀝니다. 작업 중이던 이전 요청의 결과는 버립니다.
2. 작업 스레드의 [RobotWorker](../../../appdemo2/src/view/wgtpages.cpp)는 `ExSurface::Producer`로
   [publish()](../../../libex2/exux/exsurface.cpp)를 호출합니다. 콜백 안에서만 빌린 이미지에 그리며 위젯이나 전역 리소스에는 접근하지 않습니다.
3. GUI 스레드의 `applyMotion()`은 틱 번호가 한 단계 진행했을 때만 준비된 프레임을 `robot.present()`로 표시하고 위치를 조절합니다.
   [이전 위치와 새 위치](appdemo2-06.md)를 함께 갱신하므로 로봇이 지나간 자리에 잔상이 남지 않습니다.
4. 첫 화면이나 스킨·크기 변경 직후에는 무대에 직접 그립니다. 틱을 건너뛰거나 다음 프레임이 늦어도 작업 완료를 기다리지 않고
   현재 자세를 직접 그립니다. [PNG 캡처](appdemo2-09.md)에도 그 자세가 담깁니다.

[페이지 전환](../../../appdemo2/src/view/wndmain.cpp)은 `setRunning(index == 1)`로 애니메이션 페이지의 표시 여부를 전달합니다.
[`setRunning()`](../../../appdemo2/src/view/wgtpages.cpp)은 페이지가 보이고 사용자가 일시 정지하지 않았을 때만
메인 스레드에 위상 계산을 요청합니다. 정지를 누른 뒤 다른 페이지에 다녀와도 멈춘 상태가 유지되는 이유입니다.

### 커서가 마지막 위치에서 사라지는 과정

1. [포인터 필터](../../../appdemo2/src/view/cursorfeedback.cpp)가 윈도우 안의 이동·누름·놓기를 관찰합니다.
   좌표는 GUI 스레드에서 보관하고 [`WndMain::setPointer()`](../../../appdemo2/src/view/wndmain.cpp)로 마지막 입력 시각을 갱신합니다.
2. 첫 입력이 들어온 지 1 ms 뒤부터 메인 스레드가 불투명도를 계산합니다. [`applyOpacity()`](../../../appdemo2/src/view/cursorfeedback.cpp)는 32×32 마커를 맨 앞으로 올리고 최근 좌표에 배치합니다.
   입력 처리 도중에 팝업이 열려도 마커가 그 위에 표시됩니다.
3. 메인 스레드는 약 33 ms마다 마지막 입력 이후의 경과 시간을 확인합니다. 처음 650 ms 동안은 불투명도를 유지하고 이후 약 350 ms 동안
   남은 시간의 비율에 맞춰 불투명도를 낮춥니다. 새 입력이 들어오면 표시 대기 중인 값도 1로 바꿔 이전 결과가 새 마커를 숨기지 않게 합니다.
4. 표시 시간이 지나면 마커를 숨기고 커서 갱신을 끝냅니다.
   `PTR_CANCELLED`를 받으면 마커를 즉시 숨기고 대기 중인 불투명도 값을 지웁니다.

[`ExGetTickCount()`](../../../libex2/excu/exwatch.cpp)의 반환값은 마이크로초 단위입니다.
[`WndMain::onDisplay()`](../../../appdemo2/src/view/wndmain.cpp)는 이 값을 1000으로 나눠 밀리초 단위로 계산합니다.
`start()`에도 다음 갱신까지 남은 시간을 밀리초로 넘깁니다.

### 명령과 재생에도 타이머가 쓰입니다

| 용도 | 예약 | 중단·재시도 조건 |
| --- | --- | --- |
| [대기 명령 실행](../../../appdemo2/src/watch.cpp) | `start(1, 1)`로 한 번에 한 줄을 실행합니다. | GUI 메시지 큐에 여유가 생길 때까지 기다립니다. 마지막 줄을 실행한 뒤 완료 알림을 보내지 못하면 알림만 재시도합니다. |
| [리디렉션한 일반 파일 읽기](../../../appdemo2/src/watch.cpp) | Main Watch가 일반 파일을 1 ms 주기로 확인합니다. | 기존 명령을 처리한 후 다음 묶음을 읽고 EOF에서 멈춥니다. |
| [Windows의 표준 입력 파이프](../../../appdemo2/src/watch.cpp) | Main Watch가 처음에는 1 ms 뒤에, 이후에는 16 ms마다 확인합니다. | `PeekNamedPipe()`로 읽을 데이터가 있는지 확인하고 파이프가 닫히면 멈춥니다. |
| [Linux와 Windows의 입력 재생](../../../appdemo2/src/inputrecording.cpp) | 다음 이벤트까지 남은 시간을 1~60,000 ms로 제한해 단발 예약합니다. | 이른 호출은 다시 예약하고, 큐가 가득 차면 1 ms 뒤에 같은 이벤트를 재시도합니다. |

## 5. 실습 · 설정 저장과 타이머 동작 확인하기

### 1단계. 별도 작업 디렉터리에서 실행

X11 화면에 연결된 Linux x86-64 터미널에서 `extk-1.2/appdemo2/`로 이동해주세요.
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
실행 중인 페이지가 보관하는 값입니다. 명령으로 같은 화면을 캡처하는 방법은
[09편](appdemo2-09.md)에서 확인하면 됩니다.

[`WndMain::stopDisplay()`](../../../appdemo2/src/view/wndmain.cpp)는 윈도우 파괴 콜백이 실행되거나 `run_window()`를 벗어날 때 표시 타이머를 해제하고 대기 중인 값을 지웁니다. 윈도우 파괴 콜백은 입력기를 닫고
[커서 필터](../../../appdemo2/src/view/cursorfeedback.cpp)와 임시 입력 필터를 정리한 뒤 로봇 재생을 멈춥니다.
페이지가 소멸할 때 [로봇 작업 스레드](../../../appdemo2/src/view/wgtpages.cpp)도 종료합니다.
[GUI 스레드가 위젯과 캔버스, 출력 장치를 정리하고 종료하면](../../../appdemo2/src/appdemo2.cpp) 메인 스레드가 GUI 스레드와 합류합니다.
메인 스레드에서 명령 입력을 정리한 뒤 [`finiRes()`](../../../appdemo2/src/res.cpp)가 글꼴 객체를 해제하고 FreeType 라이브러리를 닫습니다. 전역 `Res`의 수명이 끝날 때
[`ExImage` 소멸자](../../../libex2/extk/eximage.cpp)가 직접 소유한 픽셀 버퍼를 해제합니다.

## 마치며

설정(`Env`)과 그리기 자원(`Res`)을 분리했습니다. 언어나 스킨을 바꾸면 새 설정에 맞춰 색상표와 문구만 다시 만들면 됩니다.
표시 타이머 하나가 시계와 로봇, 커서의 갱신 시각을 관리합니다. GUI 스레드가 최신 값만 받아 그리므로 화면 갱신이 늦어져도 로봇의 이전 자세를 차례로 그릴 필요가 없습니다.
다음 글에서는 입력을 먼저 가로채는 메시지 필터와 모달 팝업을 살펴봅니다.
읽어 주셔서 감사합니다.

[이전 · 그리기와 부분 갱신](appdemo2-06.md) · [목차](appdemo2-02.md#목차) · [다음 · 메시지 필터와 모달 팝업](appdemo2-08.md)
