# App Reference

[문서 첫 화면](../../README.md) · [API 색인](../api/README.md) · [변경 이력](../../libexux.md) · [English](../../en/app/README.md)

## App

| 프로그램 | 실행 환경 | 주요 기능 | 바로 가기 |
| --- | --- | --- | --- |
| [appcore](appcore.md) | Linux, Windows, 콘솔 | `libec2` 자체 시험, 프로세스 간 통신, 응답 지연과 연결 종료 시험 | [01편](appcore-01.md) · [시험 종류](appcore.md#description) · [TCP 동시 접속](appcore.md#tcp-동시-접속) · [옵션](appcore.md#options) · [표준 입력 명령](appcore.md#controls) · [응답 기한](appcore.md#미확인-요청과-응답-기한) · [계측 결과](appcore.md#results) · [4채널 처리 순서](appcore.md#4채널-처리-순서) · [실행 예제](appcore.md#examples) · [appdemo 연동](appdemo.md#appcore-연동-방법) |
| [appdemo](appdemo.md) | X11, fb0, Windows | `libex2` UX 예제 · 위젯 입력, 메뉴와 팝업, 위젯 트리 조회 | [상세 목차](appdemo.md#구현-따라가기) · [01편](appdemo-01.md) · [스레드 시작 순서](appdemo-01.md#실행-파일에서-첫-화면까지) · [화면](appdemo.md#description) · [RTTI와 예외](appdemo.md#rtti와-예외) · [EXGL / Cairo](appdemo.md#exgl) · [합성 성능 비교](appdemo.md#exgl-합성-성능-비교하기) · [조작법](appdemo.md#controls) · [연동 방법](appdemo.md#appcore-연동-방법) · [Run appcore 결과 검증](appdemo.md#run-appcore) · [Connect 4 설정과 복구](appdemo.md#connect-4) · [부하 시험](appdemo.md#stress-test) · [4채널 구조도](appdemo.md#4채널-연동-구조) · [워치 시험](appdemo.md#watch-pilot) · [X11 입력](../api/Global.md#onxeventsample) · [fb0 터치](appdemo.md#files) · [메뉴와 Setup 입력](appdemo-04.md#setup을-열고-닫기) · [예제](appdemo.md#examples) |
| [appdemo2](appdemo2.md) | X11, fb0, Windows | `libex2`와 `libexux`를 함께 사용하는 UX 예제 · 공용 위젯, 한글 자판과 사용자 편집, 입력 자동화, 메시지·콜백 추적과 화면 캡처 | [상세 목차](appdemo2.md#구현-따라가기) · [01편](appdemo2-01.md) · [스레드 시작과 종료](appdemo2-01.md#첫-명령보다-먼저-준비되는-상태) · [화면](appdemo2.md#description) · [메뉴와 팝업 조작](appdemo2.md#controls) · [옵션](appdemo2.md#options) · [예제](appdemo2.md#examples) · [Windows 빌드](appdemo2.md#windows에서-빌드하고-실행하기) |
| [appcai](appcai.md) | X11, Windows, 헤드리스 | 최대 25개 영상 표시, 선택 채널의 오디오 재생과 PNG 저장 | [01편](appcai-01.md) · [채널 설정](appcai.md#files) · [조작법](appcai.md#controls) · [예제](appcai.md#examples) |
| [apptetris](apptetris.md) | X11, Windows, 헤드리스 | 키보드와 버튼으로 조작하는 게임, 시드 지정과 PNG 출력 | [상세 목차](apptetris.md#구현-따라가기) · [01편](apptetris-01.md) · [화면](apptetris.md#description) · [조작법](apptetris.md#controls) · [예제](apptetris.md#examples) · [Windows 빌드](apptetris.md#windows에서-빌드하고-실행하기) |
| [extkbldr](extkbldr.md) | X11, Windows, 헤드리스 | XML 화면 설계, 파일 탐색과 검색, UTF-8 편집, PNG 출력, C++ 생성과 프로젝트 실행 | [상세 목차](extkbldr.md#구현-따라가기) · [01편](extkbldr-01.md) · [화면](extkbldr.md#description) · [파일 편집](extkbldr.md#텍스트-파일-열기와-검색) · [메뉴, 글자 크기와 조작법](extkbldr.md#controls) · [옵션](extkbldr.md#options) · [저장 충돌과 코드 생성](extkbldr.md#저장-충돌과-코드-생성) · [생성 파일과 빌드 경로 충돌](extkbldr.md#files) · [예제](extkbldr.md#examples) · [Windows 빌드](extkbldr.md#windows에서-빌드하고-실행하기) |

### 글자 배치와 빌드 환경

공용 위젯과 편집기는 [ExTextLayout](../api/ExTextLayout.md#shape)으로 한 줄을 배치하고 EXGL로 그립니다. `appdemo2`는 `CONF_CAIRO=n`에서 같은 경로를 사용하고 기본값 `y`에서는 [AppTextLayout](../../../../appdemo2/src/view/drawing.cpp)으로 배치하고 Cairo로 그립니다. 두 구성에서 [`ExglText::align()`](../api/ExglText.md#align)으로 문자열의 기준선 시작점을 계산합니다.

두 구성 모두 ICU로 원문 글자 경계를 구하고 표시용 문자열을 NFC로 정규화합니다. 지원하는 FreeType 글꼴은 `libexux`의 [HanShape](../../../../libex2/exux/exhanshape.cpp)로 배치합니다. 다음 표는 `appdemo2`의 빌드 환경별 설정입니다.

| 환경 | ICU | 준비할 항목 |
| --- | --- | --- |
| Linux·i.MX8 | 빌드 대상의 ICU | 대상 환경의 FreeType과 ICU 개발 패키지, `y`에서는 Cairo도 필요 |
| [MSYS2 MINGW64](appdemo2.md#msys2-mingw64) | MINGW64용 ICU | 같은 환경의 헤더, 라이브러리와 DLL |
| [Visual Studio 2022·2026](appdemo2.md#windows에서-빌드하고-실행하기) | Windows 내장 ICU 또는 외부 ICU | 기본 구성은 Windows 10 버전 1903 이상과 Windows SDK 사용. 외부 ICU를 선택하면 x64용 ICU 필요 |

## Examples

저장소 루트에서 `extk-1.2/`로 이동해주세요. 각 앱 설명서의 셸 예제는 이 디렉터리에서 시작합니다.

```sh
cd extk-1.2
```

Linux x86-64에서 화면 없이 [appcore](appcore.md)의 전체 자체 시험을 실행합니다.

```sh
make test-appcore
```

Linux x86-64에서 X11용 프로그램을 빌드합니다. 필요한 앱의 명령만 골라 실행할 수 있습니다.

빌드 대상을 명시하면 `CONF_CAIRO=n`은 EXGL을 선택하고 `y`는 앱별 Cairo 기능을 켭니다. `appdemo`와 `apptetris`의 기본값은 `n`입니다. `appdemo2`, `appcai`, `appkodi`와 `extkbldr`의 기본값은 `y`입니다. `appdemo` 외의 앱은 두 설정에서 실행 파일명이 같으므로 두 구성을 모두 보관하려면 `OUTDIR`을 구분해주세요.

`make CONF_X11=y`는 `libex2`, `libexux`와 EXGL 구성의 `appdemo`를 빌드합니다. `CONF_CAIRO=y`를 추가하면 `appdemo2`와 `apptetris`도 빌드하고 세 앱에 Cairo를 사용합니다. `appdemo`의 두 구성을 모두 빌드하려면 `make -C appdemo CONF_X11=y both`를 실행해주세요. fb0 구성에서 게임의 PNG 출력과 테스트를 사용하려면 `make CONF_X11=n apptetris`를 지정해주세요. 호스트용 `extkbldr`는 별도로 빌드합니다.

```sh
make CONF_X11=y appdemo
make CONF_X11=y appdemo2
make CONF_X11=y appcai
make CONF_X11=y apptetris
make CONF_X11=y extkbldr
```

예제는 디버그 빌드의 기본 경로인 `out/dbg/`를 사용합니다. `release` 대상은 `out/rel/`에 빌드합니다.
환경 변수나 `make` 명령줄에서 `RELEASE_BUILD=y`, `BUILD_VARIANT=release`, `VARIANT=release` 중 하나를 지정해도 릴리스 구성으로 빌드합니다.
디버그와 릴리스의 파일명은 같습니다. `libex2`를 정적으로 링크하면 `.bin` 앞에 `_a`가 붙습니다. X11에서 기본 렌더러인 EXGL로 `appdemo`를 빌드하면 `appdemo_x11_x64_exgl_a.bin`이 생깁니다.
예를 들어 `appdemo2`의 기본 빌드는 `appdemo2_x11_x64_a.bin`을 만들고, 공유 링크(`LINK_LIBEX2_AR=n`)는 `appdemo2_x11_x64.bin`을 만듭니다.
`make OUTDIR=경로`로 빌드하면 산출물이 지정한 디렉터리에 바로 저장됩니다. 구성별로 서로 다른 경로를 지정해주세요.
`-o`나 `--snapshot`으로 지정한 출력 경로는 그대로 사용합니다.

`CONF_X11=y`는 빌드 설정이고 `DISPLAY`는 실행 시 사용할 X 서버를 지정합니다.
X11 윈도우를 열려면 X 서버가 필요합니다. 화면 없이도 [영상 격자 캡처](appcai.md#examples), [게임 모델과 UI 검사](apptetris.md#examples)와
[XML 검증·PNG 저장·코드 생성](extkbldr.md#examples)을 할 수 있습니다.
[ListBox 선택 행 예제](extkbldr.md#description)에서 XML을 읽은 경우와 생성한 C++를 실행한 경우의 첫 배치 순서를 비교하면 됩니다.
[카메라 선택 예제](extkbldr.md#카메라-선택과-배치-도구-확인)에서 `render`와 편집기 미리보기의 리스트뷰 항목 이름과 선택 행을 비교할 수 있습니다.

### i.MX8 교차 빌드

호스트 빌드와 별도 셸에서 SDK 환경을 적용하고 `CONF_SDK=MX8`을 지정합니다.
다음 예제는 i.MX8의 fb0용 실행 파일 `out/dbg/appdemo2_fb0_a64_a.bin`을 만듭니다.

```sh
. /opt/fslc-xwayland/3.3/environment-setup-cortexa53-crypto-fslc-linux
make CONF_SDK=MX8 CONF_X11=n appdemo2
```

## See also

[상위 Makefile](../../../../Makefile) · [빌드 설정](../../../../mkcore/config.mk) · [공개 헤더](../api/README.md#공개-헤더) · [위젯 속성 목록](../../../../extkbldr/WIDGETS.md) · [작업 메모](../../../../libex2/exux/workmemo.md)
