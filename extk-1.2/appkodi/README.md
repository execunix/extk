# appkodi: extk 미디어 센터

리눅스 미디어 센터 [Kodi](https://kodi.tv)의 구조를 참고해 `libex2`와 `libexui`로 만든 10-foot UI 미디어 플레이어입니다.
TV 리모컨처럼 키보드만으로 조작할 수 있고, 마우스도 지원합니다.

![홈 화면](doc/home.png)

| 미디어 브라우저 | 재생 화면 |
|---|---|
| ![미디어 브라우저](doc/media.png) | ![재생 화면](doc/nowplaying.png) |
| **슬라이드쇼** | **설정** |
| ![슬라이드쇼](doc/slideshow.png) | ![설정](doc/settings.png) |

## Kodi와의 대응

| Kodi | appkodi |
|---|---|
| 스킨 XML (`Home.xml`, `MyMusicNav.xml` …) | `skin/*.xml`: libexui UI 문서. 실행 중 `ExUiDoc`으로 로드하므로 재컴파일 없이 스킨을 바꿀 수 있습니다 |
| 윈도우 매니저 (윈도우 ID, 뒤로 가기 스택) | `App`: `activate()` / `back()` 스택, 전역 키 맵, 알림(토스트) |
| 홈 메뉴 + 최근 추가 위젯 | `HomeWindow`: 동영상/음악/사진/파일/설정/종료, 최근 추가된 미디어, 시계, 재생 중 바 |
| 파일 모드 미디어 창, 소스 (`sources.xml`) | `MediaWindow`: 소스 → 폴더 → 파일, 종류별 필터, 이름/날짜/크기 정렬, 커버 아트 |
| 플레이어 코어 / 외부 플레이어 (`playercorefactory.xml`) | `Player`: mpv → ffplay → GStreamer(`gst-launch-1.0 playbin`) 자동 선택 또는 사용자 지정 명령 |
| 재생 목록, 반복, 셔플, OSD | `NowPlayingWindow`: 진행 바, 이전/일시정지/정지/다음, 재생 목록 |
| 사진 슬라이드쇼 | `SlideshowWindow`: `ExImage`로 직접 디코딩(PNG, JPEG, GIF, BMP) |
| `guisettings.xml` | `~/.config/appkodi/appkodi.ini` |

## 빌드와 실행

```sh
cd extk-1.2
make CONF_X11=y -j$(nproc)               # libex2 → libexui → appkodi (X11 창)
out/appkodi_x11_x64.bin                   # 스킨은 실행 파일 기준 ../appkodi/skin 에서 찾습니다

make -C appkodi CONF_X11=y test           # 샘플 미디어 생성 → 전 화면 스냅샷 → 키 입력 자가 테스트
```

```
appkodi [--skin DIR] [--config FILE] [--snapshot DIR]
  --skin DIR       스킨 문서 디렉터리 (home.xml, media.xml, ...)
  --config FILE    설정 파일 (기본: $XDG_CONFIG_HOME/appkodi/appkodi.ini)
  --snapshot DIR   디스플레이 없이 모든 화면을 DIR/*.png로 렌더링하고 종료 (재생 프로세스는 실행하지 않음)
```

- 프레임버퍼 빌드(`make`)에서는 `ExUiHost`에 디스플레이 백엔드가 없으므로 `--snapshot`만 동작합니다.
- 스킨의 폰트는 `../../appdemo/res/font/`(NanumGothic)를 상대 경로로 참조합니다. 스킨 디렉터리를 옮길 때는 폰트 경로도 함께 고칩니다.

## 조작 (Kodi 기본 키맵 기준)

| 키 | 동작 |
|---|---|
| `↑` `↓` `PageUp` `PageDown` `Home` `End` | 목록 이동 (위/아래 끝에서 순환) |
| `Enter` | 선택: 폴더 열기, 재생, 사진 보기 |
| `Backspace` | 상위 폴더 (소스 목록에서는 이전 화면) |
| `Esc`, 마우스 오른쪽 클릭 | 이전 화면 |
| `Space`, `P` | 일시정지 / 재생 |
| `X` | 정지 |
| `.` / `,` | 다음 / 이전 곡 (3초 이상 재생했으면 `,`는 처음부터) |
| `Tab` | 재생 화면 |
| `+` / `-` | 음량 (다음 곡부터 적용) |
| `S` | 설정 |
| `Q` | (미디어 창) 대기열에 추가. 폴더면 안의 파일 전부 |
| `◀` `▶` | 홈: 메뉴 ↔ 최근 항목 포커스, 미디어 창: 정렬 변경, 재생 화면: 이전/다음 곡, 슬라이드쇼: 이전/다음 사진, 설정: 값 변경 |
| `I`, `Enter` | (슬라이드쇼) 정보 표시 전환 |
| 마우스 휠 | 목록 스크롤, 슬라이드쇼 넘기기 |

음악은 재생해도 목록에 머물고(하단에 재생 중 표시), 동영상은 재생 화면으로 이동합니다. 영상 자체는 외부 플레이어의 창에 나옵니다.

## 설정 파일

처음 실행하면 기본값으로 만들어집니다. 소스 경로는 텍스트 입력 위젯이 없어 파일에서 편집합니다(appkodi를 끈 상태에서).

```ini
player=auto                  # auto | mpv | ffplay | gstreamer | custom
player.custom=mpv --fs {file}
volume=80                    # 0..100, 곡을 시작할 때 플레이어에 전달
slideshow=5                  # 초
hidden=0                     # 숨김 파일 표시
repeat=0
shuffle=0
sort=0                       # 0 이름, 1 날짜, 2 크기
source.video=~/Videos;/media/usb/movies     # ';'로 여러 개
source.music=~/Music
source.pictures=~/Pictures
```

- **미디어 분류(확장자):** 동영상 `mp4 m4v mkv avi mov webm mpg mpeg ts m2ts wmv flv ogv 3gp vob`, 음악 `mp3 flac wav ogg oga m4a aac opus wma ape aiff mka`, 사진 `jpg jpeg png gif bmp`.
- **커버 아트:** 미디어와 같은 폴더의 `folder.jpg`, `cover.jpg`, `front.jpg`, `poster.jpg`(및 `.png`)를 씁니다.
- **최근 추가:** 소스 아래를 깊이 4, 소스당 항목 5000개까지 훑어 수정 시각이 최신인 30개를 보여 줍니다. 설정의 "라이브러리 다시 읽기"로 갱신합니다.

## 소스 구성

| 파일 | 내용 |
|---|---|
| `src/main.cpp` | 인자 처리, `ExUiHost` 창, 입력 콜백 연결 |
| `src/gui.h/.cpp` | `GuiWindow`(스킨 로드, 핸들러 바인딩), `App`(윈도우 스택, 키 맵, 토스트, 동적 이미지, 스냅샷), 텍스트 말줄임 등 공용 헬퍼 |
| `src/windows.h/.cpp` | 홈, 미디어, 재생 화면, 슬라이드쇼, 설정 윈도우 |
| `src/player.h/.cpp` | 외부 플레이어 프로세스 관리, 재생 목록, 반복/셔플 |
| `src/library.h/.cpp` | 디렉터리 목록, 확장자 분류, 자연 정렬, 최근 항목, 커버 탐색, WAV 길이, 이미지 해상도 |
| `src/settings.h/.cpp` | ini 읽기/쓰기 |
| `skin/*.xml` | 화면 정의 (extkbldr로 편집·미리보기) |
| `test/mkmedia.py` | 샘플 라이브러리 생성 (WAV, PNG, 커버, 빈 동영상 파일) |
| `test/snapshot.sh` | 샘플 라이브러리로 모든 화면을 PNG로 렌더링 |
| `test/selftest.cpp` | 키 입력 회귀 테스트: 화면 전환, 실제 자식 프로세스로 재생/일시정지(SIGSTOP)/자동 다음 곡/정지/오류 처리 |

### 스킨 편집

스킨은 일반 libexui 문서이므로 extkbldr로 바로 편집할 수 있습니다.

```sh
out/extkbldr_x11_x64.bin appkodi/skin/media.xml          # GUI 빌더
out/extkbldr_x11_x64.bin preview appkodi/skin/home.xml   # 저장하면 다시 로드
out/extkbldr_x11_x64.bin check appkodi/skin/*.xml        # 검증
```

appkodi는 코드에서 쓰는 위젯 id와 핸들러 이름(`lstMenu`, `menuClicked` 등)이 스킨에 없으면 시작할 때 누락 목록을 출력하고 종료합니다. 위치, 크기, 색, 글꼴, 문구는 자유롭게 바꿀 수 있습니다.

`ExUiDoc::build()`는 문서마다 공유 리소스(`ExUiRes`)를 다시 읽으므로 모든 스킨 문서에 같은 폰트를 선언합니다.
썸네일, 커버, 슬라이드 이미지(`thumb`, `cover`, `slide`)는 문서를 모두 로드한 뒤 appkodi가 등록합니다.

## 재생 방식과 제약

- **외부 플레이어:** 플레이어는 자기 프로세스 그룹의 자식 프로세스로 실행됩니다. 일시정지/재개는 그룹에 `SIGSTOP`/`SIGCONT`, 정지는 `SIGTERM`(0.5초 뒤 `SIGKILL`)을 보냅니다. 종료 코드 0이면 다음 곡으로 넘어가고, 그 외에는 오류 알림 후 정지합니다.
- **재생 위치:** 플레이어와 통신하지 않으므로 경과 시간은 시계로 계산합니다(일시정지 시간 제외). 전체 길이는 WAV 헤더에서만 읽고, 그 외 형식은 `--:--`로 표시합니다.
- **탐색(seek)과 실시간 음량 변경은 없습니다.** 음량은 다음 곡을 시작할 때 적용됩니다.
- **동영상 화면:** 영상은 appkodi 창이 아니라 플레이어의 창에 표시됩니다(libex2 안에서 디코딩하지 않음).
- **Windows:** 프로세스 관리가 POSIX(`fork`, `waitpid`, 시그널) 기반이라 Visual Studio 프로젝트는 만들지 않았습니다.
- **검증 범위:** 자가 테스트는 소리 없는 사용자 지정 명령(`sh -c 'sleep 0.3'`)으로 프로세스 흐름을 확인합니다. `gst-launch-1.0 playbin` 명령 형식(한글·공백 경로의 URI 인코딩, `volume`)은 출력 장치를 `fakesink`로 바꿔 끝까지 재생되고 종료 코드 0인 것을 확인했습니다. mpv와 ffplay는 개발 환경에 설치되어 있지 않아 확인하지 못했습니다.
