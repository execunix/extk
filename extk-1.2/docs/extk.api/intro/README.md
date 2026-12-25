# Embedded GUI 툴킷 소개

[EXTK.API 문서](../README.md) · [게시판](https://api.execunix.net/board/bbs/board.php?bo_table=free) · [API 색인](../../refdoc/ko/api/README.md) · [API index](../../refdoc/en/api/README.md)

표의 번호는 게시판의 글 번호입니다. 제목을 누르면 저장소의 Markdown 문서가 열립니다. 게시판과 블로그에서 읽으려면 각 열의 링크를 눌러주세요. 저장소의 원고에는 게시 후 변경된 내용도 있습니다.

처음 실행할 때는 [빌드와 출력 경로](libex2-07.md)를 확인한 뒤 [appdemo](libex2-02.md) 또는 [appdemo2](appdemo2-01.md)를 선택해주세요. 한글 편집을 시험하려면 [글자 배치 설정](../../refdoc/ko/app/README.md#글자-배치와-빌드-환경)을 확인하고 [한글 자모와 NFC 예제](../../refdoc/ko/api/EtTextLayout.md#한글-자모와-nfc-확인하기)를 실행해보면 됩니다.

## libex2와 appdemo

게시글 1~7번의 원고는 `libex2-01.md`부터 `libex2-07.md`까지 사용합니다. 각 편의 도식은 [img/](img/)에 `libex2-01-01-x11-loop.svg`처럼 편 번호와 그림 번호를 붙여 저장합니다. [게시용 파일 만들기](../README.md#libex2-0107편-게시용-파일-만들기)에서 로컬 미리보기와 1배 PNG를 함께 만드는 방법을 확인해주세요.

| 번호 | 문서 | 게시판 | 블로그 |
|---|---|---|---|
| 01 | [[libex2-01] libex2 API 레퍼런스 (extk 1.2)](libex2-01.md) | [1번 글](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=1) | [1번 글](https://www.execunix.net/2026/12/libex2-api-extk-12.html) |
| 02 | [[libex2-02] extk appdemo 예제 사용법 (extk 1.2)](libex2-02.md) | [2번 글](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=2) | [2번 글](https://www.execunix.net/2026/12/extk-appdemo-extk-12.html) |
| 03 | [[libex2-03] ExCallback 설계와 Photon 콜백, Qt Signal/Slot 비교](libex2-03.md) | [3번 글](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=3) | [3번 글](https://www.execunix.net/2026/12/excallback-photon-qt-signalslot-extk-12.html) |
| 04 | [[libex2-04] ExWatch의 Windows와 Linux 이벤트 루프 및 동기화](libex2-04.md) | [4번 글](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=4) | [4번 글](https://www.execunix.net/2026/12/exwatch-windows-linux-extk-12.html) |
| 05 | [[libex2-05] ExRender의 영역 기반 컬링과 Opaque/Transparent 그리기 최적화](libex2-05.md) | [5번 글](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=5) | [5번 글](https://www.execunix.net/2026/12/exrender-opaquetransparent-extk-12.html) |
| 06 | [[libex2-06] ExWidget 계층 트리 구조와 STL 컨테이너 성능 비교](libex2-06.md) | [6번 글](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=6) | [6번 글](https://www.execunix.net/2026/12/exwidget-stl-extk-12.html) |
| 07 | [[libex2-07] mkcore 빌드 시스템과 CONF_SDK, CONF_X11 설정](libex2-07.md) | [7번 글](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=7) | [7번 글](https://www.execunix.net/2026/12/extk-mkcore-confsdk-confx11y-extk-12.html) |

## appdemo2 실습

[appdemo2 빌드와 실행](../../../appdemo2/README.md)을 참고해 앱을 준비하고 [01편 소개와 사용법](appdemo2-01.md)부터 실습해보면 됩니다.
[02편 목차](appdemo2-02.md#목차)에서 전체 11편의 주제와 예제를 확인할 수 있습니다.
게시글 8~18번의 원고는 연재 순서에 따라 `appdemo2-01.md`부터 `appdemo2-11.md`까지 사용합니다.

| 번호 | 문서 | 게시판 | 블로그 |
|---|---|---|---|
| 08 | [[appdemo2-01] 소개와 사용법](appdemo2-01.md) | [8번 글](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=8) | [8번 글](https://www.execunix.net/2026/12/appdemo2-guide.html) |
| 09 | [[appdemo2-02] libex2 API 사용 패턴](appdemo2-02.md) | [9번 글](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=9) | [9번 글](https://www.execunix.net/2026/12/appdemo2-libex2-api.html) |
| 10 | [[appdemo2-03] 프로그램 시작과 입력 메시지](appdemo2-03.md) | [10번 글](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=10) | [10번 글](https://www.execunix.net/2026/12/appdemo2-api-01.html) |
| 11 | [[appdemo2-04] 위젯 트리와 레이아웃](appdemo2-04.md) | [11번 글](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=11) | [11번 글](https://www.execunix.net/2026/12/appdemo2-api-02.html) |
| 12 | [[appdemo2-05] 위젯 이벤트와 포커스](appdemo2-05.md) | [12번 글](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=12) | [12번 글](https://www.execunix.net/2026/12/appdemo2-api-03.html) |
| 13 | [[appdemo2-06] 그리기와 부분 갱신](appdemo2-06.md) | [13번 글](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=13) | [13번 글](https://www.execunix.net/2026/12/appdemo2-api-04.html) |
| 14 | [[appdemo2-07] 리소스와 타이머](appdemo2-07.md) | [14번 글](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=14) | [14번 글](https://www.execunix.net/2026/12/appdemo2-api-05.html) |
| 15 | [[appdemo2-08] 메시지 필터와 모달 팝업](appdemo2-08.md) | [15번 글](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=15) | [15번 글](https://www.execunix.net/2026/12/appdemo2-api-06.html) |
| 16 | [[appdemo2-09] 명령과 입력 자동화](appdemo2-09.md) | [16번 글](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=16) | [16번 글](https://www.execunix.net/2026/12/appdemo2-api-07.html) |
| 17 | [[appdemo2-10] 특수 이벤트 처리기](appdemo2-10.md) | [17번 글](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=17) | [17번 글](https://www.execunix.net/2026/12/appdemo2-api-08.html) |
| 18 | [[appdemo2-11] 동작 검증과 성능 분석](appdemo2-11.md) | [18번 글](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=18) | [18번 글](https://www.execunix.net/2026/12/appdemo2-api-09.html) |

[img/](img/)에서 실습 도식은 SVG로, 화면 캡처는 PNG로 관리합니다. 예를 들어 [appdemo2-02-01-architecture.svg](img/appdemo2-02-01-architecture.svg)는 02편의 첫 그림입니다. 01편에서는 다른 편의 그림을 함께 사용합니다.

게시판용 도식은 SVG에 지정된 크기 그대로 PNG로 변환합니다. Linux에서 PyGObject와 GdkPixbuf의 SVG 로더를 설치한 뒤 `extk-1.2/`에서 `python3 docs/extk.api/intro/tools/render_diagrams.py`를 실행해주세요. 변환한 파일은 `out/extk.api/intro/appdemo2-02/`처럼 편별 폴더에 저장됩니다. 화면 캡처는 원본 PNG를 그대로 사용합니다.

## 한영 레퍼런스 목록

| 번호 | 문서 | 게시판 | 블로그 |
|---|---|---|---|
| 19 | [[EXTK 1.2] API 레퍼런스](ref-api.md) | [19번 글](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=19) | [19번 글](https://www.execunix.net/2026/12/extk-12-api-reference.html) |
| 20 | [[EXTK 1.2] APP 예제](ref-app.md) | [20번 글](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=20) | [20번 글](https://www.execunix.net/2026/12/extk-12-app-examples.html) |
