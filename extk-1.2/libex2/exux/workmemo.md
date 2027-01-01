# libexux 작업 메모

[English](workmemo.en.md)

[변경 이력](../../docs/refdoc/libexux.md) · [API 색인](../../docs/refdoc/ko/api/README.md) ·
[앱 색인](../../docs/refdoc/ko/app/README.md) · [빌드와 검증](README.md#빌드와-검증)

**개발 시작일** 2026-12-19 · **경로** `extk-1.2/`

## 소스 구성

- 기본 API와 툴킷은 클래스와 타입에 `Ex`, 소스와 헤더 파일명에 `ex` 접두어를 씁니다.
  [ExBasic과 ExLabel](exbasic.h)은 [exbasic.cpp](exbasic.cpp)와
  내부 헤더 [exbasic_p.h](exbasic_p.h)를 사용합니다.
  위젯 이벤트 열거형 `ExEvent`와 `ExEventBit()`는 [excore.h](excore.h)에 둡니다.
  [연결과 수명](../excu/exlink.h), [포커스](../extk/exfocus.h),
  [화면 변환](../extk/exscreen.h)의 소스와 헤더는 모두 `libex2/`에 둡니다.
- [extk2.h](../extk/extk2.h)를 포함하는 GUI 앱은 [빌드 설정](../../mkcore/config.mk)의
  `EXTK_INCS`로 `libex2/excu/`, `libex2/exgl/`, `libex2/extk/`에서 헤더를 찾습니다.
  [ExButton](exbutton.h)과 [ExButtonGroup](exbuttongroup.h) 같은
  확장 위젯은 `libex2/exux/`에 둡니다.
- 공용 위젯은 [exux2.h](exux2.h)를, XML 화면과 프로젝트는
  [exbuilder.h](exbuilder.h)를 포함합니다.
  두 헤더에는 `libex2/exux/`를 검색 경로에 추가한 `EXUX_INCS`를 사용합니다.
  공용 위젯과 XML 화면은 [EXGL](README.md#버튼과-리스트뷰의-렌더러-선택)로 그립니다.
  정적 링크 순서는 `libexux`, `libex2`, 시스템 라이브러리 순입니다.
- [`extk-1.2/libex2/exux/`](./)의 [Makefile](Makefile)은 확장 위젯과 빌더 런타임을
  `libexux`로 함께 빌드합니다.
  [테스트](tests/)와 안내서도 같은 디렉터리에 둡니다.
  편집기와 예제는 [`extk-1.2/extkbldr/`](../../extkbldr/)에서 관리합니다.
  [상위 Makefile](../../Makefile)에서 `make extkbldr`로 편집기를 빌드합니다.

## 화면과 프로젝트

- [위젯 갤러리](../../extkbldr/ui/widgets.xml)에서 [표준 위젯 21종](../../extkbldr/WIDGETS.md)의
  속성과 이벤트를 확인해주세요.
  `<Image>`는 `ExLabel::createImage()`로, `<Label>`은 `ExLabel::create()`로 생성합니다.
  [ExClass](excore.h)를 바꿀 때는 XML 로더의 `create`와 [생성 코드](excodegen.cpp)의
  `cppFactory`가 같은 생성 함수를 선택하는지 확인합니다.
  두 태그 모두 `src`와 `fit`을 지원하며 `text`, `align`, `valign`은 `<Label>`에서만 지정합니다.
  XML의 `<Button>`은 `ExXmlButton`에 대응합니다.
  [ExTextField](extextfield.h)는 한 줄과 여러 줄 입력을 처리하고
  [ExTextEditor](extexteditor.h)는 문서 편집을 지원합니다.
- [exRegisterBuiltins()](exbasic.cpp)에 위젯을 등록하면 편집기가
  [UiEditor::canPlace()](../../extkbldr/src/editor.cpp)로 배치 대상을 고릅니다.
  `Screen`은 새 문서에만 씁니다.
  초기 크기와 속성은 같은 파일의 `kDefaults`에 지정하고, x86-64 호스트의 `extk-1.2/`에서
  `out/dbg/extkbldr_x11_x64_a.bin classes --md > extkbldr/WIDGETS.md`로 목록을 갱신해주세요.
  표는 그대로 두고 위젯 설명은 문장마다 줄을 바꿔주세요.
- [ExXmlListView](exxmllistview.cpp)는 내부 모델이 행 문자열을 보관합니다.
  [ExListView](exlistview.cpp)와 위아래 버튼은 초기화할 때
  [ExBasic::inheritedResources()](exbasic.cpp)로 가장 가까운 `ExBasic`의 리소스를 공유합니다.
  항목을 그릴 때 그 리소스에서 기본 글꼴을 조회하므로 글꼴이 바뀌어도 이전 포인터를 쓰지
  않습니다.
  [ExXmlSurface](exxmlsurface.cpp)는 첫 프레임을 표시할 때 안내 문구를 지웁니다.
  [ExXmlDialog](exxmldialog.cpp)는 `open()` 중에만 자식들과 함께 `ExDialog` 배경 아래로 이동합니다.
  [exDocumentChild()](exbasic_p.h)는 이때도 ID 검색, 콜백 바인딩과 앵커 배치가 같은 문서 트리를
  사용하도록 합니다.
- [ExProjectView](exprojectview.cpp)는 [ExDoc::buildIsolated()](exdoc.h)로 화면별 글꼴과 이미지를
  분리합니다.
  [ExRes::ensureDefaultFont()](excore.cpp)는 기본 글꼴이 없을 때 `EX_FONT`, 리소스의
  `font/NanumGothic.ttf`, 시스템 글꼴 순으로 찾습니다.
- [설정 프로젝트](../../extkbldr/ui/settings-project/settings-demo.xml)를 열고 `Ctrl+T`로
  시작 화면에서 대화상자를 열고 닫아 봅니다.
  대화상자를 닫으면 포커스가 시작 화면으로 돌아갑니다.
- [프로젝트 저장](exproject.cpp) 중 파일 교체에 실패하면 백업에서 복원을 시도합니다.
  프로세스가 강제 종료되면 여러 파일의 일괄 복구를 보장하지 않습니다.
- [코드 생성](../../extkbldr/src/projectgen.cpp) 시 `gen`은 사용자 파일을 보존합니다.
  `--force`는 사용자 파일도 덮어씁니다.
  Linux X11에서 생성 앱의 빌드만 확인하려면
  [build-run](../../docs/refdoc/ko/app/extkbldr.md#options)에 `--build-only`를 지정합니다.

## 편집기와 파일 저장

- [ExTk 아이콘](../../extkbldr/src/editoricon.cpp)은 설치된 글꼴에 의존하지 않습니다.
  `CONF_CAIRO=y`에서는 Cairo로, `n`에서는 EXGL로 그립니다.
  [X11 호스트](exhost_x11.cpp)는 `_NET_WM_NAME`에 UTF-8 제목을 쓰고 기존 윈도우 관리자용 `WM_NAME`도
  함께 갱신합니다.
- [글자 크기 조절](../../extkbldr/src/workbench.cpp)에서 설계 캔버스는 제외합니다.
  속성 패널과 메뉴를 새로 만들 때는 기존 크기 조절 값을 반영하고, 소스 본문은
  [TextEditor::setEditorFontSize()](../../extkbldr/src/texteditor.cpp)로 문자 폭과 줄 높이를 함께
  갱신합니다.
- [왼쪽 도구 모음과 두 편집 탭](../../extkbldr/src/workbench.cpp)은 설계 문서와 텍스트 버퍼를 별도로
  유지합니다.
  빌더 색상은 [editorstyle.h](../../extkbldr/src/editorstyle.h)에 두고 화면에 적용하는 테마를 바꾸지
  않습니다.
- Linux의 [파일 대화상자](../../extkbldr/src/filedlg_posix.cpp)는 `ExDialog`를 사용합니다.
  열려 있을 때는 글자 크기 단축키를 제외한 키와 휠을 대화상자에 먼저 전달합니다.
  처리하지 않은 키는 `ExHost`가 모달 포커스 범위에서 처리합니다.
- [단일 파일 저장](exproject.cpp)은 임시 파일 작성과 권한 복사를 마쳐야 원본을 교체합니다.
  [텍스트 편집기](../../extkbldr/src/texteditor.cpp)는 같은 파일에 저장하기 전에 읽어 둔 내용과
  디스크 파일을 비교합니다.
  설계 탭에서 XML 소스를 편집할 때는 저장 전에 문서와 프로젝트의 연결을 검사합니다.
- x86-64 호스트의 `extk-1.2/`에서 `make -C extkbldr CONF_X11=y test`를 실행해주세요.
  [통합 시험](../../extkbldr/test/editor_main.cpp)에서 검색 결과의 한글 열 위치, 파일 대화상자 취소,
  미저장 내용 보호와 저장 후 설계 화면 갱신을 확인합니다.

## 한글 입력과 표시

- [ExInputMethod](extextinput.cpp)는 윈도우마다 한 개씩 엽니다.
  X11에서는 이벤트 마스크를 설정한 뒤 열고 디스플레이를 닫기 전에 해제해주세요.
  XIM 콜백 방식에서 글자를 조합하는 동안 `XNSpotLocation`을 설정하면 IBus의 공백이 직전 음절보다
  먼저 도착할 수 있어 위치 방식에서만 설정합니다.
- Windows에서는 `GCS_RESULTSTR`을 처리한 메시지를 소비합니다.
  결과를 읽지 못했을 때 기본 윈도우 프로시저가 전달하는 `WM_CHAR`를 사용합니다.
  UTF-16 위치는 조합 문자열 안의 UTF-8 바이트 위치로 바꿉니다.
- [편집기](../../extkbldr/src/texteditor.cpp)는 조합을 별도로 표시합니다.
  [검색](../../extkbldr/src/workfiles.cpp)은 NFC로 비교한 뒤 원문의 같은 줄과
  글자 순서로 돌아갑니다.
  NFC로 변환한 문자열의 바이트 위치를 원문에 그대로 적용하지 말아주세요.
- [ExTextLayout](extextlayout.cpp)과 appdemo2의
  [AppTextLayout](../../appdemo2/src/view/drawing.cpp)은 ICU로 원문 글자 경계를 구하고
  표시용 NFC 문자열의 각 글자를 원문의 UTF-8 바이트 위치에 대응시킵니다.
  [HanShape](exhanshape.cpp)는 지원하는 FreeType 글꼴로 현대 한글, 라틴 문자와 숫자를 한 줄에
  왼쪽에서 오른쪽으로 배치합니다.
  한글 구간에서는 기본적으로 문맥 대체(`calt`)를 끄고 기존 `kern` 표의 보정량은 이웃한 두
  글리프에 나눠 적용합니다.
  합자 안에서도 원문 글자 경계로 커서를 옮길 수 있는지 확인해주세요.
- FreeType 글꼴은 같은 글꼴의 글리프 번호로 그리고, EXGL 글꼴 팩은 코드 포인트로 조회합니다.
  선택한 글꼴에 글자가 없을 때 같은 `ExRes`의 기본 FreeType 글꼴로 표시할 수 있는지 확인해주세요.
  HanShape가 지원하지 않는 글꼴은 각 렌더러의 기본 배치 경로를 사용합니다.
- [Visual Studio 설정](../../mkcore/msvc/extk-text.props)의 기본값은
  `EXTK_USE_EXTERNAL_ICU=0`입니다.
  MSBuild에 `/p:ExtkUseExternalIcu=true`를 지정하면 `EXTK_USE_EXTERNAL_ICU=1`로 빌드합니다.
  Visual Studio 2022와 2026의 x64 Debug·Release에서 두 구성을 각각 빌드해보면 됩니다.
  외부 ICU는 `EXTK_TEXT_ROOT` 또는 솔루션의 `extk` 디렉터리에서 x64 라이브러리를 찾는지
  확인해주세요.
  기본 구성은 개발자 명령 프롬프트에서 `dumpbin /dependents`로 `appdemo2.exe`와 `extkbldr.exe`를
  검사해 `icu.dll`이 있는지 확인해주세요.
- Linux에서 IBus 한글 엔진, Xvfb, X 인증·정보 도구, D-Bus, xdotool이 있으면 아래 선택 시험을
  실행해주세요.
  임시 홈과 별도 세션에서 한영 전환, 연속 한글, Backspace와 포커스 해제를 확인합니다.

```sh
make -C extkbldr CONF_X11=y
extkbldr/test/x11_ibus.sh out/dbg/extkbldr_x11_x64_a.bin
```

- Windows의 MSYS2 MINGW64 셸에서는 `make -C appdemo2 -f win32.mk test`와
  `make -C extkbldr -f win32.mk test`를 실행해주세요.
  appdemo2 시험은 [메시지 조회 중의 재진입](tests/win32/message.cpp)과 대화상자 수명을 검사합니다.
  이동과 크기 조절 중의 화면 갱신은 다른 appdemo2를 종료하고
  `make -C appdemo2 -f win32.mk test WIN32_TEST_ARGS=--move-size`로 확인하면 됩니다.
  실제 한국어 IME에서 한영 전환, 한자 후보창 위치, 조합 중 탭 전환, 글자 크기 변경도 확인해주세요.
  Wine에서는 메시지와 후보 영역 값까지 모의 검증합니다.
- i.MX8 SDK 3.3에서 정적·공유 링크를 확인했습니다.
  `libexux`와 `libex2`를 정적으로 링크한 앱도 ICU 공유 라이브러리를 사용합니다.
  배포 전에 `readelf -d out/dbg/appdemo2_fb0_a64_a.bin`의 `NEEDED` 항목과 대상 이미지의 라이브러리를
  대조해주세요.
  실제 보드의 입력 지연과 메모리 사용량은 따로 측정해야 합니다.
- SDK의 AArch64 QEMU에서 시스템 고정폭 글꼴이 없을 때 소스 화면을 저장하지 못한 문제를 확인했습니다.
  [빌더](../../extkbldr/src/editwin.cpp)는 `appdemo/res/font/NanumGothicCoding.ttf`를
  먼저 등록합니다.
  파일이 없으면 편집기가 툴킷의 기본 글꼴을 사용합니다.
  변경 후 같은 환경에서 한글 경로의 XML·PNG와 소스 편집기 화면 저장, 문자 변환, 자판 조합, 글자
  배치와 편집 시험을 통과했습니다.

## 부분 갱신과 작업 스레드

- [렌더러](../extk/exrender.cpp)는 윈도우 좌표로 클립을 관리합니다.
  `OwnGC`의 배경은 자식이 가린 영역을 빼고 그립니다.
  자식까지 그린 뒤 `copyRgn`에 포함된 픽셀을 부모 캔버스에 복사합니다.
  위치만 바뀌고 기존 픽셀로 새 영역을 덮을 수 있으면 이미지를 재사용합니다.
- `damage(clip)`은 캔버스마다 중복을 판단합니다.
  갱신 사각형이 하나면 `combine()`의 빠른 경로를 유지합니다.
  [픽셀 시험](tests/render.cpp)에서는 `render(painted)`가 반환한 부분만 복사해 표시 결과도
  비교합니다.
- [ExSurface](exsurface.cpp)의 쓰기·대기·표시용 버퍼는 최대 세 장입니다.
  작업자에게 위젯이나 윈도우의 Cairo 컨텍스트를 넘기지 않습니다.
  그리기 콜백이 끝난 뒤에는 빌린 이미지를 보관하지 않습니다.
  윈도우를 닫을 때 앱이 소유한 작업자를 종료하고 합류시킵니다.
- [선택형 시험](tests/gles/composite.cpp)은 리틀 엔디언의 Cairo ARGB32, 행 간격, Y축 방향, 선곱
  알파와 부분 업로드를 검사합니다.
  실제 EGL 윈도우, 버퍼 재사용 이력, 표시 지연과 보드별 하드웨어 레이어는 별도 검증 대상입니다.

## 타이머 예약과 검증

- [ExWatch::TimerSet](../excu/exwatch.h)은 레드블랙 트리의 루트와 양 끝 노드를 보관합니다.
  양 끝 노드는 만료 시각이 가장 이른 타이머와 가장 늦은 타이머입니다.
  [ExTimer](../excu/extimer.h)는 부모와 두 자식의 포인터, 미등록·적색·흑색 상태를 보관합니다.
  타이머를 삽입하거나 삭제할 때 트리 노드를 따로 할당하지 않습니다.
- [예약 처리](../excu/extimer.cpp)는 두 만료 시각을 직접 비교합니다.
  만료 시각이 같으면 기존 예약 뒤에 삽입합니다.
  대기 시간은 현재 시각을 기준으로 계산하고 만료 여부는 타이머 처리를 시작한 시각으로 판단합니다.
  `ExTimer`와 `ExWatch`의 메모리 배치가 바뀌었으므로 라이브러리와 앱을 함께 다시 빌드해주세요.
- Linux x86-64 호스트의 `extk-1.2/`에서 `bash appdemo/tests/watch_test.sh`를 실행합니다.
  [타이머 시험](../../appdemo/tests/watch_timer.cpp)은 만료 시각을 직접 지정해 실행 순서와
  재예약을 검사합니다.
  성능 비교 조건과 결과는
  [개발 노트 18편](../../docs/devnote/18_ExTimer_Intrusive_Red_Black_Tree.md)에서 확인하면 됩니다.

## 빌드 경로

[공통 설정](../../mkcore/config.mk)은 디버그 산출물을 `out/dbg/`,
릴리스 산출물을 `out/rel/`에 둡니다.
구성을 전환할 때 `clean`은 필요 없습니다.
기본 `make clean`은 디버그 구성을, `make RELEASE_BUILD=y clean`은 릴리스 구성을 정리합니다.
백엔드와 SDK도 빌드할 때와 동일하게 지정합니다.

두 구성에서 실행 파일과 라이브러리의 이름은 같습니다.
`OUTDIR`을 직접 지정하면 그 경로를 그대로 사용하므로 디버그와 릴리스에 서로 다른 디렉터리를
지정합니다.

교차 빌드는 `make CONF_SDK=MX8 CONF_X11=n appdemo2`로 확인합니다.
기본 실행 파일은 `out/dbg/appdemo2_fb0_a64_a.bin`입니다.
공유 링크를 확인하려면 같은 명령에 `LINK_LIBEX2_AR=n`을 추가한 뒤
`readelf -d out/dbg/appdemo2_fb0_a64.bin`에서 `libexux_fb0_a64.so`와 `libex2_fb0_a64.so`가 모두
`NEEDED`에 있는지 확인합니다.

빌더는 사용자가 편집할 수 있는 기존 앱의 `.mk` 파일을 덮어쓰지 않습니다.
[생성한 Makefile](../../extkbldr/README.md#생성-코드-사용)이 같은 `OUTDIR`에서
설정이 일치하는 `libexux`와 `libex2`를 선택하는지 확인합니다.
기존 파일에서 `$(EXTK)/out`을 직접 참조한다면 빌드 구성에 맞춰 `OUTDIR`에 라이브러리 경로를
지정합니다.
릴리스 전용 접미사를 붙이는 파일은 `SUFFIX = $(CONF)$(MACH)`로 수정합니다.

## 검증 방법

`extk-1.2/`에서 다음 명령으로 fb0·X11 두 구성을 확인합니다.

```sh
for mode in n y; do
    make -C libex2/exux CONF_X11="$mode" test
    make -C extkbldr CONF_X11="$mode" test
    make -C apptetris CONF_X11="$mode" test test-ui
done
xvfb-run -a -s '-screen 0 480x320x24' make -C libex2/exux CONF_X11=y test-x11
xvfb-run -a -s '-screen 0 1600x1200x24' make -C extkbldr CONF_X11=y test-x11
```

[라이브러리 회귀 테스트](CHANGELOG.md#회귀-테스트)는 입력, 포커스, 콜백과 객체 수명을 검사합니다.
[빌더 테스트](../../extkbldr/test/run.sh)는 XML 검증, 편집, 렌더링과 생성 코드 빌드를 확인합니다.
[게임 모델](../../apptetris/tests/tetris_test.cpp)과
[화면 테스트](../../apptetris/tests/view_test.cpp)는
착지 위치와 줄 삭제, 크기 변경 후 입력과 부분 갱신을 검사합니다.
호스트의 fb0 테스트는 메모리 캔버스를 사용합니다.
실제 보드의 화면 출력과 터치 입력은 장치에서 별도로 확인합니다.
