# libex2와 libexux 개발 노트

[English](en/README.md)

[API 색인](../refdoc/ko/api/README.md) · [libex2 계층도](../refdoc/ko/api/ClassHierarchy.md#libex2) · [툴킷 계층도](../refdoc/ko/api/ClassHierarchy.md#libexux) · [변경 이력](../refdoc/libexux.md) · [게시판과 블로그](#게시판과-블로그)

개발 노트의 코드와 측정값은 각 글에 명시한 소스 버전과 실험 조건을 기준으로 합니다. 현재 함수 원형과 반환값은 [API 레퍼런스](../refdoc/ko/api/README.md)에서 확인하면 됩니다. 구현을 바꿀 때 필요한 검사는 [작업 메모](../../libex2/exux/workmemo.md)에 정리했습니다. 새 노트의 구성과 이름 규칙은 [개발 노트 작성 안내](00_DevNote.md)에서 확인하면 됩니다.

## API와 예제

| 확인하려는 내용 | 문서 |
| --- | --- |
| 앱에 맞는 헤더와 링크 순서를 선택하고 위젯 상속, XML 생성, 이벤트 처리와 그리기 규칙을 확인합니다. | [EXTK 1.2 통합 설계와 이관 안내](22_Integrated_Design.md) · [위젯 계층도](img/22-01-widget-hierarchy.svg) · [GUI 메시지 처리](img/22-02-gui-dispatch.svg) |
| `<extk2.h>`와 `AppGl`로 메모리 캔버스에 위젯을 그리고 수신자를 파괴한 뒤 연결 상태를 확인합니다. | [libex2 실습과 API 안내](01_libex2_API_Reference.md) |
| `ExWindow`, 메시지, 타이머, 툴킷과 빌더의 선언을 찾고 `libex2`와 `libexux` 예제를 실행합니다. | [API 상세 참조](01_libex2_API_Reference.md#9-api-상세-참조) · [앱 예제](01_libex2_API_Reference.md#923-사용-예와-최소-앱-골격) |
| 검토1안의 CU와 UX 링크 방식과 당시 이름 충돌 해결안을 살펴보고, 현재 이벤트 카운터 `ExEvCnt`와 위젯 이벤트 열거형 `ExEvent`를 구분합니다. | [ExTk 라이브러리 설계 변경안 (검토1안 - 부적합 판정)](20_ExTk_Library_Design.md) · [이름 충돌 3건](20_ExTk_Library_Design.md#10-기존-클래스명-충돌-해결) |
| 검토2안의 CU·TK·UX 라이브러리 구성과 앱별 링크 방식, 배포 용량을 비교합니다. | [ExTk 라이브러리 설계 변경안 (검토2안)](21_ExTk_Library_Layout.md) · [임시 빌드 검증](21_ExTk_Library_Layout.md#142-임시-빌드-검증) |
| 직접 등록과 풀 복사를 선택하는 기준, 네 버킷의 중첩 호출과 팝업 등록 실패 시 슬롯 회수 과정을 살펴봅니다. | [ExCallback의 침입형 리스트와 고정 풀 설계](10_ExListenerList_Intrusive_List_Review.md) · [실행 중 함수 교체](10_ExListenerList_Intrusive_List_Review.md#34-실행-중-호출-대상-교체) · [용량과 경고](10_ExListenerList_Intrusive_List_Review.md#42-main-watch의-용량과-경고) · [비용 비교](10_ExListenerList_Intrusive_List_Review.md#6-등록과-호출-비용) · [초기 실험](10_ExListenerList_Intrusive_List_Review.md#7-초기-실험과-복원-기록) |
| 설정 버튼의 콜백 호출과 자동 해제를 따라가며 변경 전 `addListener()`와 `connect()`의 호출 시간과 할당량을 비교합니다. | [ExCallback 구조와 성능 평가](14_ExCallback_Structure_and_Performance.md) · [측정 결과](14_ExCallback_Structure_and_Performance.md#6-호출-시간과-메모리-측정) · [재현 방법](14_ExCallback_Structure_and_Performance.md#71-호스트에서-측정하기) |
| 콜백 구조가 비슷한 공개 구현 9종을 살펴보고, 이벤트 5,000종을 한 위젯에 모으거나 여러 위젯에 나눴을 때의 분기 비용을 비교합니다. | [ExCallback과 switch 비교](19_ExCallback_Dispatch_Comparison.md) · [중첩 호출](19_ExCallback_Dispatch_Comparison.md#2-호출-중-등록과-해제) · [측정 결과](19_ExCallback_Dispatch_Comparison.md#4-분기-시간과-메모리) · [재현 방법](19_ExCallback_Dispatch_Comparison.md#6-시험-환경과-재현) |
| Linux와 Windows에서 `ExStream`의 공통 인터페이스를 설계하고 원형 버퍼, framer, 유실 알림과 대기 타이머를 구현한 뒤 Overlapped 엔진을 분리한 과정을 살펴봅니다. | [ExStream 통신 계층의 설계와 추가 과정](15_ExStream_Design.md) · [구현 과정](15_ExStream_Design.md#2-구현-과정) · [남은 과제](15_ExStream_Design.md#4-남은-과제) |
| `ExSlot`에서 `ExGate`로 설계를 바꾼 이유와 `ExHost`의 입력 처리에 람다를 연결하고 호출하는 비용을 확인합니다. | [ExGate 설계](16_ExGate_Design.md) · [설계 과정](16_ExGate_Design.md#2-설계-과정) · [비용 측정](16_ExGate_Design.md#4-비용-측정) |

## Main Watch의 스레드와 팝업 처리

[ExTimer의 예약과 호출](18_ExTimer_Intrusive_Red_Black_Tree.md)에서는 장기 예약 한 건이 반복 타이머의 재삽입 비용을 바꾸는 이유와 침입형 레드블랙 트리를 적용한 결과를 설명합니다. [콜백 호출 순서](18_ExTimer_Intrusive_Red_Black_Tree.md#2-타이머를-호출하는-방법), [중간 삽입 경로](18_ExTimer_Intrusive_Red_Black_Tree.md#3-중간-삽입-비용을-줄이는-방법)와 [성능 비교](18_ExTimer_Intrusive_Red_Black_Tree.md#4-성능-비교)에서 확인하면 됩니다.

[윈도우 메시지 처리를 위한 스레드 설계](11_Window_Message_Thread_Design.md)는 [Linux와 Windows에 적용한 두 스레드 구조](11_Window_Message_Thread_Design.md#4-적용한-구조)와 검증 결과를 설명합니다. MainThread는 공통 입출력과 애니메이션 계산을, GUI Thread는 윈도우와 위젯, 입력, 화면 출력을 맡습니다. [실행 구조 도식](11_Window_Message_Thread_Design.md#61-시작부터-종료까지)에서 `WatchApp::runApp()`과 `WatchGui::runGui()`의 호출 순서, 스레드 생성과 합류 시점을 확인하면 됩니다. [애니메이션 갱신 도식](11_Window_Message_Thread_Design.md#51-권장-구조)에서 두 앱의 Windows 메시지와 Linux 워치 알림 경로를 비교합니다. 검토 과정에서 [Window Thread 분리](11_Window_Message_Thread_Design.md#25-window-thread-분리-시험)와 [보조 스레드 대기](11_Window_Message_Thread_Design.md#211-대기를-항상-보조-스레드에-두는-안)도 시험했습니다.

[모달 대화상자의 중첩 루프 보강과 완료 처리](12_Sync_Popup_Nested_Loop_Design.md)는 모달 대화상자가 `exWatchDisp`에서 중첩 루프를 실행할 때 생기는 문제와 보강 방안을 다룹니다. 현재 호출 방법은 [ExWatch 모달 API](../refdoc/ko/api/ExWatch.md#beginmodal)와 [ExDialog::exec](../refdoc/ko/api/ExDialog.md#exec)에서 확인할 수 있습니다. [권장 설계](12_Sync_Popup_Nested_Loop_Design.md#31-권장-설계)는 동기 `exec()`를 기본으로 사용하고 호출자가 응답을 기다릴 수 없을 때만 비동기 완료를 사용합니다.

- [2장 검토안](12_Sync_Popup_Nested_Loop_Design.md#2-검토안)에서는 [여덟 가지 중첩 이벤트 루프 구현과 EXTK](12_Sync_Popup_Nested_Loop_Design.md#25-중첩-이벤트-루프-구현-사례와-extk-비교)를 비교합니다. [GTK 3과 EXTK의 중복 응답 시험](12_Sync_Popup_Nested_Loop_Design.md#252-바깥-승인과-안쪽-중복-응답-시험)과 [`ExDialog::exec()`와 `ExModalBlock()`을 섞어 호출한 시험](12_Sync_Popup_Nested_Loop_Design.md#253-exdialog와-exmodalblock을-섞어-호출한-시험)에서 종료 요청과 복귀 순서를 확인할 수 있습니다. [모달 호출 깊이](12_Sync_Popup_Nested_Loop_Design.md#26-exmodalblock과-exmodalunblock의-호출-깊이)와 [중간 취소](12_Sync_Popup_Nested_Loop_Design.md#29-중간-취소-시험과-수명-문제)도 시험했습니다.
- [3장 대안](12_Sync_Popup_Nested_Loop_Design.md#3-대안)에서는 [동기 `exec()`를 유지하는 방안](12_Sync_Popup_Nested_Loop_Design.md#344-권장안-동기-우선-필요한-곳만-비동기-완료)과 [중첩 대기를 줄이는 방법](12_Sync_Popup_Nested_Loop_Design.md#32-중첩-대기-없이-모달-처리하기), [완료 콜백의 가독성 개선 방안](12_Sync_Popup_Nested_Loop_Design.md#34-완료-콜백의-가독성-문제와-개선-방안)을 제안합니다. [침입형 `ExModalCtrl` 목록](12_Sync_Popup_Nested_Loop_Design.md#35-침입형-exmodalctrl-검토)은 `ExWatch`에 반영했습니다. 현재는 `beginModal()`이 반환한 핸들로 응답하며, 기본 중첩 한도는 메인 루프를 포함해 8단계입니다.

[비동기 팝업의 완료 조건을 콜백 하나에서 처리하기](13_Async_Popup_Completion.md)에서는 시험용 `ExDialog::openNotify()`로 팝업의 완료 사유와 ID를 `ExCbInfo`에 담아 전달합니다. 화면에 한 번 연결한 리스너가 이 두 값으로 다음 동작을 정합니다. [`appdemo2`의 `openPopup()`에 적용한 예제](13_Async_Popup_Completion.md#7-appdemo2에-적용한-예제-openpopup과-onpopupdone)와 [채택 전에 정할 사항](13_Async_Popup_Completion.md#9-완료-통지-검토-의견)도 함께 정리했습니다. 다음 버전 릴리스 때 반영 여부를 결정할 예정입니다.

## 다른 임베디드 GUI 툴킷과 비교

[임베디드 GUI 툴킷 비교](17_Embedded_GUI_Toolkit_Comparison.md)는 extk를 LVGL, MiniGUI, Qt for MCUs와 실행 환경, UI 작성과 배포, 렌더링 경계, 라이선스 기준으로 비교합니다. 2026-12-09 기준 조사이며, [우선순위](17_Embedded_GUI_Toolkit_Comparison.md#6-extk에-적용할-우선순위)에서 빌더의 검증·빌드 흐름을 먼저 연결하자는 결론을 확인하면 됩니다.

## 화면 갱신과 렌더링

[ExWindow::render()](../refdoc/ko/api/ExWindow.md#render)가 `painted`에 기록하는 영역을 먼저 확인해주세요. 내용이 그대로인 패널을 이동할 때도 이전 위치의 배경을 복원하고 새 위치에 패널을 표시해야 합니다.

| 화면에서 관찰한 현상 | 문서 |
| --- | --- |
| `ExWindow`에 다시 그리는 부분과 패널에서 다시 계산하는 부분이 다릅니다. | [그림으로 보는 프레임과 갱신 영역](04_ExRender_Visual_Analysis.md) |
| 이동 중에 내용 그리기 콜백이 생략됩니다. | [전용 캔버스와 픽셀 재사용](02_ExRender_OwnGC_Analysis.md) |
| 숨겼던 자식이 다시 나타나거나 반투명 위젯 뒤의 배경이 바뀝니다. | [표시·숨김과 불투명 영역](07_ExRender_ShowHide_OpaqueCaching_Analysis.md) |
| 패널에 전용 캔버스를 붙이거나 작업 스레드가 준비한 이미지를 표시합니다. | [OwnGC 적용과 문제 진단](05_ExRender_Advanced_Guide.md) |
| 같은 문구를 다시 그릴 때 글자 배치를 재사용하면 출력 시간을 줄일 수 있습니다. | [exDrawText 호출 경로와 배치 재사용](23_DrawText_Call_Paths.md) |

## 성능과 회귀 검증

1. [성능 측정 예제](03_ExRender_Performance_Guide.md)로 이동과 색상 변경을 따로 실행해주세요. 내용 그리기와 부모 합성 횟수, 추가 버퍼 크기, 시간 분포를 비교합니다.
2. [개선 후보와 검증 기준](06_ExRender_Performance_Code_Recommendations.md)에서 떨어진 두 영역을 갱신하는 비용과 [패널 단위로 갱신 영역을 묶는 기준](06_ExRender_Performance_Code_Recommendations.md#321-복잡한-화면에서-갱신-영역을-묶는-기준)을 비교하면 됩니다.
3. [품질 검증과 배포 준비](08_ExRender_Quality_Evaluation_And_Distribution_Guide.md)에서 메모리 캔버스, X11 윈도우, 실제 장치별로 확인할 항목을 선택해주세요.
4. [ExImage와 EXGL의 비트맵 설계와 렌더링 성능 비교](09_ExRender_With_ExImage_And_EXGL.md)에서 픽셀을 직접 다룰 때와 표면에 그릴 때의 처리 시간, 메모리와 출력 차이를 확인합니다. [클래스 관계와 EXGL의 구조](09_ExRender_With_ExImage_And_EXGL.md#2-eximage-api와-exgl의-구조)는 2장에 도식으로 정리했습니다.

## 구현을 따라가려면

- [ExWidget](../../libex2/extk/exwidget.cpp)이 위치와 표시 상태의 변경을 알리고, [ExRender](../../libex2/extk/exrender.cpp)가 GUI 스레드에서 가시 영역을 계산하고 그립니다. [회귀 테스트](../../libex2/exux/tests/render.cpp)는 실제 픽셀과 갱신 영역만 복사한 결과를 함께 비교합니다.
- [ExSurface](../../libex2/exux/exsurface.cpp)는 작업 스레드가 별도 이미지에 그린 결과를 GUI에 전달합니다. 사용 예는 [appdemo2 애니메이션](../../appdemo2/src/view/wgtpages.cpp)에서 확인하면 됩니다.
- [앱 설명서](../refdoc/ko/app/README.md)에서 실행할 프로그램을 고르고 [appdemo2 사용 패턴](../extk.api/intro/appdemo2-02.md)에서 화면별 동작을 살펴보면 됩니다.

## 게시판과 블로그

[소개 글 01~30번](../extk.api/intro/README.md)에 이어 개발 노트 18편을 24개 글로 나누었습니다. 제목을 누르면 원고가 열립니다. 나눠 올린 글의 두 번째 부분부터는 그 부분이 시작하는 절로 이동합니다.

| 게시글 번호 | 원고 | 게시판 | 블로그 |
| --- | --- | --- | --- |
| 31 | [01편 · libex2 실습과 API 안내 (1/3)](01_libex2_API_Reference.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=31) | [블로그 원문](https://www.execunix.net/2026/12/extk-devnote-01-1.html) |
| 32 | [01편 · libex2 실습과 API 안내 (2/3)](01_libex2_API_Reference.md#94-기하-타입-exgeometh) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=32) | [블로그 원문](https://www.execunix.net/2026/12/extk-devnote-01-2.html) |
| 33 | [01편 · libex2 실습과 API 안내 (3/3)](01_libex2_API_Reference.md#913-extimer-extimerh) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=33) | [블로그 원문](https://www.execunix.net/2026/12/extk-devnote-01-3.html) |
| 34 | [02편 · ExRender의 전용 캔버스와 픽셀 재사용](02_ExRender_OwnGC_Analysis.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=34) | [블로그 원문](https://www.execunix.net/2026/12/extk-devnote-02.html) |
| 35 | [03편 · 전용 캔버스의 성능 측정 가이드](03_ExRender_Performance_Guide.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=35) | [블로그 원문](https://www.execunix.net/2026/12/extk-devnote-03.html) |
| 36 | [04편 · 그림으로 보는 ExRender의 갱신 영역](04_ExRender_Visual_Analysis.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=36) | [블로그 원문](https://www.execunix.net/2026/12/extk-devnote-04.html) |
| 37 | [05편 · 전용 캔버스(OwnGC) 적용과 문제 진단](05_ExRender_Advanced_Guide.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=37) | [블로그 원문](https://www.execunix.net/2026/12/extk-devnote-05.html) |
| 38 | [06편 · ExRender 성능 개선 후보와 검증 기준](06_ExRender_Performance_Code_Recommendations.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=38) | [블로그 원문](https://www.execunix.net/2026/12/extk-devnote-06.html) |
| 39 | [07편 · 위젯 표시·숨김과 불투명 영역의 재사용](07_ExRender_ShowHide_OpaqueCaching_Analysis.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=39) | [블로그 원문](https://www.execunix.net/2026/12/extk-devnote-07.html) |
| 40 | [08편 · ExRender 품질 검증과 배포 준비](08_ExRender_Quality_Evaluation_And_Distribution_Guide.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=40) | [블로그 원문](https://www.execunix.net/2026/12/extk-devnote-08.html) |
| 41 | [09편 · ExImage와 EXGL의 비트맵 설계와 렌더링 성능 비교](09_ExRender_With_ExImage_And_EXGL.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=41) | [블로그 원문](https://www.execunix.net/2026/12/extk-devnote-09.html) |
| 42 | [10편 · ExCallback의 침입형 리스트와 고정 풀 설계 (1/2)](10_ExListenerList_Intrusive_List_Review.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=42) | [블로그 원문](https://www.execunix.net/2026/12/extk-devnote-10-1.html) |
| 43 | [10편 · ExCallback의 침입형 리스트와 고정 풀 설계 (2/2)](10_ExListenerList_Intrusive_List_Review.md#5-팝업-등록과-실패-복구) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=43) | [블로그 원문](https://www.execunix.net/2026/12/extk-devnote-10-2.html) |
| 44 | [11편 · 윈도우 메시지 처리를 위한 스레드 설계 (1/2)](11_Window_Message_Thread_Design.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=44) | [블로그 원문](https://www.execunix.net/2026/12/extk-devnote-11-1.html) |
| 45 | [11편 · 윈도우 메시지 처리를 위한 스레드 설계 (2/2)](11_Window_Message_Thread_Design.md#2114-보조-스레드-대기-시험-결과) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=45) | [블로그 원문](https://www.execunix.net/2026/12/extk-devnote-11-2.html) |
| 46 | [12편 · 모달 대화상자의 중첩 루프 보강과 완료 처리 (1/2)](12_Sync_Popup_Nested_Loop_Design.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=46) | [블로그 원문](https://www.execunix.net/2026/12/extk-devnote-12-1.html) |
| 47 | [12편 · 모달 대화상자의 중첩 루프 보강과 완료 처리 (2/2)](12_Sync_Popup_Nested_Loop_Design.md#3-대안) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=47) | [블로그 원문](https://www.execunix.net/2026/12/extk-devnote-12-2.html) |
| 48 | [13편 · 비동기 팝업의 완료 조건을 콜백 하나에서 처리하기](13_Async_Popup_Completion.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=48) | [블로그 원문](https://www.execunix.net/2026/12/extk-devnote-13.html) |
| 49 | [14편 · ExCallback 구조와 성능 평가 (1/2)](14_ExCallback_Structure_and_Performance.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=49) | [블로그 원문](https://www.execunix.net/2026/12/extk-devnote-14-1.html) |
| 50 | [14편 · ExCallback 구조와 성능 평가 (2/2)](14_ExCallback_Structure_and_Performance.md#5-콜백-시스템-비교) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=50) | [블로그 원문](https://www.execunix.net/2026/12/extk-devnote-14-2.html) |
| 51 | [15편 · ExStream 통신 계층의 설계와 추가 과정](15_ExStream_Design.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=51) | [블로그 원문](https://www.execunix.net/2026/12/extk-devnote-15.html) |
| 52 | [16편 · ExGate 설계: 약한 타입 검사 위의 람다 연결과 임베디드 성능](16_ExGate_Design.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=52) | [블로그 원문](https://www.execunix.net/2026/12/extk-devnote-16.html) |
| 53 | [17편 · 임베디드 GUI 툴킷 비교 — extk, LVGL, MiniGUI, Qt for MCUs](17_Embedded_GUI_Toolkit_Comparison.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=53) | [블로그 원문](https://www.execunix.net/2026/12/extk-devnote-17.html) |
| 54 | [18편 · ExTimer의 예약과 호출 — 침입형 레드블랙 트리로 바꾼 이유](18_ExTimer_Intrusive_Red_Black_Tree.md) | [게시판 원문](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=54) | [블로그 원문](https://www.execunix.net/2026/12/extk-devnote-18.html) |
