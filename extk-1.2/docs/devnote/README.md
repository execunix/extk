# libex2와 libextk 개발 노트

[API 색인](../refdoc/ko/api/README.md) · [코어 계층도](../refdoc/ko/api/ClassHierarchy.md#libex2) · [툴킷 계층도](../refdoc/ko/api/ClassHierarchy.md#libextk) · [변경 이력](../refdoc/libextk.md)

2026-12-24 기준으로 현재 소스의 동작과 실험 방법을 정리했습니다. 함수별 원형과 반환값은 [API 레퍼런스](../refdoc/ko/api/README.md)에서, 구현을 바꿀 때 함께 확인할 항목은 [작업 메모](../../libextk/workmemo.md)에서 찾아보면 됩니다. 새 노트의 구성과 이름 규칙은 [개발 노트 작성 안내](00_DevNote.md)에서 확인하면 됩니다.

## API와 예제

| 확인하려는 내용 | 문서 |
| --- | --- |
| `<ex.h>`만 사용해 위젯을 그리고 수신자를 파괴한 뒤 연결 상태를 확인합니다. | [libex2 실습과 API 안내](01_libex2_API_Reference.md) |
| `ExWindow`, 메시지, 타이머, 툴킷과 빌더의 선언을 찾고 코어 및 툴킷 예제를 실행합니다. | [API 상세 참조](01_libex2_API_Reference.md#9-api-상세-참조) · [앱 예제](01_libex2_API_Reference.md#923-사용-예와-최소-앱-골격) |
| 콜백의 중첩 호출과 지연 삭제를 살펴보고 목록 복사를 금지한 이유와 변경 전 재현 결과를 확인합니다. | [ExListenerList의 `influx`와 `flag` 정의 및 적합성 검토](09_ExListenerList_Influx_Flag_Analysis.md) |
| 호출자 소유 노드의 등록·호출 비용과 호환성을 비교하고 `std::list`로 복원한 이유를 확인합니다. | [ExListenerList 침입형 리스트 적용과 취소 결정](10_ExListenerList_Intrusive_List_Review.md) |
| 설정 버튼의 콜백 호출과 자동 해제를 따라가며 `addListener()`와 `connect()`의 호출 시간과 할당량을 비교합니다. | [ExCallback 구조와 성능 평가](14_ExCallback_Structure_and_Performance.md) · [측정 결과](14_ExCallback_Structure_and_Performance.md#6-호출-시간과-메모리-측정) · [재현 방법](14_ExCallback_Structure_and_Performance.md#71-호스트에서-측정하기) |
| 통신 계층 `exstream`을 검토하고 Linux 구현, 공통 인터페이스, 원형 버퍼와 framer, Windows 구현, 유실 알림, 대기 타이머, Overlapped 엔진 분리까지 추가한 과정을 확인합니다. | [exstream 통신 계층의 설계와 추가 과정](15_ExStream_Design.md) · [구현 과정](15_ExStream_Design.md#2-구현-과정) · [남은 과제](15_ExStream_Design.md#4-남은-과제) |
| `ExSlot`이 `ExGate`가 되어 람다를 연결하고 `EtHost` 입력 콜백을 대신하기까지의 결정과, 연결·호출 비용을 확인합니다. | [ExGate 설계](16_ExGate_Design.md) · [설계 과정](16_ExGate_Design.md#2-설계-과정) · [비용 측정](16_ExGate_Design.md#4-비용-측정) |

## Main Watch의 스레드와 팝업 처리

[윈도우 메시지 처리를 위한 스레드 설계](11_Window_Message_Thread_Design.md)는 Windows에서 윈도우를 이동하거나 크기를 조절할 때 타이머와 I/O 처리가 지연되는 원인과 이를 해결하는 스레드 구성을 다룹니다. [권장 설계](11_Window_Message_Thread_Design.md#31-권장-설계)의 결론은 Windows에서는 메시지 루프와 대기를 나눌 스레드가 두 개 필요하고, Linux는 지금처럼 한 스레드로 충분하다는 것입니다. [Window Thread 분리](11_Window_Message_Thread_Design.md#25-window-thread-분리-시험)와 [보조 스레드 대기](11_Window_Message_Thread_Design.md#211-대기를-항상-보조-스레드에-두는-안)도 시험했습니다.

[모달 대화상자의 중첩 루프 보강과 완료 처리](12_Sync_Popup_Nested_Loop_Design.md)는 모달 대화상자가 Main Watch를 중첩해 실행할 때 생기는 문제와 보강 방안을 다룹니다. [권장 설계](12_Sync_Popup_Nested_Loop_Design.md#31-권장-설계)의 결론은 대화상자를 동기 `exec()`로 유지하고 중첩 루프의 해제 처리는 침입형 `ExModalCtrl` 목록으로 보강하며, 호출자가 응답을 기다리면 안 되는 곳에만 비동기 완료를 쓴다는 것입니다.

- [2장 검토안](12_Sync_Popup_Nested_Loop_Design.md#2-검토안)에서는 [여덟 가지 중첩 이벤트 루프 구현과 EXTK](12_Sync_Popup_Nested_Loop_Design.md#25-중첩-이벤트-루프-구현-사례와-extk-비교)를 비교합니다. [GTK 3과 EXTK의 중복 응답 시험](12_Sync_Popup_Nested_Loop_Design.md#252-바깥-승인과-안쪽-중복-응답-시험)과 [`EtDialog::exec()`와 `ExModalBlock()`을 섞어 호출한 시험](12_Sync_Popup_Nested_Loop_Design.md#253-etdialog와-exmodalblock을-섞어-호출한-시험)에서 종료 요청과 복귀 순서를 확인할 수 있습니다. [모달 호출 깊이](12_Sync_Popup_Nested_Loop_Design.md#26-exmodalblock과-exmodalunblock의-호출-깊이)와 [중간 취소](12_Sync_Popup_Nested_Loop_Design.md#29-중간-취소-시험과-수명-문제)도 시험했습니다.
- [3장 대안](12_Sync_Popup_Nested_Loop_Design.md#3-대안)에서는 [동기 `exec()`를 유지하는 방안](12_Sync_Popup_Nested_Loop_Design.md#344-권장안-동기-우선-필요한-곳만-비동기-완료)과 [중첩 대기를 줄이는 방법](12_Sync_Popup_Nested_Loop_Design.md#32-중첩-대기-없이-모달-처리하기), [완료 콜백의 가독성 개선 방안](12_Sync_Popup_Nested_Loop_Design.md#34-완료-콜백의-가독성-문제와-개선-방안)을 제안합니다. [침입형 `ExModalCtrl` 목록](12_Sync_Popup_Nested_Loop_Design.md#35-침입형-exmodalctrl-검토)은 다음 버전 릴리스 때 반영 여부를 결정할 예정입니다.

[비동기 팝업의 완료 조건을 콜백 하나에서 처리하기](13_Async_Popup_Completion.md)는 호출자가 응답을 기다리지 않는 팝업의 완료를 `EtDialog::openNotify()`가 `ExCbInfo`로 알리고, 화면의 리스너 하나가 팝업 ID와 완료 사유로 다음 동작을 정하는 방법을 시험했습니다. [`appdemo2`의 `openPopup()`에 적용한 예제](13_Async_Popup_Completion.md#7-appdemo2에-적용한-예제-openpopup과-onpopupdone)와 [채택 전에 정할 사항](13_Async_Popup_Completion.md#9-완료-통지-검토-의견)도 함께 정리했습니다. 다음 버전 릴리스 때 반영 여부를 결정할 예정입니다.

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

## 성능과 회귀 검증

1. [성능 측정 예제](03_ExRender_Performance_Guide.md)로 이동과 색상 변경을 따로 실행해주세요. 내용 그리기와 부모 합성 횟수, 추가 버퍼 크기, 시간 분포를 비교합니다.
2. [개선 후보와 검증 기준](06_ExRender_Performance_Code_Recommendations.md)에서 떨어진 두 영역을 갱신하는 비용을 살펴보면 됩니다. 제안한 변경은 적용 조건과 함께 설명합니다.
3. [품질 검증과 배포 준비](08_ExRender_Quality_Evaluation_And_Distribution_Guide.md)에서 메모리 캔버스, X11 윈도우, 실제 장치별로 확인할 항목을 선택해주세요.

## 구현을 따라가려면

- [ExWidget](../../libex2/exwidget.cpp)이 위치와 표시 상태의 변경을 알리고, [ExRender](../../libex2/exrender.cpp)가 GUI 스레드에서 가시 영역을 계산하고 그립니다. [회귀 테스트](../../libextk/tests/render.cpp)는 실제 픽셀과 갱신 영역만 복사한 결과를 함께 비교합니다.
- [EtSurface](../../libextk/etsurface.cpp)는 작업 스레드가 별도 이미지에 그린 결과를 GUI에 전달합니다. [appdemo2 애니메이션](../../appdemo2/src/view/wgtpages.cpp)에서 사용 예를 확인해주세요.
- [앱 설명서](../refdoc/ko/app/README.md)에서 실행할 프로그램을 고르고 [appdemo2 사용 패턴](../extk.api/intro/appdemo2-02.md)에서 화면별 동작을 살펴보면 됩니다.
