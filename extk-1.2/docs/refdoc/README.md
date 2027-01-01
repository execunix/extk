# libec2 · libex2 · libexux Reference

[English](README.en.md)

콘솔 앱은 [libec2](../../libex2/CORE.md)로 통신과 이벤트를 처리합니다.
그래픽 앱에서는 [libex2](../../libex2/extk/extk2.h)가 같은 API를 제공합니다.
`libex2`는 입력을 위젯에 전달하고 화면을 갱신합니다.
버튼, 리스트뷰와 대화상자가 필요하면 [libexux](../../libex2/exux/README.md)를 함께 사용합니다.

[통합 설계와 이관 안내](../devnote/22_Integrated_Design.md)에서 라이브러리 선택과 위젯 계층을,
[설계 문서](../../../DESIGN.md)에서 저장소의 수명과 스레드별 처리 순서를 확인하면 됩니다.

| 구분 | 한국어 | English | 찾아볼 내용 |
| --- | --- | --- | --- |
| 고정 저장소 | [소스 SDK](../../libex2/SDK.md) · [워치](ko/api/ExWatch.md#init) · [큐](ko/api/ExWatch.md#post) · [스트림](ko/api/ExStream.md#preparebuffers) | [Source SDK](../../libex2/SDK.en.md) · [Watch](en/api/ExWatch.md#init) · [Queue](en/api/ExWatch.md#post) · [Streams](en/api/ExStream.md#preparebuffers) | 소유자가 제공하는 입출력 슬롯, 게시 큐와 송수신 버퍼 |
| API | [API 문서 목록](ko/index-api.md) · [API 색인](ko/api/README.md) | [API titles](en/index-api.md) · [API index](en/api/README.md) | 공개 헤더, 호출 순서, 클래스와 멤버, 인자와 반환값, C++17 예제 |
| 콘솔 · libec2 | [초기화](ko/api/ExModule.md#init) · [appcore](ko/app/appcore.md) | [Initialization](en/api/ExModule.md#init) · [appcore](en/app/appcore.md) | [excu2.h](../../libex2/excu/excu2.h)로 사용하는 공통 API와 통신 시험 |
| UX · libex2 | [초기화부터 메인 루프까지](ko/api/README.md#libex2-시작하기) · [appdemo](ko/app/appdemo.md) | [Getting started](en/api/README.md#getting-started-with-libex2) · [appdemo](en/app/appdemo.md) | 윈도우 생성, 위젯 입력, 포커스와 화면 갱신 |
| 입력과 콜백 | [ExPolyFunc](ko/api/ExCallback.md#expolyfunc) · [ExCallbackPool](ko/api/ExCallback.md#excallbackpool) · [콜백 타입](ko/api/ExCallback.md#excallbacktype) · [입력 순서](ko/api/ExCallback.md#ex_cbactivate) | [ExPolyFunc](en/api/ExCallback.md#expolyfunc) · [ExCallbackPool](en/api/ExCallback.md#excallbackpool) · [Callback types](en/api/ExCallback.md#excallbacktype) · [Input sequence](en/api/ExCallback.md#ex_cbactivate) | 이벤트 종류, 콜백 인자와 반환 코드 |
| 스레드와 동기화 | [워치](ko/api/ExWatch.md) · [스레드](ko/api/ExThread.md) · [뮤텍스](ko/api/ExMutex.md) · [ExEvCnt](ko/api/ExEvCnt.md) | [Watch](en/api/ExWatch.md) · [Threads](en/api/ExThread.md) · [Mutexes](en/api/ExMutex.md) · [ExEvCnt](en/api/ExEvCnt.md) | 입출력 감시, 작업 스레드와 잠금 |
| 좌표와 이미지 | [사각형](ko/api/ExBox.md) · [영역](ko/api/ExRegion.md) · [캔버스](ko/api/ExCanvas.md) · [이미지](ko/api/ExImage.md) | [Rectangles](en/api/ExBox.md) · [Regions](en/api/ExRegion.md) · [Canvas](en/api/ExCanvas.md) · [Images](en/api/ExImage.md) | 영역 연산, 그리기 버퍼와 픽셀 복사 |
| 클래스 계층도 | [libex2](ko/api/ClassHierarchy.md#libex2) · [툴킷](ko/api/ClassHierarchy.md#libexux) | [libex2](en/api/ClassHierarchy.md#libex2) · [Toolkit](en/api/ClassHierarchy.md#libexux) | 기반 클래스와 파생 클래스, 위젯 트리와 타입 정보 비교 |
| libec2 / libex2 | [UTF-8](ko/api/ExIconv.md) · [ExModule](ko/api/ExModule.md) · [ExPath](ko/api/ExPath.md) · [플랫폼 함수](ko/api/Platform.md) | [UTF-8](en/api/ExIconv.md) · [ExModule](en/api/ExModule.md) · [ExPath](en/api/ExPath.md) · [Platform functions](en/api/Platform.md) |
| libex2 | [윈도우 제목](ko/api/ExWindow.md#settitle) · [전체 화면](ko/api/ExWindow.md#showfullscreen) · [연결](ko/api/ExLink.md) · [수명](ko/api/ExLife.md) · [스트림](ko/api/ExStream.md) · [소켓](ko/api/ExSocket.md) · [포커스](ko/api/ExFocusScope.md) · [화면 변환](ko/api/ExScreenTransform.md) | [Window titles](en/api/ExWindow.md#settitle) · [Full screen](en/api/ExWindow.md#showfullscreen) · [Links](en/api/ExLink.md) · [Lifetimes](en/api/ExLife.md) · [Streams](en/api/ExStream.md) · [Sockets](en/api/ExSocket.md) · [Focus](en/api/ExFocusScope.md) · [Screen transforms](en/api/ExScreenTransform.md) | [extk2.h](../../libex2/extk/extk2.h)로 사용하는 공통 API와 UX 전용 API |
| libexux | [버튼](ko/api/ExButton.md) · [버튼 그룹](ko/api/ExButtonGroup.md) · [대화상자](ko/api/ExDialog.md) | [Buttons](en/api/ExButton.md) · [Button groups](en/api/ExButtonGroup.md) · [Dialogs](en/api/ExDialog.md) | [exux2.h](../../libex2/exux/exux2.h)로 사용하는 툴킷 API |
| 한글과 UTF-8 | [입력 이벤트](ko/api/ExTextInput.md) · [내장 자판](ko/api/ExHangulInput.md) · [위젯](ko/api/ExTextField.md) · [글자 배치](ko/api/ExTextLayout.md) · [윈도우 호스트](ko/api/ExHost.md) | [Input events](en/api/ExTextInput.md) · [Keyboard](en/api/ExHangulInput.md) · [Field](en/api/ExTextField.md) · [Layout](en/api/ExTextLayout.md) · [Host](en/api/ExHost.md) | 조합, 확정, 취소, 글자 경계와 그리기 |
| 문서 편집 | [편집기](ko/api/ExTextEditor.md) · [문서](ko/api/ExTextDocument.md) · [클립보드](ko/api/ExClipboard.md) | [Editor](en/api/ExTextEditor.md) · [Document](en/api/ExTextDocument.md) · [Clipboard](en/api/ExClipboard.md) | 줄 번호, 선택, 검색, 바꾸기와 실행 취소 |
| EXGL · Cairo | [AppGl](ko/api/AppGl.md) · [ExglSurface](ko/api/ExglSurface.md) · [문자열 정렬](ko/api/ExglText.md#align) · [픽셀 편집](ko/api/AppGl.md#examples) | [AppGl](en/api/AppGl.md) · [ExglSurface](en/api/ExglSurface.md) · [Text alignment](en/api/ExglText.md#align) · [Edit pixels](en/api/AppGl.md#examples) | 변경 영역 그리기, 픽셀 접근, PNG 입출력, 글리프 변환 |
| Example | [버튼 배치와 PNG 저장](ko/api/README.md#examples) | [Render buttons to PNG](en/api/README.md#examples) | [buttons.cpp](examples/buttons.cpp) 빌드와 실행, 윈도우 크기별 결과 비교 |
| C++17 | [독립 예제 실행](ko/api/README.md#독립-예제-실행) | [Run standalone examples](en/api/README.md#run-standalone-examples) | 입력, 스레드, 메시지, 스트림, 소켓, 그리기 등 29개 예제 중 하나를 골라 문서에서 추출하고 실행하는 방법 |
| App | [앱 문서 목록](ko/index-app.md) · [앱 설명서](ko/app/README.md) | [App titles](en/index-app.md) · [App reference](en/app/README.md) | 실행 형식, 옵션과 조작법, 환경 설정, 파일, 종료 상태, 빌드와 실행 예제 |

## 빌드와 입력 확인

| 확인할 내용 | 한국어 | English |
| --- | --- | --- |
| 운영체제별 글자 배치와 ICU 설정 | [빌드 환경](ko/app/README.md#글자-배치와-빌드-환경) | [Build environments](en/app/README.md#text-layout-by-build-environment) |
| 반각 한글 자모의 폭과 NFC 정규화 | [C++17 예제](ko/api/ExTextLayout.md#한글-자모와-nfc-확인하기) | [Run the C++17 example](en/api/ExTextLayout.md#check-hangul-and-nfc) |
| 편집 중 포커스 이동과 저장 | [입력란 검증](ko/api/ExTextField.md#commit) · [빌더 검색](ko/app/extkbldr.md#텍스트-파일-열기와-검색) | [Validation](en/api/ExTextField.md#commit) · [Editor search](en/app/extkbldr.md#open-and-search-text-files) |

[EXTK.API 실습과 관련 API](../extk.api/README.md#코드와-예제를-함께-읽기)에서 위젯 좌표, 이미지 조회, 타이머와 입력 재생을 예제별로 확인하면 됩니다.

## App

앱별 코드 해설은 통신 요청이나 화면 입력을 처리할 때 어떤 함수가 어떤 순서로 호출되는지 설명합니다. 각 편에서 연결한 소스 코드를 보면 앱의 상태를 저장하는 자료구조와 데이터를 처리하는 알고리즘을 확인할 수 있습니다.

- [appcore](ko/app/appcore.md)는 GUI 없이 `libec2`의 이벤트 처리와 통신을 시험합니다. [TCP 왕복 (Korean)](ko/app/appcore-01.md) · [TCP round trip (English)](en/app/appcore-01.md)
- [appdemo](ko/app/appdemo.md)에서 기본 위젯 트리, 이벤트, 메뉴와 팝업을 살펴보면 됩니다. [EXGL 팩과 빌드 설정 (Korean)](ko/app/appdemo.md#exgl) · [EXGL packs and build options (English)](en/app/appdemo.md#exgl) · [코드 해설 목차 (Korean)](ko/app/appdemo.md#구현-따라가기) · [Code walkthroughs (English)](en/app/appdemo.md#implementation-walkthrough)
- [appdemo2](ko/app/appdemo2.md)에서는 리스트뷰를 조작하고 로봇 애니메이션을 살펴볼 수 있습니다. X11·fb0·Windows 환경에서 입력 녹화와 재생도 지원합니다. [코드 해설 목차 (Korean)](ko/app/appdemo2.md#구현-따라가기) · [Code walkthroughs (English)](en/app/appdemo2.md#implementation-walkthrough)
- [appcai](ko/app/appcai.md)는 여러 영상을 격자에 표시하고 선택한 채널의 소리를 재생합니다. [격자 배치와 오디오 채널 선택 (Korean)](ko/app/appcai-01.md) · [Grid layout and audio channel selection (English)](en/app/appcai-01.md)
- [apptetris](ko/app/apptetris.md)는 X11과 [Windows](ko/app/apptetris.md#windows에서-빌드하고-실행하기)에서 키보드와 버튼으로 조작하거나 고정 시드로 초기 화면을 저장할 수 있습니다. [코드 해설 목차 (Korean)](ko/app/apptetris.md#구현-따라가기) · [Code walkthroughs (English)](en/app/apptetris.md#implementation-walkthrough)
- [extkbldr](ko/app/extkbldr.md)에서 XML 화면을 검증하고 PNG와 C++ 코드를 생성할 수 있습니다. [코드 해설 목차 (Korean)](ko/app/extkbldr.md#구현-따라가기) · [Code walkthroughs (English)](en/app/extkbldr.md#implementation-walkthrough)

## 개발 기록

[그누보드용 한영 웹페이지 생성과 게시](web/README.md)

[빌드와 사용법](../../libex2/exux/README.md) · [변경 이력](libexux.md) · [작업 메모](../../libex2/exux/workmemo.md) · [개발 노트와 렌더링 실험](../devnote/README.md)
