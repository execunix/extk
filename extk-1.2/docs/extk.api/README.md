# EXTK.API 게시 문서

[api.execunix.net](https://api.execunix.net/)에 게시한 [libex2 API 레퍼런스](../refdoc/ko/api/README.md)와 [Embedded GUI 툴킷 소개 20편](intro/README.md)을 Markdown으로 읽을 수 있습니다. [19번 API 레퍼런스](intro/ref-api.md)와 [20번 APP 예제](intro/ref-app.md)에는 각 문서의 한국어판과 영어판 링크가 있습니다.

코어의 윈도우·이벤트·렌더링은 [libex2](../../libex2/ex.h)에서, 버튼·리스트뷰·레이아웃은 [libextk](../../libextk/et.h)에서 제공합니다. [한영 레퍼런스](../refdoc/README.md)에서 두 라이브러리의 관계와 앱별 사용법을 살펴보면 됩니다.

| 주제 | 한국어 | English |
|---|---|---|
| API와 예제 | [API 색인](../refdoc/ko/api/README.md) · [클래스 계층도](../refdoc/ko/api/ClassHierarchy.md) | [API index](../refdoc/en/api/README.md) · [Class hierarchy](../refdoc/en/api/ClassHierarchy.md) |
| 버튼과 그룹 | [EtButton](../refdoc/ko/api/EtButton.md) · [EtButtonGroup](../refdoc/ko/api/EtButtonGroup.md) | [EtButton](../refdoc/en/api/EtButton.md) · [EtButtonGroup](../refdoc/en/api/EtButtonGroup.md) |
| 데모와 게임 | [appdemo](../refdoc/ko/app/appdemo.md) · [appdemo2](../refdoc/ko/app/appdemo2.md) · [apptetris](../refdoc/ko/app/apptetris.md) | [appdemo](../refdoc/en/app/appdemo.md) · [appdemo2](../refdoc/en/app/appdemo2.md) · [apptetris](../refdoc/en/app/apptetris.md) |
| XML 화면 편집기 | [extkbldr](../refdoc/ko/app/extkbldr.md) | [extkbldr](../refdoc/en/app/extkbldr.md) |

[libextk 빌드와 사용법](../../libextk/README.md) · [변경 이력](../refdoc/libextk.md) · [빌더 위젯 목록](../../extkbldr/WIDGETS.md)

## 코드와 예제를 함께 읽기

| 확인할 동작 | 실습 | 관련 API |
| --- | --- | --- |
| 부모 안에 있는 버튼의 위치와 표시 순서 | [위젯 트리와 레이아웃](intro/appdemo2-04.md) | [getRect](../refdoc/ko/api/ExWidget.md#getrect) · [getBox](../refdoc/ko/api/ExWidget.md#getbox) · [destroy](../refdoc/ko/api/ExWidget.md#destroy) |
| 이미지를 그리기 전에 크기만 확인하기 | [리소스와 타이머](intro/appdemo2-07.md) | [ExImage::load](../refdoc/ko/api/ExImage.md#load) · [ExTimer::start](../refdoc/ko/api/ExTimer.md#start) |
| 한글 이름을 입력하고 저장하거나 취소하기 | [모달 팝업](intro/appdemo2-08.md) | [입력란 검증](../refdoc/ko/api/EtTextField.md#commit) · [한글 자모와 NFC 예제](../refdoc/ko/api/EtTextLayout.md#한글-자모와-nfc-확인하기) |
| 입력 재생과 화면 갱신 확인하기 | [명령과 입력 자동화](intro/appdemo2-09.md) · [동작 검증](intro/appdemo2-11.md) | [appdemo2 명령](../refdoc/ko/app/appdemo2.md#controls) · [그리기](../refdoc/ko/api/ExWindow.md#render) |

[빌드 환경별 글자 배치](../refdoc/ko/app/README.md#글자-배치와-빌드-환경)에서 ICU와 HarfBuzz 설정을 확인해주세요. Linux·i.MX8·MSYS2는 기본적으로 FreeType 글꼴에 HarfBuzz를 사용합니다. 배포판의 Visual Studio 2022·2026 프로젝트는 Windows 내장 ICU와 Cairo를 기본으로 사용하며, [HarfBuzz 선택 방법](../refdoc/ko/app/appdemo2.md#windows에서-빌드하고-실행하기)도 제공합니다.

## Linux에서 빌드와 실행

x86-64 Linux에서 C++17 컴파일러와 GNU Make, X11, GTK 3, Cairo, FreeType, libpng, libjpeg, HarfBuzz, ICU 개발 패키지를 준비해주세요. X11 세션에서 `extk-1.2/`로 이동해 실행합니다.

```sh
make CONF_X11=y -j"$(nproc)" appdemo appdemo2 apptetris
make CONF_X11=y -j"$(nproc)" extkbldr
(cd appdemo2 && ../out/dbg/appdemo2_x11_x64_a.bin)
```

기본 출력 경로는 `out/dbg/`입니다. `RELEASE_BUILD=y`를 지정하면 같은 이름으로 `out/rel/`에 빌드합니다. 정적 링크 실행 파일은 `_a.bin`, 공유 링크 실행 파일은 `.bin`으로 끝납니다. [appdemo 설계서](../../appdemo/SDD.md)와 [appdemo2 빌드 안내](../../appdemo2/README.md#빌드)에서 플랫폼별 옵션을 확인해주세요.

## 게시용 문서

| 폴더 | 내용 | 게시하는 곳 |
|---|---|---|
| [../refdoc/](../refdoc/README.md) | 한영 API 레퍼런스와 APP 예제, [웹페이지 생성과 게시](../refdoc/web/README.md) | api.execunix.net의 `board/refdoc/` |
| [intro/](intro/README.md) | libex2와 appdemo 안내, appdemo2 실습, 한영 레퍼런스 목록 | [Embedded GUI 툴킷 소개](https://api.execunix.net/board/bbs/board.php?bo_table=free) 게시판 및 [ExeCUnix 블로그](https://www.execunix.net/) (1~20번) |

## libex2 API 레퍼런스

api.execunix.net에 게시했던 함수별 레퍼런스를 [한국어](../refdoc/ko/api/README.md)와 [영어](../refdoc/en/api/README.md) API 문서에 통합했습니다. [libex2 시작하기](../refdoc/ko/api/README.md#libex2-시작하기)에서 윈도우를 만들고 입력을 연결하는 순서를 확인해주세요. [독립 예제](../refdoc/ko/api/README.md#독립-예제-실행)는 윈도우를 띄우지 않고 실행할 수 있습니다.

## Embedded GUI 툴킷 소개

[게시글 전체 목록](intro/README.md)에서 게시글 번호와 제목으로 원고를 찾을 수 있습니다. 1~7번 글은 `libex2-01.md`부터 `libex2-07.md`까지, 8~18번 글은 `appdemo2-01.md`부터 `appdemo2-11.md`까지 사용합니다. 두 연재의 제목 앞에는 파일명에 맞춰 `[libex2-01]`처럼 연재 이름과 두 자리 편 번호를 적습니다.

| 게시글 번호 | 내용 |
|---|---|
| 01~07 | [libex2 API 개요](intro/libex2-01.md), [appdemo 사용법](intro/libex2-02.md), 콜백·이벤트·렌더링·위젯 트리·빌드 안내 |
| 08~09 | [01편 소개와 사용법](intro/appdemo2-01.md), [02편 libex2 API 사용 패턴](intro/appdemo2-02.md)과 실습 목차 |
| 10~18 | [03편 프로그램 시작과 입력 메시지](intro/appdemo2-03.md)부터 [11편 동작 검증과 성능 분석](intro/appdemo2-11.md)까지 |
| 19 | [[EXTK 1.2] API 레퍼런스](intro/ref-api.md) · [게시판](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=19) · [블로그](https://www.execunix.net/2026/12/extk-12-api-reference.html) |
| 20 | [[EXTK 1.2] APP 예제](intro/ref-app.md) · [게시판](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=20) · [블로그](https://www.execunix.net/2026/12/extk-12-app-examples.html) |

안내 글은 `intro/`의 Markdown 파일에서 직접 편집합니다. [intro/img/](intro/img/)에서 도식은 SVG로, 화면 캡처는 PNG로 관리합니다. 저장소 첫 화면의 README도 이 그림을 사용하므로 이름을 바꿀 때 함께 고칩니다.

### libex2 01~07편 게시용 파일 만들기

Linux에서 Python 3.9 이상과 `markdown-it-py` 3.x 또는 4.x, PyGObject, GdkPixbuf의 SVG 로더를 준비해주세요. Ubuntu에서는 `python3-markdown-it`, `python3-gi`, `gir1.2-gdkpixbuf-2.0`, `librsvg2-common` 패키지를 사용합니다. 한글 글꼴을 설치한 뒤 `extk-1.2/`에서 실행해주세요.

```sh
python3 -B docs/extk.api/intro/tools/build.py --zip
```

| `out/extk.api/` 아래 경로 | 용도 |
|---|---|
| `preview/index.html` | 1~7편의 목차와 로컬 미리보기 |
| `intro/libex2-01-제목.txt`, `intro/libex2-01.html` 등 | 게시판과 블로그 공통 제목, 게시판 본문 |
| `intro/libex2-01/` 등 | 각 편의 SVG를 원본 크기 그대로 변환한 게시용 PNG |
| `app/libex2-api.html` 등 | Blogger 본문. 각 편의 파일명은 미리보기 목차에 표시됩니다. |
| `libex2-01-07.zip` | `--zip`을 지정할 때 생성하는 게시용 파일과 미리보기 묶음 |

이 명령은 로컬 파일만 만듭니다. 게시할 때 제목 칸과 HTML 본문 칸에 각각 맞는 파일을 사용해주세요. 기본 그림 주소는 상대 경로입니다. PNG를 올린 뒤 본문의 그림과 원본 보기 링크를 같은 공개 주소로 바꿔주세요. 편별 폴더 구조를 유지하면 `--image-base`로 상위 디렉터리 주소를 지정해 두 링크를 함께 생성할 수 있습니다. 아래 예시의 주소를 실제 공개 주소로 바꿔 실행해주세요.

```sh
python3 -B docs/extk.api/intro/tools/build.py --zip --image-base https://example.org/intro
```
