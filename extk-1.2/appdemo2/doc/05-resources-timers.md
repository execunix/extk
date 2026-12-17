# 리소스와 타이머

설정에서 **한국어**를 고르고 저장하면 왼쪽 메뉴와 버튼의 글자가 함께 바뀝니다.
그 상태에서 **F2**를 누르면 태엽 로봇이 움직이고, 마우스를 잠시 멈추면 포인터를 따라오던
원이 서서히 사라집니다. 이 장에서는 화면이 참조하는 자원을 언제 바꾸는지, 각 동작에
맞는 타이머를 어떻게 예약하고 해제하는지 살펴보겠습니다.

## 1. 실행 설정과 그리기 자원 구분하기

[`Env`](../src/env.h#L17)에는 사용자가 고른 설정과 장치에서 읽은 값이 들어갑니다.
[`Res`](../src/res.h#L22)에는 위젯의 그리기 함수가 사용하는 색상, 문자열, 글꼴, 이미지가 들어갑니다.
예를 들어 `env.ui.language`를 읽으면 선택한 언어를 알 수 있고,
`res.s.menu_animation`을 읽으면 그 언어의 메뉴 문구를 얻습니다.

![시작 시 INI를 읽고 글꼴과 이미지를 불러온 뒤 위젯이 공용 자원을 사용하고, 종료 시 위젯·캔버스와 글꼴·이미지 자원을 정리하는 순서](img/05-01-resources.svg)

[`app_main_proc()`](../src/appdemo2.cpp#L536)는 `initEnv()`와 `initRes()`를 순서대로 호출합니다.
[장치 초기화가 끝나면](../src/appdemo2.cpp#L549) [`beginEnvSession()`](../src/env.cpp#L85)이
저장 대상 설정의 기준값을 다시 기록합니다.
이렇게 하면 장치에서 처음 읽어 온 크기와 실행 중 사용자가 바꾼 크기를 구분할 수 있습니다.

| 보관 위치 | 예시 | 읽거나 바꾸는 시점 |
| --- | --- | --- |
| `env.ui` | `theme`, `language` | [기본값](../src/env.h#L23)은 야간·영어입니다. [INI를 읽거나](../src/env.cpp#L379) 설정을 저장할 때 바뀝니다. |
| `env.users` | 이름과 역할을 담은 사용자 프로필 | [사용자 리스트뷰](../src/view/wndmain.cpp#L553)에서 저장을 누르면 파일에 반영합니다. |
| `env.flush_count`, `env.gui_tick` | 갱신 횟수, 마지막 갱신까지의 실행 시간 | 출력할 때 갱신하고 [상태 바](../src/view/wndmain.cpp#L124)에서 읽습니다. INI에 기록하지 않습니다. |
| `res.c`, `res.s` | 강조색, 메뉴 문구, 상태 표시 형식 | 설정을 적용할 때 [색상표와 문자열 표를 교체](../src/res.cpp#L249)합니다. |
| `res.f`, `res.i` | 나눔고딕 일반체·굵은체, 정보 화면의 로고 | [시작할 때 로드](../src/res.cpp#L317)하고 여러 위젯이 재사용합니다. |

### 글꼴과 이미지를 어디에서 찾을까요?

Linux에서는 [작업 디렉터리](../src/env.cpp#L249), Windows에서는 실행 파일이 있는 디렉터리를 기준으로
[`find_res_path()`](../src/res.cpp#L282)가 아래 후보를 차례로 검사합니다.

| 순서 | 경로 후보 |
| --- | --- |
| 1. 패키지와 상위 디렉터리 | `res` → `../res` → `../../res` |
| 2. 기존 예제의 리소스 | `appdemo/res` → `../appdemo/res` → `../../appdemo/res` → `../../../appdemo/res` |
| 3. Windows에서 추가로 검색 | `../../../../appdemo/res` → `../../../../../appdemo/res` |

처음 발견한 디렉터리를 `res.path`에 보관합니다. 그 안에 개별 파일이 빠져 있어도
다음 후보로 넘어가지 않습니다. `initRes()`의 반환값은 디렉터리를 찾았는지 알려주며,
글꼴과 이미지는 각 객체의 로드 상태를 확인해야 합니다.

- **글꼴**은 `ExCairo::Face::initFtLib()` 호출 후 `font/NanumGothic.ttf`와
  `font/NanumGothicBold.ttf`에서 읽습니다. [`drawText()`](../src/view/drawing.cpp#L357)는
  일반체와 굵은체 중 하나를 선택합니다. 글꼴 객체의 `crf`가 비어 있으면 Cairo가 기본 글꼴을 사용합니다.
  한글이 네모로 표시될 때는 정보 화면의 리소스 경로와 두 파일을 먼저 확인하세요.
- **이미지**는 `ExImage::load()`로 `img/S01051.PNG`를 읽습니다.
  [정보 페이지](../src/view/wgtpages.cpp#L842)는 이미지 위젯이 보이고 `res.i.logo.crs`가 유효할 때
  배치한 사각형에 맞춰 표면을 확대하거나 축소해 그립니다.

설정 파일 [`./appdemo2.ini`](../src/appdemo2.h#L23)는 두 플랫폼 모두 **작업 디렉터리**에 둡니다.
Windows에서 실행 파일과 작업 디렉터리가 다르면 리소스와 INI의 기준 경로도 달라집니다.

## 2. 설정을 저장하고 화면에 반영하기

### 팝업의 선택값이 화면에 적용되는 시점

[`WgtSettings::askModal()`](../src/view/wgtsettings.cpp#L216)은 기존 설정을 `draft`에 복사합니다.
주간·야간이나 언어 버튼을 누르면 팝업 안에서 선택 표시가 바뀝니다. 저장을 누르면 편집한 값이
호출자에게 전달됩니다. 취소나 Esc를 선택하면 이전 설정으로 돌아갑니다.

![설정 편집을 취소하거나 저장한 뒤 변경 여부를 검사하고, 최신 INI 병합과 파일 교체에 성공하면 화면에 적용하고 실패하거나 충돌하면 값을 복구하는 흐름](img/05-02-settings.svg)

[`WndMain::showSettings()`](../src/view/wndmain.cpp#L581)는 이전 `env.ui`를 보관해 두고
저장에 실패하면 그 값으로 복구합니다. 저장에 성공한 뒤에 다음 코드가 실행됩니다.

```cpp
applyUiSettings(env.ui);
pageWidgets.refreshStrings();
pageAnim.refreshStrings();
pageAbout.refreshStrings();
setStatus(res.s.settings_saved);
(void)damage();
```

`applyUiSettings()`가 [색상표](../src/res.cpp#L86)와 [언어별 문구](../src/res.cpp#L144)를 다시 만들면,
[메뉴](../src/view/wgtmenu.cpp#L61)는 다음에 그릴 때 `res.s.*e.label`로 새 문자열을 읽습니다.
반면 [`WgtButton::setText()`](../src/view/wgtbutton.cpp#L35)는 문구를 버튼 내부 버퍼로 복사합니다.
그래서 각 페이지의 `refreshStrings()`가 이미 만든 버튼에 새 문구를 넣어야 합니다.
[로봇 페이지](../src/view/wgtpages.cpp#L662)는 재생 상태까지 확인해 ‘시작’과 ‘정지’ 중 하나를 표시합니다.

### 두 인스턴스에서 같은 INI를 수정할 때

[`saveEnv()`](../src/env.cpp#L632)는 이 인스턴스가 마지막으로 기록한 기준값 `saved_local`,
지금 화면의 설정 `current`, 잠금을 얻고 파일에서 다시 읽은 `latest`를 비교합니다.
잠금은 두 프로세스가 파일을 동시에 쓰는 일을 막고, 세 값의 비교는 어느 항목을 반영할지 결정합니다.

| 상황 | 파일과 화면에 일어나는 변화 |
| --- | --- |
| 일반 저장 `ChangesOnly`에서 변경 없음 | 잠금이나 파일 쓰기를 건너뛰고 `Saved`를 반환합니다. |
| 한 인스턴스는 스킨, 다른 인스턴스는 언어를 변경 | 각각 변경한 항목만 최신 파일에 반영합니다. 이미 열린 다른 창의 표시를 자동으로 바꾸지는 않습니다. |
| 사용자 리스트뷰에서 변경 없이 저장 `ConfirmUserList` | 최신 사용자 데이터를 현재 INI 형식으로 기록하고 이 인스턴스에도 반영합니다. |
| 두 인스턴스가 같은 사용자 데이터를 서로 다르게 수정 | 뒤에 저장하는 쪽에 `UserConflict`를 반환하고 최신 사용자 데이터를 메모리에 불러옵니다. |
| 파일 잠금·읽기·쓰기·교체 실패 | `Error`를 반환합니다. 설정 또는 사용자 데이터를 편집 전 상태로 복구하고 상태 바에 실패를 표시합니다. |

예를 들어 두 창에서 같은 사용자를 편집하고, 첫 창에서 이름을 바꾸고 둘째 창에서 역할을 바꿨다고 가정해 보세요.
[사용자 데이터 비교](../src/env.cpp#L500)는 이름, 역할, 행 순서를 포함한 **전체 사용자 데이터**를 기준으로 합니다.
첫 창이 저장한 뒤 둘째 창이 저장하면 두 변경이 서로 다른 필드에 있어도
[충돌로 처리](../src/env.cpp#L667)합니다. 둘째 창에서 사용자 리스트뷰를 다시 열고 최신 내용에 변경을 적용하세요.
두 창의 편집 결과가 같으면 이 충돌 조건에 해당하지 않습니다.

저장 시 [`EnvFileLock`](../src/env.cpp#L509)이 `appdemo2.ini.lock`에 Linux에서는 `flock`,
Windows에서는 `LockFileEx`를 사용합니다. [`writeEnv()`](../src/env.cpp#L452)는
프로세스 ID가 들어간 임시 파일을 작성하고 닫은 뒤
[`rename()` 또는 `MoveFileExA()`](../src/env.cpp#L427)로 파일을 교체합니다.
INI를 직접 편집할 때는 저장 시 앱이 관리하는 항목만 다시 기록하므로 주석이나 별도 키가 사라질 수 있습니다.

## 3. GUI 루프에 타이머 연결하기

[`WndMain::start()`](../src/view/wndmain.cpp#L733)에서 시계가 처음 표시되는 순서를 살펴보세요.

```cpp
clockTimer.init(nullptr, this, &WndMain::onClock);
(void)onClock(nullptr, nullptr);
clockTimer.start(1000U, 1000U);
```

`init()`은 콜백을 연결합니다. 두 번째 줄은 첫 화면에 현재 시각을 표시하려고 직접 호출한 코드입니다.
세 번째 줄의 `start(1000, 1000)`이 첫 타이머 호출과 이후 반복을 각각 1초 간격으로 예약합니다.

첫 번째 인자에 `nullptr`을 전달하면 [`ExTimer::setup()`](../../libex2/extimer.h#L43)이
`exWatchLast`를 선택합니다. appdemo2에서는 [`ExInitProcess()`](../../libex2/exthread.cpp#L337)가
`exWatchLast`와 `exWatchDisp`에 같은 GUI watch를 지정합니다.
따라서 시계 콜백이 GUI 스레드에서 위젯에 직접 갱신을 요청할 수 있습니다.

| API 또는 반환값 | 의미 | appdemo2에서의 사용 |
| --- | --- | --- |
| [`init(watch, owner, callback)`](../../libex2/extimer.h#L61) | 실행할 watch와 콜백을 지정합니다. | 시계와 로봇은 `nullptr`, 커서는 `exWatchDisp`를 전달합니다. |
| [`start(initial, repeat)`](../../libex2/extimer.cpp#L152) | 처음 기다릴 시간과 이후 주기를 밀리초로 받습니다. 기존 예약이 있으면 교체합니다. | 로봇은 `start(50, 50)`을 사용합니다. |
| `start(initial)` | 반복값이 0인 단발 예약입니다. | 커서 콜백이 다음 표시 시각에 맞춰 스스로 재예약합니다. |
| `Ex_Continue` | 반복 주기가 있고 콜백 안에서 새로 예약하지 않았으면 다음 호출을 예약합니다. | 시계와 로봇이 주기적으로 실행됩니다. |
| `Ex_Break`, `Ex_Remove` | [타이머 실행기](../../libex2/extimer.cpp#L49)가 자동 반복을 생략합니다. | 대기 명령을 모두 처리하면 `Ex_Break`를 반환합니다. |
| [`stop()`와 `fini()`](../../libex2/extimer.cpp#L133) | `stop()`은 대기 중인 예약을 지웁니다. `fini()`는 watch 연결까지 해제합니다. | 페이지 이동 시 로봇을 멈추고, 창 파괴 시 커서 타이머를 정리합니다. |

[GUI 루프](../../libex2/exwatch.cpp#L465)는 메시지, 만료된 타이머, 화면 출력 순으로 실행합니다.
콜백이 오래 걸리면 다음 입력과 출력도 늦어지므로 타이머 주기는 목표 간격으로 읽으세요.
반복 콜백 안에서 자동 재예약을 끝낼 때는 `Ex_Break`를 반환할 수 있습니다.
호출 직전에 실행기가 예약 목록에서 타이머를 꺼내므로, 콜백 안에서 `stop()`만 호출하고
`Ex_Continue`를 반환하면 반복 주기에 따라 다시 등록될 수 있습니다.

## 4. 같은 1초를 세 가지 방식으로 사용하기

![시계는 1초마다 숫자를 바꾸고 로봇은 50ms 간격으로 움직이며, 커서는 마지막 입력 후 650ms를 유지하고 약 350ms 동안 사라지는 시간축](img/05-03-timers.svg)

시계와 로봇은 일정한 간격으로 동작합니다. 커서는 입력이 들어올 때마다 기준 시각을 바꾸고,
표시를 끝내면 다음 입력까지 예약을 쉬어도 됩니다.

| 대상 | 예약과 기준 시각 | 콜백에서 바꾸는 것 |
| --- | --- | --- |
| [시계](../src/view/wndmain.cpp#L205) | 1000ms 주기로 `time()`을 읽습니다. | 현재 시각을 표시하고 제목 바와 상태 바의 오른쪽만 `damage(ExBox)`로 갱신합니다. |
| [태엽 로봇](../src/view/wgtpages.cpp#L594) | 실행 중 50ms마다 위상을 한 단계 진행합니다. | `stage.damage()`로 무대만 갱신합니다. |
| [커서 표시](../src/view/cursorfeedback.cpp#L90) | 마지막 입력 시각을 기준으로 다음 단발 예약을 계산합니다. | 이동 시 `setPos()`, 불투명도 변경 시 `damage()`, 만료 시 `setVisible(false)`를 호출합니다. |

### 로봇의 속도를 바꾸면 어떤 값이 바뀔까요?

![야간 스킨의 한국어 장난감 애니메이션 화면에서 태엽 로봇이 20Hz로 틱당 6도씩 움직이고 무대 아래에 정지·느리게·빠르게 버튼이 배치된 모습](img/05-04-animation.png)

무대 위의 ‘재생 중, 20 Hz에서 틱당 6도’는 타이머의 목표 주기와 한 번 호출될 때마다 더할 각도를 나타냅니다.
[50ms로 예약한 타이머](../src/view/wgtpages.cpp#L648)가 [`WgtPageAnim::onTimer()`](../src/view/wgtpages.cpp#L594)를
호출할 때마다 위상을 한 단계 진행합니다.

```cpp
uint32 WgtPageAnim::onTimer(ExTimer* /*timer*/, ExCbInfo* /*cbinfo*/)
{
    phase = ((phase + step) % 360);
    (void)stage.damage(); // repair the stage only, not the whole page
    return Ex_Continue;
}
```

[초깃값](../src/view/wgtpages.h#L87)인 `step = 6`에서는 60회 호출되면 위상이 한 바퀴 돌아옵니다.
50ms 간격이 유지된다면 약 3초입니다. [빠르게·느리게 버튼](../src/view/wgtpages.cpp#L617)은
`step`을 1~30도 범위에서 바꿉니다. 타이머 간격은 50ms로 유지됩니다.
[그리기 함수](../src/view/wgtpages.cpp#L504)는 위상을 라디안으로 바꿔 로봇의 위치와 자세를 계산합니다.

[페이지 전환](../src/view/wndmain.cpp#L506)은 `setRunning(index == 1)`로 해당 페이지의 표시 여부를 전달합니다.
[`setRunning()`](../src/view/wgtpages.cpp#L640)은 페이지가 보이고 사용자가 일시정지하지 않았을 때만
타이머를 시작합니다. 정지를 누른 뒤 다른 페이지에 다녀와도 멈춘 상태가 유지되는 이유입니다.

### 커서가 마지막 위치에서 사라지는 과정

1. [포인터 필터](../src/view/cursorfeedback.cpp#L90)가 창 안의 이동·누름·놓기를 관찰합니다.
   좌표와 표시 유지 기한을 갱신하고 `start(1)`을 호출합니다.
2. [단발 콜백](../src/view/cursorfeedback.cpp#L122)이 32×32 마커를 맨 앞으로 올리고 최근 좌표에 배치합니다.
   입력 처리 도중에 팝업이 열려도 마커가 그 위에 표시됩니다.
3. 마지막 입력에서 650ms가 지나기 전에는 남은 시간만큼 기다립니다. 이후 약 350ms 동안
   33ms 간격으로 남은 시간의 비율을 계산해 불투명도를 낮춥니다.
4. 표시 시간이 지나면 마커를 숨기고 재예약을 끝냅니다. 새 입력은 유지 기한을 갱신하고,
   `PTR_CANCELLED`를 받으면 즉시 타이머를 멈추고 숨깁니다.

`ExGetTickCount()`의 반환값은 [Linux](../../libex2/exwatch.cpp#L39)와
[Windows](../../libex2/exwatch_w32.cpp#L34) 모두 마이크로초 단위입니다.
[커서 시간 상수](../src/view/cursorfeedback.cpp#L10)도 이에 맞춰 변환합니다.
`start()`에 남은 시간을 넘길 때는 밀리초로 올림합니다.

### 명령과 재생에도 타이머가 쓰입니다

| 용도 | 예약 | 중단·재시도 조건 |
| --- | --- | --- |
| [대기 명령 실행](../src/watch.cpp#L100) | `start(1, 1)`로 한 번에 한 줄을 실행합니다. | 메시지 큐 공간을 기다리고, 남은 명령이 없으면 반복을 끝냅니다. |
| [Linux 일반 파일](../src/watch.cpp#L783)과 [Windows 파일·파이프](../src/watch.cpp#L1107) 읽기 | 표준 입력을 리디렉션한 경우 1ms 주기로 확인합니다. | [기존 명령을 처리한 후](../src/watch.cpp#L143) 다음 묶음을 읽고 EOF에서 멈춥니다. |
| [Linux 입력 재생](../src/inputrecording.cpp#L174) | 다음 이벤트까지 남은 시간을 1~60,000ms로 제한해 단발 예약합니다. | 이른 호출은 다시 예약하고, 큐가 가득 차면 1ms 뒤에 같은 이벤트를 재시도합니다. |

## 5. 실습 · 설정 저장과 타이머 동작 확인하기

### 1단계. 별도 작업 디렉터리에서 실행

X11 화면에 연결된 Linux x86-64 터미널에서 `extk-1.2/appdemo2`로 이동하세요.
기존 설정을 그대로 두기 위해 임시 디렉터리에 리소스 링크를 만들고 그 안에서 앱을 실행합니다.

```sh
make CONF_X11=y -j"$(nproc)"
demo="$PWD/../out/appdemo2_x11_x64.bin"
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

팝업이 닫힌 상태에서 Esc를 눌러 종료한 뒤 같은 터미널에서 실행하세요.

```sh
grep '^ui\.' "$work/appdemo2.ini"
(cd "$work" && "$demo")
```

`ui.theme=night`와 `ui.language=ko`가 출력되고, 다시 연 앱은 야간·한국어로 시작합니다.
F2로 돌아가면 애니메이션은 초기 속도로 다시 재생됩니다. `paused`와 `step`은
실행 중인 페이지가 보관하는 값입니다. 자동화 명령으로 같은 화면을 캡처하려면
[7장](07-command-automation.md)을 참고하세요.

종료 시 [창 파괴 콜백](../src/view/wndmain.cpp#L183)은 시계와 로봇 타이머를 멈추고
[커서 필터와 타이머](../src/view/cursorfeedback.cpp#L42)를 정리합니다.
이어 [위젯과 캔버스를 정리한 뒤](../src/appdemo2.cpp#L568) [`finiRes()`](../src/res.cpp#L348)가
글꼴 객체를 해제하고 FreeType 라이브러리를 닫습니다. 전역 `Res`의 수명이 끝날 때
[`ExImage` 소멸자](../../libex2/eximage.cpp#L12)가 이미지 표면과 픽셀 저장 공간을 해제합니다.

[이전 · 그리기와 부분 갱신](04-rendering-damage.md) · [목차](README.md) · [다음 · 메시지 필터와 모달 팝업](06-filters-and-modals.md)
