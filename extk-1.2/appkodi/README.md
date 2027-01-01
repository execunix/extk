# appkodi · extk 미디어 센터

[English](README.en.md)

appkodi는 `libex2`와 `libexux`로 만든 Linux 미디어 플레이어입니다.
화면 전환과 미디어 탐색은 Kodi 방식을 따르고, 기본 XML 스킨은 Winamp 클래식풍으로 꾸몄습니다.
1280×720 화면에 어두운 금속 패널, 녹색 LCD, 물리 버튼을 닮은 재생 조작부와 재생 목록을
배치했습니다.
키보드와 마우스를 모두 지원하며 Winamp 리소스나 `.wsz` 파일을 사용하지 않습니다.
[Kodi](https://kodi.tv) ·
[Winamp 데스크톱 도움말](https://support.winamp.com/winamp-desktop-player-for-windows)

| 야간 재생 화면 (기본) | 주간 재생 화면 |
|---|---|
| ![야간 테마의 재생 화면](doc/nowplaying.png) | ![주간 테마의 재생 화면](doc/nowplaying-day.png) |

| 홈 | 미디어 브라우저 |
|---|---|
| ![홈 화면](doc/home.png) | ![미디어 브라우저](doc/media.png) |
| **슬라이드쇼** | **설정** |
| ![슬라이드쇼](doc/slideshow.png) | ![설정](doc/settings.png) |

## Kodi와의 대응

| Kodi | appkodi |
|---|---|
| 스킨 XML (`Home.xml`, `MyMusicNav.xml` …) | `skin/*.xml`: libexux UI 문서. 시작할 때 `ExDoc`으로 로드하므로 XML을 수정한 뒤 재실행하면 재컴파일 없이 반영됩니다 |
| 윈도우 매니저 (윈도우 ID, 뒤로 가기 스택) | `App`: `activate()` / `goHome()` / `back()` 스택, 전역 키 맵, 알림(토스트) |
| 홈 메뉴 + 최근 추가 위젯 | `HomeWindow`: 동영상/음악/사진/파일/설정/종료, 최근 추가된 미디어, 시계, 재생 중 바 |
| 파일 모드 미디어 화면, 소스 (`sources.xml`) | `MediaWindow`: 소스 → 폴더 → 파일, 종류별 필터, 이름/날짜/크기 정렬, 커버 아트 |
| 플레이어 코어 / 외부 플레이어 (`playercorefactory.xml`) | `Player`: mpv → ffplay → GStreamer(`gst-launch-1.0 playbin`) 자동 선택 또는 사용자 지정 명령 |
| 재생 목록, 반복, 셔플, OSD | `NowPlayingWindow`: 진행 표시줄, 이전/일시 정지/정지/다음, 재생 목록 |
| 사진 슬라이드쇼 | `SlideshowWindow`에서 PNG, 베이스라인 JPEG, BMP, GIF의 첫 프레임과 Classic TIFF의 첫 페이지를 표시합니다. |
| `guisettings.xml` | `$XDG_CONFIG_HOME/appkodi/appkodi.ini`, 미설정 시 `~/.config/appkodi/appkodi.ini` |

## 빌드와 실행

x86-64 Linux에서 저장소 루트를 기준으로 다음 명령을 실행해주세요.
appkodi는 별도 빌드 대상이므로 `make`에 `appkodi`를 지정합니다.
스킨과 위젯은 두 구성 모두 EXGL로 그립니다.
스냅샷은 기본값 `CONF_CAIRO=y`에서 Cairo로 저장합니다.
`extk-1.2/`에서 `make CONF_CAIRO=n CONF_X11=y appkodi`로 빌드하면
[ExHost::renderPng()](../libex2/exux/exhost.cpp)로 PNG를 저장합니다.

```sh
cd extk-1.2
make CONF_X11=y -j"$(nproc)" appkodi      # X11 윈도우에서 실행할 앱 빌드
out/dbg/appkodi_x11_x64_a.bin --skin appkodi/skin

make -C appkodi CONF_X11=y test           # 스냅샷, 키 입력, 플레이어, 잘못된 스킨 회귀 테스트
make CONF_X11=n -j"$(nproc)" appkodi      # 디스플레이 없이 검증할 앱 빌드
make -C appkodi CONF_X11=n test
```

```
appkodi [--skin DIR] [--config FILE] [--snapshot DIR]
appkodi --check-skin DIR
  --skin DIR       스킨 문서 디렉터리 (home.xml, media.xml, ...)
  --config FILE    설정 파일 (기본 경로는 위 표 참고)
  --snapshot DIR   디스플레이 없이 모든 화면을 DIR/*.png로 렌더링하고 종료 (재생 프로세스는 실행하지 않음)
  --check-skin DIR 디스플레이·설정 없이 appkodi가 요구하는 스킨 구조와 이벤트 연결 검사
```

- `make CONF_X11=n appkodi`로 빌드하면 `--snapshot`과 `--check-skin`을 사용할 수 있습니다.
- 스냅샷에는 재생 가능한 음악 목록과 디코딩 가능한 사진이 필요합니다.
  샘플로 재현하려면 `make -C appkodi CONF_X11=y snapshot`을 실행합니다.
  결과 디렉터리는 자동으로 만들며 화면을 준비하지 못하면 오류를 반환합니다.
- 스킨의 폰트는 `../../appdemo/res/font/`(NanumGothic)를 상대 경로로 참조합니다.
  스킨 디렉터리를 옮길 때는 폰트 경로도 함께 고칩니다.

## 주간·야간 테마

`S`로 설정을 열고 **화면 테마** 스위치를 누릅니다.
키보드에서는 `↑`/`↓`로 화면 테마를 선택하고 `←`로 야간, `→`로 주간을 적용하거나 `Enter`로
전환합니다.
기본값은 **야간**이며 기존 흑연색 콘솔과 라임 LCD를 유지합니다.
**주간**은 밝은 은색 패널, 짙은 글자와 녹색 강조색을 사용합니다.
사진과 앨범 아트의 원본 색은 바뀌지 않습니다.

테마는 재생이나 목록 선택을 초기화하지 않고 즉시 바뀝니다.
선택은 `theme=night` 또는 `theme=day`로 설정 파일에 저장되며 다음 실행과 `--snapshot`에 적용됩니다.
설정의 기본값 복원은 테마를 야간으로 되돌립니다.

## 조작

왼쪽 위 **홈** 아이콘은 이전 화면 이력을 비우고 홈으로 바로 이동합니다.
하위 화면의 **뒤로** 화살표는 이력을 한 단계만 되돌립니다.
미디어 브라우저에서 `Backspace`로 상위 폴더를 여는 동작과는 별개입니다.
두 버튼 모두 재생과 대기열을 유지합니다.
슬라이드쇼에서는 사진 정보를 숨겨도 버튼을 사용할 수 있습니다.

| 키 | 동작 |
|---|---|
| `↑` `↓` `PageUp` `PageDown` `Home` `End` | 목록 이동. `↑`·`↓`는 끝에서 순환하고, 나머지는 페이지 또는 목록의 처음·끝으로 이동 |
| `Enter` | 선택: 폴더 열기, 재생, 사진 보기 |
| `Backspace` | 상위 폴더 (소스 목록에서는 이전 화면) |
| `Esc`, 마우스 오른쪽 클릭 | 이전 화면 |
| `Space`, `P` | 일시정지 / 재생 |
| `X` | 정지 |
| `.` / `,` | 다음 / 이전 곡 (3초 이상 재생했으면 `,`는 처음부터) |
| `Tab` | 재생 화면 |
| `+` / `-` | 음량 (다음 곡부터 적용) |
| `S` | 설정 |
| `Q` | (미디어 화면) 선택한 음원·동영상을 대기열에 추가. 폴더면 현재 필터를 통과하는 바로 아래의 음원·동영상만 추가 |
| `◀` `▶` | 홈: 메뉴 ↔ 최근 항목 포커스, 미디어 브라우저: 정렬 변경, 재생 화면: 이전/다음 곡, 슬라이드쇼: 이전/다음 사진, 설정: 값 변경 |
| `↑` `↓` `Enter`, `R` / `D` | (설정) 값을 바꾸거나 작업 행 실행. `R`은 라이브러리 다시 읽기, `D`는 소스를 보존한 채 설정을 기본값으로 돌리기 |
| `I`, `Enter` | (슬라이드쇼) 정보 표시 전환 |
| 마우스 휠 | 목록 스크롤, 슬라이드쇼 넘기기 |

미디어 브라우저에서 음악을 시작하면 목록에 머물고 하단에 재생 중 표시가 나옵니다.
홈의 최근 항목에서 재생을 시작하거나 미디어 브라우저에서 동영상을 시작하면 재생 화면으로 이동합니다.
영상 자체는 외부 플레이어의 윈도우에 나옵니다.

## 설정 파일

처음 실행하면 기본값으로 만들어집니다.
소스 경로는 appkodi를 종료한 뒤 이 파일에서 편집합니다.
주석은 `#` 또는 `;`로 시작하는 별도 줄에 쓰고, 값 뒤에 붙이지 않습니다.

```ini
# auto | mpv | ffplay | gstreamer | custom
player=auto
player.custom=mpv --fs {file}
volume=80
slideshow=5
hidden=0
repeat=0
shuffle=0
theme=night
# 0 이름, 1 날짜, 2 크기
sort=0
# 여러 소스는 세미콜론으로 구분
source.video=~/Videos;/media/usb/movies
source.music=~/Music
source.pictures=~/Pictures
```

- **미디어 분류(확장자)** · 동영상 `mp4 m4v mkv avi mov webm mpg mpeg ts m2ts wmv flv ogv 3gp vob`,
  음악 `mp3 flac wav ogg oga m4a aac opus wma ape aiff mka`, 사진 `jpg jpeg png bmp gif tif tiff`.
  [ExImage](../docs/refdoc/ko/api/ExImage.md#load)는 GIF87a·GIF89a의 첫 프레임과
  Classic TIFF의 첫 페이지만 읽습니다.
  슬라이드쇼는 파일 단위로 넘어갑니다.
  사진 정보에는 TIFF 첫 페이지의 너비와 높이를 표시합니다.
  `CONF_IMM_GIF=n`이면 GIF를, `CONF_IMM_TIFF=n`이면 TIFF를 사진 분류와 커버 검색에서 제외합니다.
  두 옵션의 기본값은 `y`이며 `CONF_CAIRO`와 독립적입니다.
  프로그레시브 JPEG는 확장자가 같아 목록에 보이더라도 PNG 또는 베이스라인 JPEG로 변환해야 합니다.
- **커버 아트** · 미디어와 같은 폴더에서 `folder`, `cover`, `front`, `poster`라는 이름의
  `.jpg`와 `.png` 파일을 먼저 찾습니다.
  없으면 `.gif`, `.tif`, `.tiff` 순으로 검색합니다.
  각 확장자에서 `folder`, `cover`, `front`, `poster`, `Folder`, `Cover` 순으로 찾습니다.
- **최근 추가:** 소스 아래를 깊이 4, 소스당 항목 5000개까지 훑어 수정 시각이 최신인 30개를 보여
  줍니다.
  설정의 "라이브러리 다시 읽기"로 갱신합니다.

## 소스 구성

[일반 실행](src/main.cpp)에서는 [ExHost::runGui()](../docs/refdoc/ko/api/ExHost.md#rungui)가
시작한 GUI 스레드에서 윈도우를 열고 입력과 재생 상태를 처리합니다.
`--snapshot`과 `--check-skin`은 별도 GUI 스레드 없이 메인 스레드에서 실행합니다.

| 파일 | 내용 |
|---|---|
| `src/main.cpp` | 인자 처리, `ExHost` 윈도우, 입력 콜백 연결 |
| `src/gui.h/.cpp` | `GuiWindow`(스킨 로드, 핸들러 바인딩), `App`(화면 스택, 키 맵, 토스트, 동적 이미지, 스냅샷), 텍스트 말줄임 등 공용 헬퍼 |
| `src/windows.h/.cpp` | 홈, 미디어, 재생 화면, 슬라이드쇼, 설정 화면 |
| `src/player.h/.cpp` | 외부 플레이어 프로세스 관리, 재생 목록, 반복/셔플 |
| `src/library.h/.cpp` | 디렉터리 목록, 확장자 분류, 자연 정렬, 최근 항목, 커버 탐색, WAV 길이, 이미지 해상도 |
| `src/settings.h/.cpp` | ini 읽기/쓰기 |
| `skin/*.xml` | 화면 정의 (extkbldr로 편집·미리보기) |
| `skin/day.palette` | 화면 XML에 지정한 야간 색의 주간 대응표 |
| `test/mkmedia.py` | 샘플 라이브러리 생성 (WAV, PNG, 커버, 빈 동영상 파일) |
| `test/snapshot.sh` | 샘플 라이브러리로 모든 화면을 PNG로 렌더링 |
| `test/selftest.cpp` | 키 입력 회귀 테스트. 실제 자식 프로세스로 재생, 정지, 오류, 셔플과 대기열, 설정 변경을 확인 |
| `test/check_cli.py` | appkodi 스킨 계약 검사와 스냅샷 CLI 회귀 테스트 |

### 스킨 편집

[`Gui::fit()`](src/gui.cpp)은 긴 레이블과 목록 항목을 글자 경계에서 줄입니다.
말줄임표를 붙인 문자열의 너비를 다시 측정해 표시 영역에 맞춥니다.
말줄임표도 들어가지 않으면 빈 문자열을 반환합니다.

스킨은 libexux의 XML 문서이므로 extkbldr에서 바로 편집할 수 있습니다.
x86-64 Linux에서 위의 X11용 appkodi를 빌드한 뒤 `extk-1.2/`에서 실행해주세요.

```sh
make CONF_X11=y extkbldr
out/dbg/extkbldr_x11_x64_a.bin appkodi/skin/media.xml          # GUI 빌더
out/dbg/extkbldr_x11_x64_a.bin preview appkodi/skin/home.xml   # 저장하면 다시 로드
for file in appkodi/skin/*.xml; do
    out/dbg/extkbldr_x11_x64_a.bin check "$file" || break       # 한 파일씩 문서 검증
done
out/dbg/appkodi_x11_x64_a.bin --check-skin appkodi/skin         # 앱이 요구하는 위젯과 이벤트 검증
```

`extkbldr check`는 일반 UI 문서를 검사합니다.
`--check-skin`은 앱이 요구하는 위젯 ID, 타입, 이벤트와 핸들러 연결까지 확인합니다.
예를 들어 `tabSort`는 `TabBar`여야 하며 `onChange="sortChanged"`를 유지해야 합니다.
[GuiWindow::bind()](src/gui.cpp)는 이 이름을 확인한 뒤 `ExEvent::Change`에 콜백을 연결합니다.
콜백은 이벤트를 보낸 위젯을 `ExBasic&`로 받습니다.

[미디어 화면](skin/media.xml)의 `<Image id="imgThumb">`과 `<Label>`은 모두 `ExLabel`을 만듭니다.
[화면 코드](src/windows.cpp)는 `req<ExLabel>("imgThumb")`으로 위젯을 찾아 `setSrc()`로
썸네일을 지정합니다.
`<Button>`은 `ExBasic`을 직접 상속한 `ExXmlButton`을 만듭니다.

색·글꼴·문구는 교체할 수 있습니다.
설정의 키보드 포커스는 첫 행 `y=8`, 행 간격 72px에 맞춰 이동합니다.

XML에는 야간 색을 적습니다.
앱은 `day.palette`의 각 줄에 있는 `#RRGGBB #RRGGBB` 쌍을 야간·주간 색으로 읽습니다.
`;` 뒤는 주석이며 대응표에 없는 색과 기존 알파값은 유지됩니다.
팔레트를 쓰려면 `settings.xml`에 `onChange="themeChanged"`인 `Switch` `swTheme`과 `Label`
`lblTheme`을 선언합니다.
`extkbldr preview`는 XML에 적힌 야간색을 보여 줍니다.
주간색은 appkodi에서 확인합니다.
사용자 스킨에 대응표를 넣지 않으면 원래 색을 그대로 사용하고 테마 전환은 비활성화됩니다.

상단 탐색을 쓰려면 `btnNavHome`과 `btnNavBack`을 `Button`으로 함께 선언하고 각각
`onClick="navHomeClicked"`, `onClick="navBackClicked"`를 연결합니다.
두 버튼을 모두 생략한 기존 사용자 스킨은 키보드 탐색을 그대로 쓸 수 있습니다.
기본 스킨은 저장소에 포함된 `MaterialIcons-Regular.ttf`를 참조하며, 이 아이콘 글꼴이 없으면
appkodi에서 `홈`과 `←`로 표시합니다.

`ExDoc::build()`는 문서마다 공유 리소스(`ExRes`)를 다시 읽으므로 모든 스킨 문서에 같은 폰트를
선언합니다.
썸네일, 커버, 슬라이드 이미지(`thumb`, `cover`, `slide`)는 문서를 모두 로드한 뒤 appkodi가
등록합니다.

## 재생 방식과 제약

- **외부 플레이어** · 외부 플레이어는 별도 프로세스 그룹에서 실행됩니다.
  일시정지와 재개는 `SIGSTOP`과 `SIGCONT`를 사용합니다.
  정지와 곡 전환은 이전 프로세스를 GUI에서 기다리지 않고 그룹에 종료를 요청한 뒤 타이머에서
  정리합니다.
  약 0.5초 동안 종료하지 않으면 `SIGKILL`을 보냅니다.
  종료 코드가 0이고 다음 곡이 있으면 이어서 재생하며, 다음 곡이 없으면 정지합니다.
  재생 실패는 오류로 표시합니다.
- **대기열과 셔플** · 폴더 추가는 한 번에 목록에 반영됩니다.
  셔플은 재생 목록의 각 항목을 한 바퀴에 한 번씩 재생하며, 반복이 꺼져 있으면 마지막 항목 뒤에
  정지합니다.
- **재생 위치:** 플레이어와 통신하지 않으므로 경과 시간은 시계로 계산합니다(일시정지 시간 제외).
  전체 길이는 WAV 헤더에서만 읽고, 그 외 형식은 `--:--`로 표시합니다.
- **탐색(seek)과 실시간 음량 변경은 없습니다.** 음량은 mpv·ffplay·GStreamer에서 다음 곡을 시작할 때
  전달합니다.
  사용자 지정 명령에는 음량 인자를 자동으로 추가하지 않습니다.
- **동영상 화면** · 외부 플레이어가 영상을 디코딩해 자체 윈도우에 표시합니다.
  libex2는 영상을 디코딩하지 않습니다.
- **Windows** · appkodi는 POSIX API(`posix_spawn`, `waitid`, 시그널)로 프로세스를 관리하므로
  Visual Studio 프로젝트를 제공하지 않습니다.

## 화면 갱신과 검증

스킨은 시작할 때 로드합니다.
화면을 전환할 때 XML을 다시 읽거나 500ms 재생 표시 주기를 기다리지 않습니다.
미디어 목록을 처음 만들 때는 UI 스레드가 디렉터리를 탐색하고 항목을 정렬하며 텍스트를 측정합니다.
새 커버 이미지와 사진도 같은 스레드에서 디코딩합니다.
이 작업이 길어지면 전환의 첫 프레임도 늦어집니다.

Linux X11에서는 libexux가 갱신 영역을 화면 밖 Pixmap에 먼저 전송한 뒤 윈도우에 한 번에 반영합니다.
이렇게 하면 화면 전환 중 윈도우 아래쪽에 이전 화면이 남지 않습니다.
목록과 이미지는 이전과 같이 동기 방식으로 준비합니다.
라이브러리의 실제 윈도우 전송 검증은 [libexux 테스트 안내](../libex2/exux/README.md#빌드와-검증)를
확인하면 됩니다.

두 빌드에서 모두 디스플레이 없이 `test`를 실행할 수 있습니다.
샘플 생성과 CLI 검사에는 Python 3가 필요합니다.
잘못된 스킨, 저장된 테마, 탐색 중 유지되는 재생 상태, 스냅샷 실패를 검사합니다.
Linux X11 윈도우에서는 GStreamer `fakesink`로 WAV를 재생하면서 키보드 탐색과 마우스 버튼을
확인했습니다.
실제 오디오 출력과 mpv·ffplay는 확인 범위에 포함하지 않았습니다.
