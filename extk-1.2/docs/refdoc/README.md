# libex2 · libextk Reference

| 구분 | 한국어 | English | 찾아볼 내용 |
| --- | --- | --- | --- |
| API | [API 색인](ko/api/README.md) | [API index](en/api/README.md) | 공개 헤더, 호출 순서, 클래스와 멤버, 인자와 반환값, C++17 예제 |
| libex2 시작하기 | [초기화부터 메인 루프까지](ko/api/README.md#libex2-시작하기) | [Getting started](en/api/README.md#getting-started-with-libex2) | [EXTK.API](../extk.api/README.md)에 게시했던 함수별 레퍼런스를 통합한 한영 문서 |
| 입력과 콜백 | [콜백 타입](ko/api/ExCallback.md#excallbacktype) · [입력 순서](ko/api/ExCallback.md#ex_cbactivate) | [Callback types](en/api/ExCallback.md#excallbacktype) · [Input sequence](en/api/ExCallback.md#ex_cbactivate) | 이벤트 종류, 콜백 인자와 반환 코드 |
| 스레드와 동기화 | [워치](ko/api/ExWatch.md) · [스레드](ko/api/ExThread.md) · [뮤텍스](ko/api/ExMutex.md) | [Watch](en/api/ExWatch.md) · [Threads](en/api/ExThread.md) · [Mutexes](en/api/ExMutex.md) | 입출력 감시, 작업 스레드와 잠금 |
| 좌표와 이미지 | [사각형](ko/api/ExBox.md) · [영역](ko/api/ExRegion.md) · [캔버스](ko/api/ExCanvas.md) · [이미지](ko/api/ExImage.md) | [Rectangles](en/api/ExBox.md) · [Regions](en/api/ExRegion.md) · [Canvas](en/api/ExCanvas.md) · [Images](en/api/ExImage.md) | 영역 연산, 그리기 버퍼와 픽셀 복사 |
| 클래스 계층도 | [코어](ko/api/ClassHierarchy.md#libex2) · [툴킷](ko/api/ClassHierarchy.md#libextk) | [Core](en/api/ClassHierarchy.md#libex2) · [Toolkit](en/api/ClassHierarchy.md#libextk) | 기반 클래스와 파생 클래스, 위젯 트리와 타입 정보 비교 |
| libex2 | [UTF-8](ko/api/ExIconv.md) · [윈도우 제목](ko/api/ExWindow.md#settitle) · [전체 화면](ko/api/ExWindow.md#showfullscreen) · [연결](ko/api/ExLink.md) · [수명](ko/api/ExLife.md) · [스트림](ko/api/ExStream.md) · [소켓](ko/api/ExSocket.md) · [포커스](ko/api/ExFocusScope.md) · [화면 변환](ko/api/ExScreenTransform.md) | [UTF-8](en/api/ExIconv.md) · [Window titles](en/api/ExWindow.md#settitle) · [Full screen](en/api/ExWindow.md#showfullscreen) · [Links](en/api/ExLink.md) · [Lifetimes](en/api/ExLife.md) · [Streams](en/api/ExStream.md) · [Sockets](en/api/ExSocket.md) · [Focus](en/api/ExFocusScope.md) · [Screen transforms](en/api/ExScreenTransform.md) | [ex.h](../../libex2/ex.h)로 사용하는 코어 API |
| libextk | [버튼](ko/api/EtButton.md) · [버튼 그룹](ko/api/EtButtonGroup.md) · [대화상자](ko/api/EtDialog.md) | [Buttons](en/api/EtButton.md) · [Button groups](en/api/EtButtonGroup.md) · [Dialogs](en/api/EtDialog.md) | [et.h](../../libextk/et.h)로 사용하는 툴킷 API |
| 한글과 UTF-8 | [입력 이벤트](ko/api/EtTextInput.md) · [내장 자판](ko/api/EtHangulInput.md) · [위젯](ko/api/EtTextField.md) · [글자 배치](ko/api/EtTextLayout.md) · [윈도우 호스트](ko/api/EtHost.md) | [Input events](en/api/EtTextInput.md) · [Keyboard](en/api/EtHangulInput.md) · [Field](en/api/EtTextField.md) · [Layout](en/api/EtTextLayout.md) · [Host](en/api/EtHost.md) | 조합, 확정, 취소, 글자 경계와 그리기 |
| Cairo | [ExCairo](ko/api/ExCairo.md) · [픽셀 편집](ko/api/ExCairo.md#examples) | [ExCairo](en/api/ExCairo.md) · [Edit pixels](en/api/ExCairo.md#examples) | 변경 영역 그리기, 픽셀 접근, PNG 입출력, 글리프 변환 |
| Example | [버튼 배치와 PNG 저장](ko/api/README.md#examples) | [Render buttons to PNG](en/api/README.md#examples) | [buttons.cpp](examples/buttons.cpp) 빌드와 실행, 윈도우 크기별 결과 비교 |
| C++17 | [독립 예제 실행](ko/api/README.md#독립-예제-실행) | [Run standalone examples](en/api/README.md#run-standalone-examples) | 초기화, 입력, 스레드, 타이머, 메시지와 그리기 예제 17개를 문서에서 추출해 실행 |
| App | [앱 설명서](ko/app/README.md) | [App reference](en/app/README.md) | 실행 형식, 옵션과 조작법, 환경 설정, 파일, 종료 상태, 빌드와 실행 예제 |

## 빌드와 입력 확인

| 확인할 내용 | 한국어 | English |
| --- | --- | --- |
| 운영체제별 ICU·Cairo·HarfBuzz 설정 | [빌드 환경](ko/app/README.md#글자-배치와-빌드-환경) | [Build environments](en/app/README.md#text-layout-by-build-environment) |
| 반각 한글 자모의 폭과 NFC 정규화 | [C++17 예제](ko/api/EtTextLayout.md#한글-자모와-nfc-확인하기) | [Run the C++17 example](en/api/EtTextLayout.md#check-hangul-and-nfc) |
| 편집 중 포커스 이동과 저장 | [입력란 검증](ko/api/EtTextField.md#commit) · [빌더 검색](ko/app/extkbldr.md#텍스트-파일-열기와-검색) | [Validation](en/api/EtTextField.md#commit) · [Editor search](en/app/extkbldr.md#open-and-search-text-files) |

[EXTK.API 실습과 관련 API](../extk.api/README.md#코드와-예제를-함께-읽기)에서 위젯 좌표, 이미지 조회, 타이머와 입력 재생을 예제별로 확인하면 됩니다.

## App

앱별로 6편씩 구성한 코드 해설에서 입력이 화면을 바꾸는 과정을 따라가세요. 각 편에서 상태를 보관하는 자료구조와 처리 알고리즘, 관련 함수의 소스 코드를 확인할 수 있습니다.

- [appdemo](ko/app/appdemo.md)에서 기본 위젯 트리, 이벤트, 메뉴와 팝업을 살펴보세요. [상세 목차](ko/app/appdemo.md#구현-따라가기) · [English](en/app/appdemo.md#implementation-walkthrough)
- [appdemo2](ko/app/appdemo2.md)에서는 X11·fb0·Windows에서 리스트뷰를 조작하고 로봇 애니메이션을 확인하거나 입력을 녹화·재생할 수 있습니다. [상세 목차](ko/app/appdemo2.md#구현-따라가기) · [English](en/app/appdemo2.md#implementation-walkthrough)
- [apptetris](ko/app/apptetris.md)는 X11과 [Windows](ko/app/apptetris.md#windows에서-빌드하고-실행하기)에서 키보드와 버튼으로 조작하거나 고정 시드로 초기 화면을 저장할 수 있습니다. [상세 목차](ko/app/apptetris.md#구현-따라가기) · [English](en/app/apptetris.md#implementation-walkthrough)
- [extkbldr](ko/app/extkbldr.md)에서 XML 화면을 검증하고 PNG와 C++ 코드를 생성할 수 있습니다. [상세 목차](ko/app/extkbldr.md#구현-따라가기) · [English](en/app/extkbldr.md#implementation-walkthrough)

## 개발 기록

[그누보드용 한영 웹페이지 생성과 게시](web/README.md)

[빌드와 사용법](../../libextk/README.md) · [변경 이력](libextk.md) · [작업 메모](../../libextk/workmemo.md) · [개발 노트와 렌더링 실험](../devnote/README.md)
