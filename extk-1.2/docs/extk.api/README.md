# EXTK.API 게시 문서

[API 레퍼런스](../refdoc/ko/api/README.md)와 [Embedded GUI 툴킷 소개 30편](intro/README.md)의 원고를 Markdown으로 읽을 수 있습니다. [29번 API 레퍼런스](intro/ref-api.md)와 [30번 APP 예제](intro/ref-app.md)에는 각 문서의 한국어판과 영어판 링크가 있습니다.

**콘솔**에서 장치와 통신하고 처리 결과를 확인하려면 [libec2](intro/libec2-01.md)와 [appcore](intro/appcore-01.md)부터 읽으면 됩니다. **사용자 경험(UX)**에 관심이 있다면 [libex2](intro/libex2-01.md)와 [appdemo](intro/appdemo-01.md)에서 버튼 입력이 화면 변화로 이어지는 과정을 따라가면 됩니다. [appdemo2](intro/appdemo2-01.md)는 [libextk](../../libextk/et.h)의 버튼, 리스트뷰와 레이아웃을 함께 사용합니다.

| 주제 | 한국어 | English |
|---|---|---|
| API와 예제 | [API 색인](../refdoc/ko/api/README.md) · [클래스 계층도](../refdoc/ko/api/ClassHierarchy.md) | [API index](../refdoc/en/api/README.md) · [Class hierarchy](../refdoc/en/api/ClassHierarchy.md) |
| 버튼과 그룹 | [EtButton](../refdoc/ko/api/EtButton.md) · [EtButtonGroup](../refdoc/ko/api/EtButtonGroup.md) | [EtButton](../refdoc/en/api/EtButton.md) · [EtButtonGroup](../refdoc/en/api/EtButtonGroup.md) |
| 콘솔 통신 시험 | [appcore](../refdoc/ko/app/appcore.md) · [개발 개요](intro/appcore-01.md) | [appcore](../refdoc/en/app/appcore.md) |
| UX 예제와 게임 | [appdemo](../refdoc/ko/app/appdemo.md) · [appdemo2](../refdoc/ko/app/appdemo2.md) · [apptetris](../refdoc/ko/app/apptetris.md) | [appdemo](../refdoc/en/app/appdemo.md) · [appdemo2](../refdoc/en/app/appdemo2.md) · [apptetris](../refdoc/en/app/apptetris.md) |
| XML 화면 편집기 | [extkbldr](../refdoc/ko/app/extkbldr.md) | [extkbldr](../refdoc/en/app/extkbldr.md) |

[libextk 빌드와 사용법](../../libextk/README.md) · [변경 이력](../refdoc/libextk.md) · [빌더 위젯 목록](../../extkbldr/WIDGETS.md)

## 코드와 예제를 함께 읽기

| 확인할 동작 | 실습 | 관련 API |
| --- | --- | --- |
| 부모 안에 있는 버튼의 위치와 표시 순서 | [위젯 트리와 레이아웃](intro/appdemo2-04.md) | [getRect](../refdoc/ko/api/ExWidget.md#getrect) · [getBox](../refdoc/ko/api/ExWidget.md#getbox) · [destroy](../refdoc/ko/api/ExWidget.md#destroy) |
| 이미지를 그리기 전에 크기만 확인하기 | [리소스와 타이머](intro/appdemo2-07.md) | [ExImage::load](../refdoc/ko/api/ExImage.md#load) · [ExTimer::start](../refdoc/ko/api/ExTimer.md#start) |
| 한글 이름을 입력하고 저장하거나 취소하기 | [모달 팝업](intro/appdemo2-08.md) | [입력란 검증](../refdoc/ko/api/EtTextField.md#commit) · [한글 자모와 NFC 예제](../refdoc/ko/api/EtTextLayout.md#한글-자모와-nfc-확인하기) |
| 입력 재생과 화면 갱신 확인하기 | [명령과 입력 자동화](intro/appdemo2-09.md) · [동작 검증](intro/appdemo2-11.md) | [appdemo2 명령](../refdoc/ko/app/appdemo2.md#controls) · [그리기](../refdoc/ko/api/ExWindow.md#render) |

[빌드 환경별 글자 배치](../refdoc/ko/app/README.md#글자-배치와-빌드-환경)에서 ICU와 HarfBuzz 설정을 확인하면 됩니다. Linux·i.MX8·MSYS2는 기본적으로 FreeType 글꼴에 HarfBuzz를 사용합니다. 배포판의 Visual Studio 2022·2026 프로젝트는 Windows 내장 ICU와 Cairo를 기본으로 사용하며, [HarfBuzz 선택 방법](../refdoc/ko/app/appdemo2.md#windows에서-빌드하고-실행하기)도 제공합니다.

## Linux에서 빌드와 실행

x86-64 Linux에서 C++17 컴파일러, GNU Make, `pkg-config`와 X11, GTK 3, Cairo, FreeType, libpng, libjpeg, HarfBuzz, ICU 개발 패키지를 준비해주세요. X11 세션에서 `extk-1.2/`로 이동해 실행합니다.

```sh
make CONF_X11=y -j"$(nproc)" appdemo appdemo2 apptetris
make CONF_X11=y -j"$(nproc)" extkbldr
(cd appdemo2 && ../out/dbg/appdemo2_x11_x64_a.bin)
```

`appdemo`는 기본적으로 EXGL로 빌드합니다. Cairo 예제를 실행하려면 `make CONF_X11=y RENDERER=cairo appdemo`로 빌드해주세요. 기본 출력 경로는 `out/dbg/`입니다. `RELEASE_BUILD=y`를 지정하면 같은 이름으로 `out/rel/`에 빌드합니다. 정적 링크 실행 파일은 `_a.bin`, 공유 링크 실행 파일은 `.bin`으로 끝납니다. [appdemo 설계서](../../appdemo/SDD.md)와 [appdemo2 빌드 안내](../../appdemo2/README.md#빌드)에서 플랫폼별 옵션을 확인하면 됩니다.

## 게시용 문서

| 폴더 | 내용 | 게시하는 곳 |
|---|---|---|
| [../refdoc/](../refdoc/README.md) | 한영 API 레퍼런스와 APP 예제, [웹페이지 생성과 게시](../refdoc/web/README.md) | api.execunix.net의 `board/refdoc/` |
| [intro/](intro/README.md) | 콘솔(libec2, appcore), UX(libex2, appdemo, appdemo2), 한영 레퍼런스 목록 | [Embedded GUI 툴킷 소개](https://api.execunix.net/board/bbs/board.php?bo_table=free) 게시판 및 [ExeCUnix 블로그](https://www.execunix.net/) |

## libec2와 libex2 API 레퍼런스

api.execunix.net에 게시했던 함수별 레퍼런스를 [한국어](../refdoc/ko/api/README.md)와 [영어](../refdoc/en/api/README.md) API 문서에 통합했습니다. [libec2 시작하기](intro/libec2-01.md)에서 콘솔에 타이머 결과를 출력하는 방법을, [libex2 시작하기](../refdoc/ko/api/README.md#libex2-시작하기)에서 윈도우를 만들고 입력을 연결하는 순서를 확인하면 됩니다. [독립 예제](../refdoc/ko/api/README.md#독립-예제-실행)는 윈도우를 띄우지 않고 실행할 수 있습니다.

## Embedded GUI 툴킷 소개

[게시글 전체 목록](intro/README.md)은 `libec2`, `appcore`, `libex2`, `appdemo`, `appdemo2`, 한영 레퍼런스 목록 순서입니다. 게시글 번호는 전체 30편의 게시 순서이고, 제목과 파일명에 붙인 편 번호는 연재 안에서 사용하는 번호입니다. 게시판 주소의 `wr_id`는 게시판이 글을 등록할 때 부여합니다.

| 게시글 번호 | 내용 |
|---|---|
| 01~04 | [libec2 시작하기](intro/libec2-01.md), [콜백](intro/libec2-02.md), [이벤트 루프](intro/libec2-03.md), [타이머와 작업 스레드](intro/libec2-04.md) |
| 05~08 | [libec2와 appcore 개발 개요](intro/appcore-01.md), [통신 시험의 구조](intro/appcore-02.md), [UDP 클라이언트 만들기](intro/appcore-03.md), [빌드 방법](intro/appcore-04.md) |
| 09~14 | [libex2 API 개요](intro/libex2-01.md), [위젯 콜백](intro/libex2-02.md), [GUI 이벤트 루프](intro/libex2-03.md), [렌더링](intro/libex2-04.md), [위젯 트리](intro/libex2-05.md), [빌드 안내](intro/libex2-06.md) |
| 15~17 | [appdemo 빌드와 조작](intro/appdemo-01.md), [두 스레드의 시작과 종료](intro/appdemo-02.md), [예제 패턴과 내 앱 만들기](intro/appdemo-03.md) |
| 18~19 | [01편 소개와 사용법](intro/appdemo2-01.md), [02편 libex2 API 사용 패턴](intro/appdemo2-02.md)과 실습 목차 |
| 20~28 | [03편 프로그램 시작과 입력 메시지](intro/appdemo2-03.md)부터 [11편 동작 검증과 성능 분석](intro/appdemo2-11.md)까지 |
| 29 | [[EXTK 1.2] API 레퍼런스](intro/ref-api.md) · [게시판](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=19) · [블로그](https://www.execunix.net/2026/12/extk-12-api-reference.html) |
| 30 | [[EXTK 1.2] APP 예제](intro/ref-app.md) · [게시판](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=20) · [블로그](https://www.execunix.net/2026/12/extk-12-app-examples.html) |

안내 글은 `intro/`의 Markdown 파일에서 직접 편집합니다. [intro/img/](intro/img/)에서 도식은 SVG로, 화면 캡처는 PNG로 관리합니다. 저장소 첫 화면의 README도 이 그림을 사용하므로 이름을 바꿀 때 함께 고칩니다.

### 게시용 파일 만들기

Linux에서 Python 3.9 이상과 `markdown-it-py` 3.x 또는 4.x, PyGObject, GdkPixbuf의 SVG 로더를 준비해주세요. Ubuntu에서는 `python3-markdown-it`, `python3-gi`, `gir1.2-gdkpixbuf-2.0`, `librsvg2-common` 패키지를 사용합니다. 한글 글꼴을 설치한 뒤 `extk-1.2/`에서 실행해주세요.

```sh
python3 -B docs/extk.api/intro/tools/build.py --zip
```

| `out/extk.api/` 아래 경로 | 용도 |
|---|---|
| `preview/index.html` | 게시 순서대로 정리한 30편의 목차와 로컬 미리보기 |
| `intro/libex2-01-제목.txt`, `intro/libex2-01.html` 등 | 게시판 제목과 본문 |
| `intro/libex2-01/` 등 | 원본 크기 그대로 변환한 도식과 화면 캡처 PNG |
| `app/libex2-api.html` 등 | libec2, appcore, libex2, appdemo 17편의 Blogger 본문 |
| `libex2-appdemo.zip` | `--zip`을 지정할 때 생성하는 30편의 게시용 파일과 미리보기 묶음 |

이 명령은 로컬 파일만 만듭니다. 게시할 때 제목 칸과 HTML 본문 칸에 각각 맞는 파일을 사용해주세요. 기본 그림 주소는 상대 경로입니다. PNG를 올린 뒤 본문의 그림과 원본 보기 링크를 같은 공개 주소로 바꿔주세요. 편별 폴더 구조를 유지하면 `--image-base`로 상위 디렉터리 주소를 지정해 두 링크를 함께 생성할 수 있습니다. 아래 예시의 주소를 실제 공개 주소로 바꿔 실행해주세요.

```sh
python3 -B docs/extk.api/intro/tools/build.py --zip --image-base https://example.org/intro
```
