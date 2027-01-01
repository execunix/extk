# EXTK.API 게시 문서

[English](README.en.md)

[API 레퍼런스](../refdoc/ko/api/README.md)와 [Embedded GUI 툴킷 소개 30편](intro/README.md)의 원고를 Markdown으로 읽을 수 있습니다. [29번 API 레퍼런스](intro/ref-api.md)와 [30번 APP 예제](intro/ref-app.md)에는 각 문서의 한국어판과 영어판 링크를 나란히 실었습니다.

**콘솔**에서 장치와 통신하고 처리 결과를 확인하려면 [libec2](intro/libec2-01.md)와 [appcore](intro/appcore-01.md)부터 읽으면 됩니다. **사용자 경험(UX)**에 관심이 있다면 [libex2](intro/libex2-01.md)와 [appdemo](intro/appdemo-01.md)에서 버튼 입력이 화면 변화로 이어지는 과정을 따라가면 됩니다. [appdemo2](intro/appdemo2-01.md)는 [libexux](../../libex2/exux/exux2.h)의 버튼, 리스트뷰와 레이아웃을 함께 사용합니다.

| 주제 | 한국어 | English |
|---|---|---|
| 통합 설계 | [라이브러리와 위젯 구조](../devnote/22_Integrated_Design.md) | [Library and widget design](../devnote/en/22_Integrated_Design.md) |
| API와 예제 | [API 색인](../refdoc/ko/api/README.md) · [클래스 계층도](../refdoc/ko/api/ClassHierarchy.md) | [API index](../refdoc/en/api/README.md) · [Class hierarchy](../refdoc/en/api/ClassHierarchy.md) |
| 버튼과 그룹 | [ExButton](../refdoc/ko/api/ExButton.md) · [ExButtonGroup](../refdoc/ko/api/ExButtonGroup.md) | [ExButton](../refdoc/en/api/ExButton.md) · [ExButtonGroup](../refdoc/en/api/ExButtonGroup.md) |
| 콘솔 통신 시험 | [appcore](../refdoc/ko/app/appcore.md) · [개발 개요](intro/appcore-01.md) | [appcore](../refdoc/en/app/appcore.md) · [Development overview](intro/en/appcore-01.md) |
| UX 예제와 게임 | [appdemo](../refdoc/ko/app/appdemo.md) · [appdemo2](../refdoc/ko/app/appdemo2.md) · [apptetris](../refdoc/ko/app/apptetris.md) | [appdemo](../refdoc/en/app/appdemo.md) · [appdemo2](../refdoc/en/app/appdemo2.md) · [apptetris](../refdoc/en/app/apptetris.md) |
| 다채널 영상 모니터 | [appcai](../refdoc/ko/app/appcai.md) | [appcai](../refdoc/en/app/appcai.md) |
| XML 화면 편집기 | [extkbldr](../refdoc/ko/app/extkbldr.md) | [extkbldr](../refdoc/en/app/extkbldr.md) |

[libexux 빌드와 사용법](../../libex2/exux/README.md) · [변경 이력](../refdoc/libexux.md) · [빌더 위젯 목록](../../extkbldr/WIDGETS.md)

## 코드와 예제를 함께 읽기

| 확인할 동작 | 실습 | 관련 API |
| --- | --- | --- |
| 부모 안에 있는 버튼의 위치와 표시 순서 | [위젯 트리와 레이아웃](intro/appdemo2-04.md) | [getRect](../refdoc/ko/api/ExWidget.md#getrect) · [getBox](../refdoc/ko/api/ExWidget.md#getbox) · [destroy](../refdoc/ko/api/ExWidget.md#destroy) |
| 이미지를 그리기 전에 크기만 확인하기 | [리소스와 타이머](intro/appdemo2-07.md) | [ExImage::load](../refdoc/ko/api/ExImage.md#load) · [ExTimer::start](../refdoc/ko/api/ExTimer.md#start) |
| 한글 이름을 입력하고 저장하거나 취소하기 | [모달 팝업](intro/appdemo2-08.md) | [입력란 검증](../refdoc/ko/api/ExTextField.md#commit) · [한글 자모와 NFC 예제](../refdoc/ko/api/ExTextLayout.md#한글-자모와-nfc-확인하기) |
| 입력 재생과 화면 갱신 확인하기 | [명령과 입력 자동화](intro/appdemo2-09.md) · [동작 검증](intro/appdemo2-11.md) | [appdemo2 명령](../refdoc/ko/app/appdemo2.md#controls) · [그리기](../refdoc/ko/api/ExWindow.md#render) |

[빌드 환경별 글자 배치](../refdoc/ko/app/README.md#글자-배치와-빌드-환경)에서 ICU와 FreeType
설정을 확인하면 됩니다.
공용 위젯과 `appdemo2`는 지원하는 FreeType 글꼴의 글리프를 `libexux`의 HanShape로 배치합니다.
Visual Studio 2022·2026의 기본 구성은 Windows 내장 ICU를 사용합니다.
[Windows 빌드 방법](../refdoc/ko/app/appdemo2.md#windows에서-빌드하고-실행하기)에서 외부 ICU를
선택하는 방법을 확인하면 됩니다.

## Linux에서 빌드와 실행

x86-64 Linux에서 C++17 컴파일러, GNU Make, `pkg-config`와 X11, Cairo, FreeType, libpng, libjpeg, ICU 개발 패키지를 준비해주세요. X11 세션에서 `extk-1.2/`로 이동해 실행합니다.

```sh
make CONF_X11=y -j"$(nproc)" appdemo appdemo2 apptetris
make CONF_X11=y -j"$(nproc)" extkbldr
(cd appdemo2 && ../out/dbg/appdemo2_x11_x64_a.bin)
```

`appdemo`는 기본적으로 EXGL로 빌드합니다. Cairo 구성은 `make CONF_X11=y CONF_CAIRO=y appdemo`로, 두 구성은 `make -C appdemo CONF_X11=y both`로 빌드합니다. 기본 출력 경로는 `out/dbg/`입니다. `RELEASE_BUILD=y`를 지정하면 같은 이름으로 `out/rel/`에 빌드합니다. 정적 링크 실행 파일은 `_a.bin`, 공유 링크 실행 파일은 `.bin`으로 끝납니다. [appdemo 설계서](../../appdemo/SDD.md)와 [appdemo2 빌드 안내](../../appdemo2/README.md#빌드)에서 플랫폼별 옵션을 확인하면 됩니다.

`appdemo2`와 `extkbldr`의 기본값은 `CONF_CAIRO=y`이고 `apptetris`의 기본값은 `n`입니다. 예를 들어 `make CONF_CAIRO=n CONF_X11=y appdemo2`는 EXGL로 빌드합니다. 세 앱은 설정을 바꿔도 실행 파일 이름이 같습니다.

## 게시용 문서

| 폴더 | 내용 | 게시하는 곳 |
|---|---|---|
| [../refdoc/](../refdoc/README.md) | 한영 API 레퍼런스와 APP 예제, [웹페이지 생성과 게시](../refdoc/web/README.md) | api.execunix.net의 `board/refdoc/` |
| [intro/](intro/README.md) | 콘솔(libec2, appcore), UX(libex2, appdemo, appdemo2), 한영 레퍼런스 목록 | [Embedded GUI 툴킷 소개](https://api.execunix.net/board/bbs/board.php?bo_table=free) 게시판 및 [ExeCUnix 블로그](https://www.execunix.net/) |

원고를 고친 뒤에는 [게시용 파일 만들기](#게시용-파일-만들기)에 따라 한영 문서와 그림을 함께 확인합니다.

## libec2와 libex2 API 레퍼런스

api.execunix.net에 게시했던 함수별 레퍼런스를 [한국어](../refdoc/ko/api/README.md)와 [영어](../refdoc/en/api/README.md) API 문서에 통합했습니다. [libec2 시작하기](intro/libec2-01.md)에서 콘솔에 타이머 결과를 출력하는 방법을, [libex2 시작하기](../refdoc/ko/api/README.md#libex2-시작하기)에서 윈도우를 만들고 입력을 연결하는 순서를 확인하면 됩니다. [독립 예제](../refdoc/ko/api/README.md#독립-예제-실행)는 윈도우를 띄우지 않고 실행할 수 있습니다.

## Embedded GUI 툴킷 소개

[게시글 전체 목록](intro/README.md)에서는 `libec2`, `appcore`, `libex2`, `appdemo`, `appdemo2` 순으로 소개 글을 정리하고 끝에 한영 레퍼런스 목록을 두었습니다. 게시글 번호는 30편 전체의 순서를 나타냅니다. 제목과 파일명에 붙인 편 번호는 연재마다 01부터 다시 매깁니다. 게시판 주소의 `wr_id`는 글을 등록할 때 게시판에서 부여하는 별도 번호입니다.

| 게시글 번호 | 내용 |
|---|---|
| 01~04 | [libec2 시작하기](intro/libec2-01.md), [콜백](intro/libec2-02.md), [이벤트 루프](intro/libec2-03.md), [타이머와 작업 스레드](intro/libec2-04.md) |
| 05~08 | [libec2와 appcore 개발 개요](intro/appcore-01.md), [통신 시험의 구조](intro/appcore-02.md), [UDP 클라이언트 만들기](intro/appcore-03.md), [빌드 방법](intro/appcore-04.md) |
| 09~14 | [libex2 API 개요](intro/libex2-01.md), [위젯 콜백](intro/libex2-02.md), [GUI 이벤트 루프](intro/libex2-03.md), [렌더링](intro/libex2-04.md), [위젯 트리](intro/libex2-05.md), [빌드 안내](intro/libex2-06.md) |
| 15~17 | [appdemo 빌드와 조작](intro/appdemo-01.md), [두 스레드의 시작과 종료](intro/appdemo-02.md), [예제 패턴과 내 앱 만들기](intro/appdemo-03.md) |
| 18~19 | appdemo2 [01편 소개와 사용법](intro/appdemo2-01.md), [02편 libex2 API 사용 패턴](intro/appdemo2-02.md)과 실습 목차 |
| 20~28 | appdemo2 [03편 프로그램 시작과 입력 메시지](intro/appdemo2-03.md)부터 [11편 동작 검증과 성능 분석](intro/appdemo2-11.md)까지 |
| 29 | [[EXTK 1.2] API 레퍼런스](intro/ref-api.md) · [게시판](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=29) · [블로그](https://www.execunix.net/2026/12/extk-ref-api.html) |
| 30 | [[EXTK 1.2] APP 예제](intro/ref-app.md) · [게시판](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=30) · [블로그](https://www.execunix.net/2026/12/extk-ref-app.html) |

소개 글은 `extk-1.2/docs/extk.api/intro/`에서 [한국어판](intro/README.md)과 [영어판](intro/en/README.md)의 Markdown 원고를 직접 편집합니다. 영어판은 `en/` 아래에 한국어판과 같은 파일명과 게시글 번호를 사용합니다. 각 원고의 제목 아래에서 같은 글의 다른 언어판으로 이동할 수 있습니다.

도식은 [intro/img/](intro/img/)와 [intro/en/img/](intro/en/img/)에서 언어별 SVG로 관리합니다. 영어판에서 공용 화면 캡처는 `../img/`의 PNG를, 영어판 전용 화면 캡처는 `img/`의 PNG를 연결합니다. 그림 이름을 바꾸면 저장소 루트의 한국어판과 영어판 README에서도 그림 링크를 고칩니다.

### 게시용 파일 만들기

Linux에서 Python 3.9 이상과 `markdown-it-py` 3.x 또는 4.x, PyGObject, GdkPixbuf의 SVG 로더를 준비해주세요. Ubuntu에서는 `python3-markdown-it`, `python3-gi`, `gir1.2-gdkpixbuf-2.0`, `librsvg2-common` 패키지를 사용합니다. 한글 글꼴을 설치한 뒤 `extk-1.2/`에서 만들려는 언어에 맞춰 아래 명령 중 하나를 실행해주세요.

```sh
python3 -B docs/extk.api/intro/tools/build.py --zip
python3 -B docs/extk.api/intro/tools/build.py --lang en --zip
python3 -B docs/extk.api/intro/tools/build.py --lang both --zip
```

첫 줄은 한국어판을 만듭니다. `--lang ko`를 지정해도 같습니다. 둘째 줄은 영어판을 `out/extk.api/en/`에 만듭니다. 셋째 줄은 두 언어판을 함께 만들어 각 글의 미리보기에서 언어를 전환할 수 있습니다.

| `out/extk.api/` 아래 경로 | 용도 |
|---|---|
| `preview/index.html` | 게시 순서대로 정리한 30편의 목차와 로컬 미리보기 |
| `intro/libex2-01-제목.txt`, `intro/libex2-01.html` 등 | 게시판 제목과 본문 |
| `intro/libex2-01/` 등 | 원본 크기 그대로 변환한 도식과 화면 캡처 PNG |
| `app/libex2-api.html` 등 | 소개 글 30편의 Blogger 본문을 한 편에 한 파일씩 저장합니다. |
| `en/preview/index.html`, `en/intro/libex2-01-title.txt` 등 | 영어판 미리보기와 게시판 제목입니다. 본문과 그림도 `en/` 아래에 같은 구조로 저장합니다. |
| `libex2-appdemo.zip` | 기본 명령으로 만든 한국어판 묶음입니다. `--lang both --zip`은 같은 경로에 한영 통합 묶음을 만듭니다. |
| `en/libex2-appdemo.zip` | `--lang en --zip`으로 만든 영어판 묶음 |

이 명령은 로컬에 게시용 파일을 생성합니다. 게시할 때는 제목 파일과 HTML 본문 파일의 내용을 각각 제목 칸과 본문 칸에 넣어주세요. 기본 그림 주소는 상대 경로입니다. PNG를 올린 뒤 본문의 그림과 원본 보기 링크를 같은 공개 주소로 바꿔주세요. 편별 폴더 구조를 유지하면 `--image-base`로 상위 디렉터리 주소를 지정해 두 링크를 함께 생성할 수 있습니다. 아래 예시의 주소를 실제 공개 주소로 바꿔 실행해주세요.

```sh
python3 -B docs/extk.api/intro/tools/build.py --lang both --zip --image-base https://example.org/intro
```

`--lang both`는 한국어판 그림 주소에 지정한 경로를 사용하고 영어판 그림 주소에는 `/en`을 덧붙입니다. 한 언어만 만들 때는 `--image-base`에 그 언어의 공개 주소를 직접 지정합니다. 로컬 미리보기는 두 경우 모두 묶음 안의 그림을 사용합니다.

Linux에서 `extk-1.2/`로 이동해 `python3 -B docs/extk.api/intro/tools/test_build.py`를 실행해주세요. 이 시험은 임시 폴더에 한영 통합 묶음과 영어판 묶음을 만든 뒤 미리보기의 언어 전환과 상대 링크를 검사합니다.

### 게시판과 블로그 54편의 링크

[소개 글 30편](intro/README.md)과 [개발 노트 18편](../devnote/README.md)을 게시판과 같은 순서로 묶습니다.
개발 노트 00편은 제외하고 01편은 세 글, 10·11·12·14편은 두 글씩으로 나눕니다.
예를 들어 31번에서 9.4절을 선택하면 32번의 그 절로 이동합니다.

게시판과 블로그의 글 주소는 [소개 글 01~30번](intro/README.md)과
[개발 노트 31~54번](../devnote/README.md#게시판과-블로그)에서 확인하면 됩니다.
01~20번은 기존 블로그 글의 주소를 처음 발행한 순서대로 사용합니다.
주소에 이전 글의 주제가 남아 있으면 목록의 번호를 기준으로 찾으면 됩니다.
블로그 주소가 아직 없는 글은 게시판의 같은 글과 절로 연결합니다.
소개 글과 개발 노트의 한영 레퍼런스 링크는 `api.execunix.net/board/refdoc/`의 각 문서로 연결합니다.

Linux에서 `extk-1.2/`를 기준으로 아래 명령을 실행합니다. 파일만 만들며 외부 글은 수정하지 않습니다.

```sh
python3 -B docs/extk.api/intro/tools/build_blog.py
```

`out/extk.api/blog/`의 `preview/index.html`에서 글 사이의 이동 경로를 확인합니다.
`links.md`에는 글 번호와 제목, 블로그와 게시판 주소가 있습니다.
`posts/NN.txt`와 `posts/NN.html`은 제목과 본문이며 `blog.zip`에 미리보기와 함께 담깁니다.
[그림 주소 목록](intro/tools/blog_images.json)은 본문과 원본 보기에 같은 공개 PNG를 연결합니다.
목록에 없는 소개 글 도식은 `blog.zip`의 `images/`에 PNG로 담습니다. 게시할 때는 이 PNG를 올리고 그림과 원본 보기의 상대 주소를 같은 공개 주소로 바꿔주세요.

기본 명령은 한국어판 소개 글 목록과 개발 노트 목록에서 주소를 읽습니다.
누락된 주소를 추가하려면 `urls.json`을 `extk-1.2/blog-urls.json`으로 복사하고 두 자리 번호의 빈 값에 실제 고유 주소를 적습니다.
`--require-complete`는 주소가 하나라도 비어 있으면 생성을 중단합니다.
일부만 확정된 동안에는 이 옵션을 생략하면 됩니다.

```sh
python3 -B docs/extk.api/intro/tools/build_blog.py --urls blog-urls.json --require-complete
```
