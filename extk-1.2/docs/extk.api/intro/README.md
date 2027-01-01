# Embedded GUI 툴킷 소개

[English](en/README.md)

[EXTK.API 문서](../README.md) · [게시판](https://api.execunix.net/board/bbs/board.php?bo_table=free) · [API 색인](../../refdoc/ko/api/README.md) · [API index](../../refdoc/en/api/README.md)

[libec2](#libec2) → [appcore](#appcore) → [libex2](#libex2) → [appdemo](#appdemo) → [appdemo2](#appdemo2-실습) 순서로 읽은 뒤 [한영 레퍼런스 목록](#한영-레퍼런스-목록)에서 필요한 문서를 찾으면 됩니다.

표의 번호는 30편 전체의 게시 순서입니다. 연재별 편 번호는 01부터 시작합니다. 예를 들어 게시글 15번은 `appdemo` 연재의 01편입니다. 제목을 누르면 최신 원고가 열립니다. 게시판과 블로그 열은 한국어판의 원문으로 연결됩니다. [영어판 목록](en/README.md)에서는 두 매체의 영어판 게시 여부를 따로 확인할 수 있습니다.

블로그 01~20번은 기존 글의 주소를 처음 발행한 순서대로 사용합니다. 31~54번의 게시판과 블로그 주소는 [개발 노트 목록](../../devnote/README.md#게시판과-블로그)에서 확인하면 됩니다.

| 관심 주제 | 라이브러리 | 첫 실습 |
| --- | --- | --- |
| 콘솔 · 01~08번 | [libec2](libec2-01.md) · `<excu2.h>` | [appcore](appcore-04.md)를 빌드하고 TCP 요청 두 건의 송수신 결과를 확인합니다. |
| 사용자 경험(UX) · 09~28번 | [libex2](libex2-01.md) · `<extk2.h>` | [appdemo](appdemo-01.md)에서 버튼을 길게 눌러 패널을 움직이고, [appdemo2](appdemo2-01.md)에서 리스트뷰 항목을 선택합니다. |

`libec2`와 `libex2`는 이벤트 루프, 콜백, 타이머와 통신 API를 공유합니다. [appcore와 appdemo를 연결](../../refdoc/ko/app/appdemo.md#appcore)하면 `appdemo` 화면에 콘솔 서버와 주고받은 메시지 수와 왕복 시간이 표시됩니다.

## libec2

콘솔 라이브러리 `libec2`로 타이머가 울릴 때마다 한 줄을 출력하고, 작업 스레드의 결과를 Main Watch로 전달합니다. `libex2`와 공통으로 쓰는 콜백, 이벤트 루프, 타이머와 스레드의 동작은 이 연재에서 설명합니다. 원고는 `libec2-01.md`부터 `libec2-04.md`까지입니다.

| 번호 | 문서 | 게시판 | 블로그 |
|---|---|---|---|
| 01 | [[libec2-01] libec2 시작하기와 기본 API](libec2-01.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=1) | [블로그 원문](https://www.execunix.net/2026/12/libex2-api-extk-12.html) |
| 02 | [[libec2-02] ExCallback의 구조와 호출 순서](libec2-02.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=2) | [블로그 원문](https://www.execunix.net/2026/12/extk-appdemo-extk-12.html) |
| 03 | [[libec2-03] ExWatch 이벤트 루프와 플랫폼별 대기](libec2-03.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=3) | [블로그 원문](https://www.execunix.net/2026/12/excallback-photon-qt-signalslot-extk-12.html) |
| 04 | [[libec2-04] ExTimer와 ExEvCnt로 작업 스레드 연결하기](libec2-04.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=4) | [블로그 원문](https://www.execunix.net/2026/12/exwatch-windows-linux-extk-12.html) |

## appcore

[libec2](../../../libex2/CORE.md)로 만든 콘솔 시험 프로그램 [appcore](../../../appcore/README.md)의 개발 개요와 통신 구조를 살펴봅니다. 03편에서는 UDP 클라이언트를 직접 만들고 04편에서는 Linux와 Windows에서 빌드하고 시험합니다. 실행 파일부터 준비하려면 [04편](appcore-04.md)에서 시작하면 됩니다.

| 번호 | 문서 | 게시판 | 블로그 |
|---|---|---|---|
| 05 | [[appcore-01] libec2와 appcore 개발 개요](appcore-01.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=5) | [블로그 원문](https://www.execunix.net/2026/12/exrender-opaquetransparent-extk-12.html) |
| 06 | [[appcore-02] Main Watch와 통신 시험의 구조](appcore-02.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=6) | [블로그 원문](https://www.execunix.net/2026/12/exwidget-stl-extk-12.html) |
| 07 | [[appcore-03] libec2 API로 UDP 클라이언트 만들기](appcore-03.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=7) | [블로그 원문](https://www.execunix.net/2026/12/extk-mkcore-confsdk-confx11y-extk-12.html) |
| 08 | [[appcore-04] Linux와 Windows에서 libec2와 appcore 빌드하기](appcore-04.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=8) | [블로그 원문](https://www.execunix.net/2026/12/appdemo2-guide.html) |

## libex2

게시글 09~14번에서는 UX 라이브러리 `libex2`가 사용자 입력을 위젯에 전달하는 과정을 살펴봅니다. 포커스나 위젯 상태가 바뀌면 어느 영역을 다시 그리는지도 확인합니다. 원고는 `libex2-01.md`부터 `libex2-06.md`까지입니다. 각 편의 도식은 [img/](img/)에 `libex2-01-01-x11-loop.svg`처럼 편 번호와 그림 번호를 붙여 저장합니다. [게시용 파일 만들기](../README.md#게시용-파일-만들기)에서 로컬 미리보기와 1배 크기의 PNG를 함께 만드는 방법을 확인하면 됩니다.

| 번호 | 문서 | 게시판 | 블로그 |
|---|---|---|---|
| 09 | [[libex2-01] libex2 API 레퍼런스 (extk 1.2)](libex2-01.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=9) | [블로그 원문](https://www.execunix.net/2026/12/appdemo2-libex2-api.html) |
| 10 | [[libex2-02] ExCallback 설계와 Photon 콜백, Qt Signal/Slot 비교](libex2-02.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=10) | [블로그 원문](https://www.execunix.net/2026/12/appdemo2-api-01.html) |
| 11 | [[libex2-03] ExWatch의 Windows와 Linux 이벤트 루프 및 동기화](libex2-03.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=11) | [블로그 원문](https://www.execunix.net/2026/12/appdemo2-api-02.html) |
| 12 | [[libex2-04] ExRender의 영역 기반 컬링과 Opaque/Transparent 그리기 최적화](libex2-04.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=12) | [블로그 원문](https://www.execunix.net/2026/12/appdemo2-api-03.html) |
| 13 | [[libex2-05] ExWidget 계층 트리 구조와 STL 컨테이너 성능 비교](libex2-05.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=13) | [블로그 원문](https://www.execunix.net/2026/12/appdemo2-api-04.html) |
| 14 | [[libex2-06] mkcore 빌드 시스템과 CONF_SDK, CONF_X11 설정](libex2-06.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=14) | [블로그 원문](https://www.execunix.net/2026/12/appdemo2-api-05.html) |

## appdemo

`libex2`만으로 만든 appdemo의 빌드와 조작, 두 스레드의 역할, 위젯과 명령 처리기의 구현을 순서대로 살펴봅니다. 원고는 `appdemo-01.md`부터 `appdemo-03.md`까지입니다. appdemo 사용법은 [15번](appdemo-01.md)에서 확인하면 됩니다. 예전 appdemo 블로그 주소는 현재 [02번 ExCallback 글](libec2-02.md)로 연결됩니다. 도식은 `appdemo-02-01-watch-threads.svg`처럼 원고 번호에 맞춥니다. 화면을 직접 조작하며 구현을 따라가는 실습은 [appdemo 코드 해설](../../refdoc/ko/app/appdemo.md#구현-따라가기)에서 확인하면 됩니다.

| 번호 | 문서 | 게시판 | 블로그 |
|---|---|---|---|
| 15 | [[appdemo-01] extk appdemo 예제 사용법 (extk 1.2)](appdemo-01.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=15) | [블로그 원문](https://www.execunix.net/2026/12/appdemo2-api-06.html) |
| 16 | [[appdemo-02] 두 스레드의 시작과 종료](appdemo-02.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=16) | [블로그 원문](https://www.execunix.net/2026/12/appdemo2-api-07.html) |
| 17 | [[appdemo-03] 예제 패턴과 내 앱 만들기](appdemo-03.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=17) | [블로그 원문](https://www.execunix.net/2026/12/appdemo2-api-08.html) |

## appdemo2 실습

[빌드와 출력 경로](libex2-06.md)와 [appdemo2 빌드와 실행](../../../appdemo2/README.md)을 확인하고 [01편 소개와 사용법](appdemo2-01.md)부터 실습해보면 됩니다.
한글 편집을 시험하려면 [글자 배치 설정](../../refdoc/ko/app/README.md#글자-배치와-빌드-환경)을 확인하고 [한글 자모와 NFC 예제](../../refdoc/ko/api/ExTextLayout.md#한글-자모와-nfc-확인하기)를 실행해보면 됩니다.
[02편 목차](appdemo2-02.md#목차)에서 전체 11편의 주제와 예제를 확인할 수 있습니다.
게시글 18~28번의 원고 파일명은 `appdemo2-01.md`부터 `appdemo2-11.md`까지입니다.

| 번호 | 문서 | 게시판 | 블로그 |
|---|---|---|---|
| 18 | [[appdemo2-01] 소개와 사용법](appdemo2-01.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=18) | [블로그 원문](https://www.execunix.net/2026/12/appdemo2-api-09.html) |
| 19 | [[appdemo2-02] libex2 API 사용 패턴](appdemo2-02.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=19) | [블로그 원문](https://www.execunix.net/2026/12/extk-12-api-reference.html) |
| 20 | [[appdemo2-03] 프로그램 시작과 입력 메시지](appdemo2-03.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=20) | [블로그 원문](https://www.execunix.net/2026/12/extk-12-app-examples.html) |
| 21 | [[appdemo2-04] 위젯 트리와 레이아웃](appdemo2-04.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=21) | [블로그 원문](https://www.execunix.net/2026/12/extk-appdemo2-04.html) |
| 22 | [[appdemo2-05] 위젯 이벤트와 포커스](appdemo2-05.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=22) | [블로그 원문](https://www.execunix.net/2026/12/extk-appdemo2-05.html) |
| 23 | [[appdemo2-06] 그리기와 부분 갱신](appdemo2-06.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=23) | [블로그 원문](https://www.execunix.net/2026/12/extk-appdemo2-06.html) |
| 24 | [[appdemo2-07] 리소스와 타이머](appdemo2-07.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=24) | [블로그 원문](https://www.execunix.net/2026/12/extk-appdemo2-07.html) |
| 25 | [[appdemo2-08] 메시지 필터와 모달 팝업](appdemo2-08.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=25) | [블로그 원문](https://www.execunix.net/2026/12/extk-appdemo2-08.html) |
| 26 | [[appdemo2-09] 명령과 입력 자동화](appdemo2-09.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=26) | [블로그 원문](https://www.execunix.net/2026/12/extk-appdemo2-09.html) |
| 27 | [[appdemo2-10] 특수 이벤트 처리기](appdemo2-10.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=27) | [블로그 원문](https://www.execunix.net/2026/12/extk-appdemo2-10.html) |
| 28 | [[appdemo2-11] 동작 검증과 성능 분석](appdemo2-11.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=28) | [블로그 원문](https://www.execunix.net/2026/12/extk-appdemo2-11.html) |

한국어판 도식은 [img/](img/)에, 영어판 도식은 [en/img/](en/img/)에 SVG로 저장합니다. 두 언어판에서 함께 쓰는 화면 캡처는 한국어판의 원본 PNG를 사용합니다. 예를 들어 [appdemo2-02-01-architecture.svg](img/appdemo2-02-01-architecture.svg)는 02편의 첫 그림입니다. 01편의 [초기화 화면](img/appdemo2-01-01-reset.png)은 카운터가 0일 때의 버튼 상태를, 02편의 [증가 결과](img/appdemo2-02-02-counter.png)는 카운터가 41일 때의 게이지를 보여 줍니다.

게시판에 올릴 도식은 SVG에서 지정한 크기를 유지해 PNG로 변환합니다. Linux에서 PyGObject와 GdkPixbuf의 SVG 로더를 설치한 뒤 `extk-1.2/`에서 `python3 docs/extk.api/intro/tools/render_diagrams.py`를 실행해주세요. 변환한 파일은 `out/extk.api/intro/appdemo2-02/`처럼 편별 폴더에 저장됩니다. 화면 캡처는 원본 PNG를 그대로 사용합니다.

영어판 도식만 변환하려면 `--lang en`을, 두 언어의 도식을 함께 변환하려면 `--lang both`를 덧붙입니다. 영어판 PNG는 `out/extk.api/en/intro/` 아래에 편별로 저장합니다. [게시용 파일 만들기](../README.md#게시용-파일-만들기)에서 한영 미리보기와 압축 파일을 만드는 방법을 확인하면 됩니다.

## 한영 레퍼런스 목록

| 번호 | 문서 | 게시판 | 블로그 |
|---|---|---|---|
| 29 | [[EXTK 1.2] API 레퍼런스](ref-api.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=29) | [블로그 원문](https://www.execunix.net/2026/12/extk-ref-api.html) |
| 30 | [[EXTK 1.2] APP 예제](ref-app.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=30) | [블로그 원문](https://www.execunix.net/2026/12/extk-ref-app.html) |
