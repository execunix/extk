# libexux 변경 이력

[English](libexux.en.md)

[API 레퍼런스](ko/api/README.md) · [App 색인](ko/app/README.md) · [작업 메모](../../libex2/exux/workmemo.md)

## 2027-01-02 · 문단 배치와 그리기 컨텍스트

- 공용 위젯 라이브러리의 링크 이름이 `libexux`로 바뀌었습니다. 정적 링크 순서는 `libexux`, `libex2`, 시스템 라이브러리입니다.
- [ExCanvas](ko/api/ExCanvas.md#gc)는 콜백 사이에 컨텍스트를 재사용합니다. [ExBasic](ko/api/ExBasic.md)은 EXGL로 그립니다. 앱이 Cairo를 선택하면 [AppGl](ko/api/AppGl.md#appgl)을 통해 같은 픽셀 버퍼에 그립니다.
- [ExTextLayout::Block](ko/api/ExTextLayout.md#block)은 문단을 배치하고 [ExRes](ko/api/ExRes.md#setfallbackfonts)는 대체 글꼴 순서를 지정합니다. [ExLabel](ko/api/ExLabel.md#setwrap)은 줄바꿈을, [ExTextField](ko/api/ExTextField.md#setmultiline)는 여러 줄 입력을 지원합니다.
- [ExTextDocument](ko/api/ExTextDocument.md)는 UTF-8 문서를 관리합니다. [ExTextEditor](ko/api/ExTextEditor.md)는 선택과 편집을 처리하고 [ExClipboard](ko/api/ExClipboard.md)는 텍스트를 주고받습니다.
- [ExHost](ko/api/ExHost.md#init)에서 앱을 초기화하고 [ExPath](ko/api/ExPath.md)로 파일 경로를 처리합니다. [ExProject](ko/api/ExProject.md)에서 문서와 프로젝트 저장 함수를 확인할 수 있습니다.

## 2026-12-31 · 생성 파일 보호와 편집기 입력

- [extkbldr](ko/app/extkbldr.md#files)가 만드는 새 Makefile은 중간 파일을 `.<이름>.build/`에 저장하고 빌드와 `clean` 전에 실행 파일이 바뀌었는지 확인합니다. 편집기에서는 포인터 입력이 취소되면 드래그를 확정하지 않습니다.
- [ExCodegen](ko/api/ExCodegen.md#write)은 기존 `ScreenUi` 진입점을 유지하고 `[[maybe_unused]]`를 붙인 매개변수를 인식합니다. 기본 클래스 이름을 정할 때 X11 이벤트 이름과 `XEvent`, `XImage`도 확인합니다.

## 2026-12-30 · 메뉴와 팝업의 입력 범위

- [ExComboBox](ko/api/ExComboBox.md#open)는 리스트뷰 크기로 팝업을 그리고 화면 안에서 바깥 클릭을 받습니다. 화면을 이동한 직후에도 새 위치에서 항목을 선택할 수 있습니다. `setGeometry()`로 화면 크기를 바꿔 앵커를 적용하면 리스트뷰를 상자 위에 둘지 아래에 둘지 다시 계산합니다.
- [extkbldr](ko/app/extkbldr.md#controls)는 메뉴를 열어도 메뉴 막대에 포커스 테두리를 표시합니다. 항목 사이를 이동하면 이전 행과 새 행을 다시 그립니다.

## 2026-12-29 · extkbldr 저장과 코드 생성

- [extkbldr](ko/app/extkbldr.md#저장-충돌과-코드-생성)는 첫 저장 전에 같은 이름의 파일이 생기면 덮어쓸지 확인합니다. 프로젝트 파일이 외부에서 바뀌면 모듈 원문을 저장하기 전에 중단합니다. 한글 프로젝트 이름을 출력 경로에 유지하고 기존 파일의 원본 프로젝트를 확인합니다. 입력 XML과 빌드 산출물의 경로가 겹치면 `--force`를 지정해도 생성을 중단합니다.
- [ExCodegen](ko/api/ExCodegen.md#excodegenoptions)은 X11과 충돌하는 기본 사용자 클래스 이름에 `Form`을 붙입니다. UI만 다시 생성해도 클래스 이름을 유지하며 `int32 const value`로 구현한 핸들러를 중복 생성하지 않습니다. 이전 헤더가 다른 클래스를 선언하면 별도 폴더에 다시 생성한 뒤 사용자 코드를 옮겨주세요.

## 2026-12-29 · 공용 위젯과 그리기, 메시지 전달

- [ExDoc](ko/api/ClassHierarchy.md#libexux)은 현재 위젯 트리에서 ID를 찾습니다. `ExBasic::setId()`는 성공 여부를 반환하며 실패하면 이전 이름과 ID를 유지합니다. 자식 위젯을 만들지 못해도 이전 화면과 공유 리소스는 그대로 유지됩니다. [빌더](ko/app/extkbldr.md#description)의 `gen`을 다시 실행하면 XML 로더와 같은 순서로 속성과 최초 배치를 적용합니다.
- [리스트뷰](ko/api/ExListView.md)의 항목 이름과 위아래 버튼에 문서의 기본 글꼴을 적용합니다. [갤러리를 PNG로 저장](ko/app/extkbldr.md#카메라-선택과-배치-도구-확인)할 때도 글자가 표시됩니다. `ExListView`가 문서 리소스를 보관하므로 `libexux`와 리스트뷰를 사용하는 앱을 같은 헤더로 다시 빌드해주세요.
- [통합 설계](../devnote/22_Integrated_Design.md)에 따라 콘솔 앱은 `<excu2.h>`와 `libec2`를, GUI 앱은 `<extk2.h>`와 `libex2`를 사용합니다. [공용 위젯](../../libex2/exux/exux2.h)과 [빌더 런타임](../../libex2/exux/exbuilder.h)은 `libexux`가 제공합니다. 소스, 빌드 규칙과 시험은 [libex2/exux/](../../libex2/exux/)에 있습니다.
- [위젯 계층](ko/api/ClassHierarchy.md#libexux)은 `ExWidget` → `ExBasic` → `ExLabel` → `ExButton`입니다. `src`와 `fit`은 [ExLabel](ko/api/ExButton.md#setsrc)이 관리합니다. XML `<Image>`와 `<Label>`은 `ExLabel`을, `<Button>`은 `ExXmlButton`을 만듭니다. [빌더](ko/app/extkbldr.md#files)로 다시 생성한 뒤 사용자 핸들러의 첫 인자도 `ExBasic&`로 맞춰주세요.
- [ExEvCnt](ko/api/ExEvCnt.md)는 스레드 간 신호를 누적합니다. 위젯의 `Click`, `Change`, `Press`, `Release`는 [ExEvent](../../libex2/exux/excore.h)로 구분합니다. [모달 루프](ko/api/ExWatch.md#beginmodal)는 GUI 빌드에서만 제공합니다.
- [ExMsg](ko/api/ExMsg.md#exmsg)의 `u64`에 64비트 값 두 개를 담습니다. [ExMsgFifo](ko/api/ExMsgFifo.md#post)는 만료된 수신자의 공간을 회수합니다. [ExPostMessage](ko/api/Global.md#expostmessage)는 큐가 빌 때까지 깨우기 알림을 공유합니다.
- 공용 위젯은 [EXGL](ko/api/AppGl.md#exglctx)로 그립니다. [appdemo](ko/app/appdemo.md#exgl)에서 `CONF_CAIRO=y`를 선택하면 앱이 `appcommon/appgl.cpp`를 컴파일하고 Cairo를 링크합니다. [Draw 콜백](ko/api/ExCallback.md#exdrawfunc)에서는 위젯을 조작하지 않습니다.
- 공개 타입과 메모리 배치가 달라졌습니다. 라이브러리, 생성한 소스와 앱을 같은 헤더와 설정으로 다시 빌드해주세요.

## 2026-12-28 · 고정 저장소와 응답 검증

- [ExWatch](ko/api/ExWatch.md#init)는 소유자가 제공한 입출력 슬롯과 게시 큐를 사용할 수 있습니다. [게시 한도와 타이머 검사 간격](ko/api/ExWatch.md#post)을 따로 설정합니다. [ExTimer](ko/api/ExTimer.md#startus)는 마이크로초 단위의 상대 시간과 [절대 시각](ko/api/ExTimer.md#startat)을 지원합니다.
- [appcore](ko/app/appcore.md#미확인-요청과-응답-기한)와 [appdemo](ko/app/appdemo.md#connect-4)가 세션과 응답 기한을 같은 방식으로 검사합니다. [Windows 소켓](ko/api/ExSocket.md#connect)은 감시 항목을 바꾼 뒤 읽기와 쓰기를 다시 확인합니다.
- [ExWidget](ko/api/ExWidget.md#destroy)은 파괴와 수거에 객체 안의 링크를 사용합니다. [영역](ko/api/ExRegion.md#exregion), [픽셀](ko/api/ExImage.md#init), [캔버스](ko/api/ExCanvas.md#init), [글꼴 팩](ko/app/appdemo.md#exgl)에 소유자가 준비한 메모리를 사용할 수 있습니다.
- 기존 초기화 방식은 유지하지만 객체의 메모리 배치가 바뀌었습니다. 라이브러리와 앱을 같은 헤더와 설정으로 다시 빌드해야 합니다. [libec2 소스 SDK](../../libex2/SDK.md)에서 GUI 없이 코어를 빌드하고 시험하는 방법을 확인하면 됩니다.

## 2026-12-27 · Win32 메시지 처리와 두 데모의 실행 순서

- [ExMsgFifo](ko/api/ExMsgFifo.md#filter)와 `ExPeekMessage()`는 Windows에서 메시지를 꺼낼 때 호출자가 획득한 GUI 스레드의 `ExWatch` 잠금을 유지합니다. [ExDialog](ko/api/ExDialog.md)는 윈도우 프로시저가 다시 호출될 수 있는 입력 필터링을 마친 뒤 대화상자와 윈도우의 상태를 다시 확인합니다.
- [appdemo](ko/app/appdemo-01.md)와 [appdemo2](ko/app/appdemo2-01.md)는 `WatchApp::runApp()`에서 환경과 리소스를 준비합니다. `WatchGui::runGui()`에서 윈도우를 생성하고 파괴합니다. 메인 스레드는 GUI 스레드가 끝날 때까지 기다린 뒤 Main Watch에서 공용 리소스를 해제합니다.

## 2026-12-27 · 타이머 예약에 침입형 레드블랙 트리 사용

- [ExWatch](ko/api/ExWatch.md#gettick)는 [ExTimer](ko/api/ExTimer.md#start) 안의 링크로 레드블랙 트리를 구성합니다. 예약된 타이머가 n개일 때 가장 이른 만료 시각 조회는 O(1), 삽입과 삭제는 각각 최악의 경우 O(log n)입니다. 만료 시각이 같으면 예약한 순서대로 실행합니다.
- 공개 함수의 원형은 그대로이며 `ExTimer`와 `ExWatch`의 메모리 배치가 달라졌습니다. `libex2`, `libexux`와 앱을 같은 헤더와 설정으로 다시 빌드해주세요. [개발 노트 18편](../devnote/18_ExTimer_Intrusive_Red_Black_Tree.md)에서 구현과 측정 결과를 확인하면 됩니다.

## 2026-12-26 · 워치별 모달 제어

- `ExBeginModal`, `ExRunModal`, `ExEndModal`, `ExCancelModal` 전역 함수를 제거했습니다. 모달 루프를 등록하려면 [ExWatch](ko/api/ExWatch.md#beginmodal)의 `beginModal()`을 호출합니다. 실행·종료·취소에는 같은 `ExWatch`의 `runModal()`, `endModal()`, `cancelModal()`을 사용합니다.
- `ExModalBlock`과 `ExModalUnblock`, `ExWatch::modalBlock`과 `ExWatch::modalUnblock`을 제거했습니다. 콜백에는 핸들을 복사해서 전달합니다. 응답은 `ExModalResult`의 `end`와 `value`로 확인합니다.
- [ExDialog::exec](ko/api/ExDialog.md#exec)는 첫 인자로 모달 루프를 실행할 워치를 받습니다. 현재 `appdemo2`에서는 `exec(gWatchGui, &btn_ok)`로 호출합니다. 라이브러리와 앱을 모두 같은 헤더로 다시 빌드해주세요.

## 2026-12-24 · ExLink 이름 변경과 스트림·소켓 API

- `ExConnection`을 [ExLink](ko/api/ExLink.md)로 바꿨습니다. `ExWidget::connect()`는 [link()](ko/api/ExWidget.md#link), `connected()`와 `disconnect()`는 [linked()](ko/api/ExLink.md#linked)와 [unlink()](ko/api/ExLink.md#unlink), `ExButton::connectGroup()`은 [linkGroup()](ko/api/ExButton.md#linkgroup)이 되었습니다.
- 연결과 수명 관리 파일은 [exlink.h](../../libex2/excu/exlink.h)와 [exlink.cpp](../../libex2/excu/exlink.cpp)입니다. 개별 헤더를 직접 포함하는 코드는 `#include <exlink.h>`로 변경해주세요. `ExLifetime`과 `ExWeakLifetime`은 [ExLife](ko/api/ExLife.md)와 [ExWeakLife](ko/api/ExWeakLife.md)로 줄였습니다.
- `ExWatch`에 등록하는 디스크립터 타입 `ExOsFd`를 `ExIoFd`로 바꾸고, 열리지 않은 값을 나타내는 `ExIoFdNone`을 추가했습니다.
- [ExStream](ko/api/ExStream.md)과 [ExSerial](ko/api/ExSerial.md)로 파이프와 직렬 포트를, [ExSocket](ko/api/ExSocket.md), [ExServer](ko/api/ExServer.md), [ExDatagram](ko/api/ExDatagram.md)으로 TCP·UDP·로컬 소켓을 워치의 스레드에서 non-blocking으로 처리합니다. 이벤트는 [ExIoHandle::link()](ko/api/ExIoHandle.md#link)로 연결한 수신자 하나에 전달됩니다.
- `ExSerial`, `ExSocket`, `ExDatagram`은 모두 `ExStream`을 상속하므로 `ExStream*`을 받는 수신자 하나로 처리할 수 있습니다. `ExDatagram`은 [setPeer()](ko/api/ExDatagram.md#setpeer)로 정한 상대에게 `write()`마다 데이터그램 하나를 보냅니다. `ExSerial`은 [exserial.h](../../libex2/excu/exserial.h)에 선언되어 있습니다.
- 스트림 입력은 64 KiB 고정 원형 버퍼(`tmemfifo`)에 보관합니다. [linkFramer()](ko/api/ExStream.md#linkframer)로 연결한 콜백이 패킷 길이를 계산하면 패킷마다 `Readable`을 전달합니다. `ExDatagram`은 데이터그램마다 바로 패킷을 나누며, framer가 없으면 입력을 버립니다. `ExIoEvent`에 `size`가 추가되었습니다.
- Windows에서도 스트림과 소켓이 동작합니다. 파일, 파이프, 직렬 포트는 overlapped I/O로, 소켓은 `WSAEventSelect()`로 워치에 등록하며 이벤트는 Linux와 같습니다. 핸들의 방식은 [getModel()](ko/api/ExIoHandle.md#getmodel)로 확인합니다. MinGW 빌드는 `ws2_32`를 링크합니다. 이 변경 당시에는 Windows에서 빌드와 실행을 확인하지 못했습니다.
- 워치가 호출하는 입출력 프로시저를 파생 클래스가 [setIoProc()](ko/api/ExIoHandle.md#파생-핸들)으로 바꿀 수 있습니다. `ExStream`의 기본 프로시저 `onIo()`는 `onReady()`와 `onOverlapped()`로 버퍼링하며, `ExServer`는 `onAccept()`를 사용합니다. 가상 함수 `onIo()` 재정의는 더 이상 사용하지 않습니다.
- [setWaitTimeout()](ko/api/ExIoHandle.md#setwaittimeout)으로 지정한 시간 동안 핸들에서 데이터 전송이 없으면 대기 프로시저가 `ExIoEvent::Timeout`을 전달합니다. 실제로 데이터를 읽거나 쓸 때만 마감 시각을 갱신합니다. 타이머가 마감 전에 깨어나면 남은 시간만큼 다시 예약합니다. `setWaitProc()`으로 대기 프로시저를 바꿀 수 있습니다.
- 단일 리스너용 [ExGate](ko/api/ExGate.md)를 [exlink.h](../../libex2/excu/exlink.h)에 추가했습니다. 연결을 유지한 채 [block()](ko/api/ExGate.md#block)으로 호출을 막고 `unblock()`으로 재개합니다. [ExGateOf](ko/api/ExGate.md#exgateof)는 컴파일할 때 콜백 타입을 검사하며 수명에 묶은 람다, 이동만 가능한 람다와 일반 함수를 받습니다. `true`를 `Ex_Remove`로 해석하지 않도록 `bool`을 반환하는 람다는 컴파일 단계에서 거부합니다. `ExLife`는 [ExWeakLife](ko/api/ExWeakLife.md#exweaklife)로 암시적으로 변환되므로 토큰을 받는 곳에 `ExLife`를 바로 넘길 수 있습니다. `ExIoHandle`의 수신자와 `ExStream`의 프레이머가 이 변환을 사용합니다. `ExSocket`에는 연결된 소켓을 넘겨받는 [adopt()](ko/api/ExSocket.md#adopt)를 추가했습니다.
- [ExHost](ko/api/ExHost.md#입력-게이트)의 `onKey`, `onButton`, `onPointerDown`, `onCloseRequest`, `onFrame`, `onResize`는 `std::function`에서 `ExGateOf` 게이트로 바뀌었습니다. `host.onKey = ...` 대신 `host.onKey.link(view.lifetime(), [&view](ExHost*, ExHostKey* e) { ... })`처럼 수신자의 수명에 묶어 연결하며, 수신자가 소멸하면 연결이 자동으로 끊깁니다. 반환값은 인자 구조체의 출력 필드(`ExHostKey::consumed`, `ExHostClose::allow`)로 전달합니다. `onButton`의 반환값은 쓰이지 않아 없앴습니다. 이전에 생성한 프로젝트의 `_main.cpp`는 `host.onResize` 줄을 새 형식으로 바꿔야 합니다. `ExHost`와 `ExProjectView`에는 `lifetime()`이 추가되었습니다.
- [ExTimer](ko/api/ExTimer.md)는 콜백과 수신자 수명 연결을 내부의 `ExGate`로 관리합니다. 동작은 같으며, 콜백이 `Ex_Remove`를 반환하면 반복만 멈추고 연결은 남습니다. 파생 클래스에서 보이던 protected 멤버 `callback`은 없어졌고, 당시 x86-64용 객체 크기는 136 B에서 152 B로 늘었습니다.
- 스트림이 데이터를 버리면 [`ExIoEvent::Dropped`](ko/api/ExIoHandle.md#exioevent)로 알립니다. `size`는 버린 바이트 수, `error`는 이유입니다. 완성될 수 없는 패킷은 `EMSGSIZE`, 데이터그램에서 framer가 나누지 못한 나머지는 `EBADMSG`, framer가 없는 데이터그램 스트림은 `ENOMSG`, 큐에 있다가 거부된 데이터그램은 OS의 오류입니다. 전에는 `getError()`에만 남았습니다.
- framer 안에서 `read()`, `readAll()`, `skip()`은 `EBUSY`로 거부되고, `close()`는 framer가 반환한 뒤에 적용됩니다. 입력은 [peek()](ko/api/ExStream.md#peek)으로만 확인해주세요.
- 이름 있는 FIFO로 프로세스를 잇는 [ExIoFifo](ko/api/ExIoFifo.md)를 추가했습니다. Linux는 POSIX FIFO, Windows는 명명된 파이프를 사용하며, 파생 스트림을 작성할 때 참고할 수 있습니다.
- Windows의 중첩 입출력(overlapped I/O)에서 읽기와 쓰기의 진행 상태를 관리하는 코드를 [ExIoOverlap](ko/api/ExIoOverlap.md) 엔진([exoverlap.h](../../libex2/excu/exoverlap.h))으로 분리했습니다. OS 호출은 교체 가능한 `Port`가 맡으므로 Linux에서도 모의 포트로 시험할 수 있습니다. `ExStream` 외부의 읽기나 쓰기 호출이 이미 끝난 다른 작업의 결과를 가져가면 다음 작업을 시작할 때 이벤트를 다시 설정합니다. 이전에는 이때 워치가 깨어나지 않아 입력이나 다음 출력이 늦어질 수 있었습니다. 취소는 스트림 자체의 두 작업에만 적용됩니다.
- `tmemfifo`는 원소 타입이 trivially copyable인지 모든 빌드에서 컴파일할 때 검사합니다. 전에는 디버그 빌드에서만 standard layout을 검사했습니다. `at()`은 범위를 디버그 빌드에서 검사합니다.
- 클래스와 함수 이름이 바뀌었으므로 라이브러리와 앱을 함께 다시 빌드해주세요. Visual Studio 프로젝트에도 새 파일을 추가했습니다.

## 2026-12-20 · 한영 레퍼런스와 실습 예제 갱신

- [글자 배치](ko/api/ExTextLayout.md#shape)에 플랫폼별 기본값과 고정 폭 배치 규칙을 정리했습니다. [한글 자모와 NFC 예제](ko/api/ExTextLayout.md#한글-자모와-nfc-확인하기)는 원문의 UTF-8 바이트 경계와 정규화 결과를 검사합니다.
- [앱 설명서](ko/app/README.md)와 [EXTK.API 실습](../extk.api/intro/README.md)에 빌드 경로, 포커스 이동, 입력 녹화와 화면 갱신 동작을 반영했습니다.

## 2026-12-20 · apptetris Windows 프로젝트

- [Visual Studio 2022와 2026 솔루션](ko/app/apptetris.md#windows에서-빌드하고-실행하기)에 `apptetris` 프로젝트를 추가했습니다. x64 Debug와 Release에서 게임 윈도우를 열거나 `--snapshot`으로 초기 화면을 PNG로 저장할 수 있습니다.

## 2026-12-20 · Visual Studio의 ICU 설정

- Visual Studio 2022와 2026에서는 Windows 10 버전 1903 이상의 내장 ICU를 기본으로 사용합니다. [외부 ICU 설정](../../appdemo2/README.md#windows에서-빌드하기)으로 x64용 ICU 설치 경로와 라이브러리를 지정할 수 있습니다.

## 2026-12-20 · 이벤트 처리와 저장 충돌 방지

- Linux에서 파일 디스크립터를 삭제하거나 다시 등록하면 이전에 대기하던 이벤트를 그 디스크립터에 전달하지 않도록 수정했습니다. Windows에서는 [ExEvCnt](ko/api/ExEvCnt.md)의 카운터와 신호를 함께 갱신합니다. 객체 크기가 달라져 Windows용 라이브러리와 앱을 함께 다시 빌드해야 합니다.
- [빌더](ko/app/extkbldr.md)는 외부에서 변경하거나 삭제한 단독 화면 XML의 저장을 중단합니다. 프로젝트 저장 시 끊어진 링크와 대상이 겹치는 경로도 확인합니다. [회귀 시험](../../libex2/exux/CHANGELOG.md)에서 세부 항목을 확인하면 됩니다.

## 2026-12-20 · X11 윈도우 이벤트와 Cairo 래퍼

- [appdemo](ko/app/appdemo.md)는 [onXeventSample()](ko/api/Global.md#onxeventsample)에서 윈도우별로 키, 확정 문자, 버튼, 휠과 윈도우 상태 변경을 전달합니다. [설계서](../../appdemo/SDD.md)에서 Xlib 대기열과 화면 갱신 순서를 확인하면 됩니다.
- [AppGl](ko/api/AppGl.md)에 표면, 장치, 패턴, 글리프, PNG 스트림과 FreeType 관련 래퍼를 보완했습니다. [Cairo 시험](../../libex2/exux/tests/cairo.cpp)과 [X11 시험](../../libex2/exux/tests/x11/events.cpp)을 추가했습니다. 구조체 배치 변경을 반영하려면 코어와 앱을 함께 다시 빌드해주세요.

## 2026-12-20 · Linux와 Windows의 한글 입력과 표시

- [문자 변환](ko/api/ExIconv.md)과 [윈도우 제목](ko/api/ExWindow.md#settitle)을 코어에서 처리합니다. 잘못된 UTF-8과 XML 문자를 읽을 때 오류를 반환하고 한글 경로의 글꼴과 이미지, XML을 지원합니다.
- [공용 입력기](ko/api/ExTextInput.md)는 XIM과 Windows IME에서 조합 중인 문자와 입력 확정, 취소를 구분합니다. [두벌식과 천지인 입력기](ko/api/ExHangulInput.md)를 툴킷으로 옮겼습니다. [appdemo2](ko/app/appdemo2.md#description)에서 `gkrry`는 ‘학교’, `gkRy`는 ‘하꾜’가 됩니다.
- [한 줄 필드](ko/api/ExTextField.md)와 [빌더](ko/app/extkbldr.md#텍스트-파일-열기와-검색)는 [ICU로 글자 경계를 구합니다](ko/api/ExTextLayout.md#exgraphemeboundaries). 분해형과 완성형 한글을 같은 글자로 검색하고 이동·삭제하며 원본의 UTF-8 표현을 보존합니다.
- Windows용 앱과 빌더는 [공통 Make 규칙](../../mkcore/extk-win32.mk)을 사용합니다. [시험 항목](../../libex2/exux/CHANGELOG.md)과 [장치별 점검 방법](../../libex2/exux/workmemo.md#한글-입력과-표시)을 정리했습니다.

## 2026-12-20 · ExTk 아이콘과 글자 크기

- [빌더](ko/app/extkbldr.md#description)의 메뉴와 윈도우에 ExTk 아이콘을 적용하고 한글 제목이 깨지는 X11 윈도우의 문자 인코딩을 수정했습니다.
- [글자 크기 단축키](ko/app/extkbldr.md#controls)로 설계 도구와 소스 본문의 크기를 각각 조절하고 `Ctrl+0`으로 기본값을 복원할 수 있습니다.

## 2026-12-20 · extkbldr 다크 스타일과 텍스트 편집기

- [왼쪽 도구 모음](ko/app/extkbldr.md#description)에서 파일 탐색기, 폴더 검색, 위젯 팔레트, 프로젝트 설정과 미리보기를 선택할 수 있습니다. 같은 아이콘을 다시 누르면 옆의 뷰가 접힙니다.
- Linux에서 파일을 열고 저장하거나 리소스를 추가할 때 빌더 안에서 폴더와 파일을 선택합니다. [텍스트 편집기](ko/app/extkbldr.md#examples)는 UTF-8 파일에 줄 번호와 구문 강조를 표시합니다. 검색 결과를 선택하면 그 줄과 열로 이동합니다.
- [저장과 검증](../../libex2/exux/workmemo.md#편집기와-파일-저장)에서 설계 탭과 텍스트 탭의 동시 편집 방지와 파일 교체 방식을 확인하면 됩니다.

## 2026-12-20 · extkbldr 위젯 팔레트와 새 화면

- [편집기](ko/app/extkbldr.md)에서 `ListView`, `Surface`, `Dialog`를 포함한 19종을 배치할 수 있습니다. `+ Screen`은 새 화면을 만들고, 윈도우가 낮을 때는 화살표와 휠로 팔레트 페이지를 바꿀 수 있습니다.
- [갤러리](../../extkbldr/ui/widgets.xml)에서 루트까지 [위젯 20종](../../extkbldr/WIDGETS.md)을 확인하면 됩니다. [툴킷 계층도](ko/api/ClassHierarchy.md#libexux)와 [C++ 예제](../../libex2/exux/README.md#팔레트와-c-위젯-연결)에 XML 위젯과 공용 위젯의 관계를 정리했습니다.

## 2026-12-20 · 코어와 툴킷 클래스 계층도

- [코어 계층도](ko/api/ClassHierarchy.md#libex2)와 [툴킷 계층도](ko/api/ClassHierarchy.md#libexux)를 [영문판](en/api/ClassHierarchy.md)과 함께 추가했습니다. [C++17 예제](ko/api/ClassHierarchy.md#examples)에서 같은 패널에 놓인 `ExButton`과 `ExXmlButton`의 기반 클래스를 비교할 수 있습니다.
- [개발 노트](../devnote/README.md)에 현재 API와 전용 캔버스의 갱신 과정, 성능 측정 예제와 회귀 검증 절차를 정리했습니다.

## 2026-12-20 · 연결과 수명 관리 파일명 변경

- 연결과 수명 관리 파일의 이름을 `exbind.h`와 `exbind.cpp`로 바꿨습니다. 당시에는 개별 헤더를 직접 포함하는 코드를 `#include <exbind.h>`로 바꿔야 했습니다. `<extk2.h>`를 사용하는 코드와 `ExConnection`, `ExLifetime`, `ExWeakLifetime`의 공개 API는 그대로 유지했습니다.

## 2026-12-20 · ExWindow 전체 화면 표시

- [ExWindow::showFullScreen()](ko/api/ExWindow.md#showfullscreen)으로 윈도우를 처음부터 전체 화면으로 표시하거나 기존 윈도우를 전환할 수 있습니다. 숨긴 윈도우도 같은 핸들로 다시 표시하며, 반복 호출해도 전체 화면을 유지합니다.
- Windows에서는 모니터 전체 영역을, X11에서는 루트 윈도우 크기를 기준으로 사용합니다. fb0에서는 `ExApp::smSize`에 지정한 논리 크기를 사용하며, 설정하지 않으면 기존 논리 해상도를 유지합니다.
- [ExWindow::isFullScreen()](ko/api/ExWindow.md#isfullscreen)은 `ExWindow`에 기록된 요청 상태를 반환합니다. X11에서는 윈도우 관리자가 크기 변경을 비동기로 처리할 수 있습니다. `ExWindow`의 내부 상태가 추가되었으므로 라이브러리와 앱을 같은 헤더로 다시 빌드해주세요.

## 2026-12-20 · 버튼과 버튼 그룹을 libexux에서 제공

- [ExButton](ko/api/ExButton.md)을 [exbutton.h](../../libex2/exux/exbutton.h)와 [exbutton.cpp](../../libex2/exux/exbutton.cpp)로 옮겼습니다. 버튼을 사용하는 앱은 [exux2.h](../../libex2/exux/exux2.h)를 포함하고 라이브러리와 앱을 함께 다시 빌드해주세요. 정적 링크 순서는 `libexux`, `libex2`입니다.
- [ExButtonGroup::addButton()](ko/api/ExButtonGroup.md#addbutton)은 `ExButton*`을 받습니다. [ExButton::connectGroup()](ko/api/ExButton.md#linkgroup)은 버튼 하나에 한 그룹만 연결하는 기존 동작을 유지합니다.
- [리스너 연결 예제](ko/api/ExLink.md#examples)와 [포커스 이동 예제](ko/api/ExFocusScope.md#examples)는 `ExWidget`을 사용합니다. 두 예제 모두 [extk2.h](../../libex2/extk/extk2.h)와 `libex2`만으로 사용할 수 있습니다.

## 2026-12-20 · libex2 코어 API와 소스 위치 통일

- [포커스 이동](ko/api/ExFocusScope.md), [화면 좌표 변환](ko/api/ExScreenTransform.md), [리스너 연결](ko/api/ExLink.md)과 [수명 관리](ko/api/ExLife.md)를 `libex2/`로 옮겼습니다. 구현 파일과 헤더에는 `ex`, 공개 클래스에는 `Ex` 접두어를 사용합니다.
- [ExWidget::connect()](ko/api/ExWidget.md#link)는 `ExConnection`을 반환합니다. 일반 수신자는 `ExLifetime`을 소유하고 [ExWeakLifetime](ko/api/ExWeakLife.md) 토큰을 리스너, 타이머, 메시지에 전달합니다.
- 당시 코어로 옮긴 버튼에 [connectGroup()](ko/api/ExButton.md#linkgroup)을 추가해 버튼이 그룹 구현에 직접 의존하지 않도록 했습니다. 앱에서 버튼을 그룹에 등록할 때는 기존 [ExButtonGroup::addButton()](ko/api/ExButtonGroup.md#addbutton)을 사용해주세요.
- 기본 위젯만 사용하는 앱은 [extk2.h](../../libex2/extk/extk2.h)와 `libex2`로 빌드할 수 있습니다. [ExButtonGroup](ko/api/ExButtonGroup.md)과 [ExDialog](ko/api/ExDialog.md) 등 확장 기능은 `libexux`에서 제공합니다. 클래스 이름과 함수 원형이 변경되었으므로 라이브러리와 앱을 함께 다시 빌드해주세요.

## 2026-12-20 · appdemo2 애니메이션과 Windows 지원

- [로봇 애니메이션](../../appdemo2/src/view/wgtpages.cpp)은 [ExSurface](ko/api/ExSurface.md)로 다음 프레임을 준비합니다. 작업자는 자세와 색상 사본만 사용합니다. GUI는 준비된 프레임을 표시하고 늦어진 프레임은 직접 그립니다.
- [Windows용 빌드](../../appdemo2/win32.mk)와 [회귀 테스트](../../libex2/exux/tests/appdemo2/win32.cpp)를 추가했습니다. 윈도우의 초기 클라이언트 크기, 크기 변경, 마우스 캡처 취소, 휠 좌표, 명명된 파이프 재연결과 한글 파일명을 확인합니다.
- [윈도우 생성](ko/api/ExWindow.md#showwindow) 시 최초 표시와 이전 표시 상태를 구분합니다. Windows에서도 [내부 메시지](ko/api/Global.md#expostmessage)의 좌표와 입력 취소 플래그를 보존하며, 네이티브 입력은 유니코드로 처리합니다.
- [appdemo2](ko/app/appdemo2.md)는 Windows에서 GDI로 갱신 영역을 출력합니다. 설정 파일을 잠그고 교체하며 녹화 파일과 PNG를 새로 만들 때 기존 파일을 보호합니다.
- 리스트뷰 용어와 실습 안내 순서를 통일하고 [그림, 게시글과 색인 관리 기준](web/README.md)을 정리했습니다.

## 2026-12-20 · C++ 선언과 라이선스 통일

- 라이브러리와 앱의 C/C++ 소스·헤더에 [공통 저작권 및 라이선스 문구](../../libex2/extk/exwidget.h)를 적용했습니다. 기존 외부 저작권 고지는 유지했습니다.
- [위젯 트리](../../libex2/extk/exwidget.h)와 [툴킷 위젯](../../libex2/exux/exbasic.h)에서 읽기 전용 객체로 자식과 형제, ID에 해당하는 위젯, 선택된 라디오 버튼을 조회할 수 있습니다.
- 좌표 계산과 상태 조회의 예외 사양을 정리했습니다. 콤보 상자와 팝업은 생성 중 리스너 등록에 실패하면 예외를 호출자에게 전달합니다. [검증 코드](../../libex2/exux/tests/test.cpp)에서 읽기 전용 반환형과 예외 사양을 확인합니다.
- [API 색인](ko/api/README.md)에 연결된 한영 함수 원형에 `const`, `noexcept`, `override`를 반영했습니다. 변경된 C++ 멤버 함수를 사용하는 앱과 라이브러리는 같은 헤더로 다시 빌드해주세요.

## 2026-12-20 · 렌더링과 프레임 전달

- [ExRender](ko/api/ExRender.md)는 형제 순서나 배치가 바뀌면 앞쪽부터 가림을 다시 계산합니다. 전용 캔버스에서 그릴 영역과 부모에 복사할 영역을 분리했습니다. 기존 `render4MT()` 진입점도 같은 GUI 스레드 경로를 사용합니다.
- [ExSurface](ko/api/ExSurface.md)를 추가했습니다. GUI는 작업 스레드가 완성한 프레임 중 가장 최근 프레임을 표시합니다. [EGL·GLES 합성 시험](../../libex2/exux/tests/gles/composite.cpp)은 별도 대상으로 빌드합니다.
- [appdemo2](ko/app/appdemo2.md)에서 제목 표시줄과 패널의 불투명한 부분을 렌더러에 등록했습니다. `dp msg`와 `dp cbtrk`로 메시지와 콜백을 추적할 수 있습니다. 위젯 경로는 최대 255바이트까지 전달하며, 설치할 때 글꼴과 예제 이미지를 함께 복사합니다.
- [빌드 설정](../../mkcore/config.mk)에서 직접 빌드와 하위 Make 호출의 의존성 경로를 통일했습니다. `ExCanvas`에 멤버를 추가했으므로 라이브러리와 이를 사용하는 앱을 함께 다시 빌드해주세요.

## 2026-12-20 · API와 앱 예제 보강

- [API 레퍼런스](ko/api/README.md#examples)의 한영 23개 항목에 동작을 설명하는 도식과 예제의 예상 결과를 추가했습니다. [버튼 배치 예제](examples/buttons.cpp)는 두 크기의 PNG를 저장합니다. [기본 API 예제 7개](ko/api/README.md#독립-예제-실행)는 문서에서 추출해 바로 빌드할 수 있습니다.
- [앱 설명서](ko/app/README.md)에 패널 표시, 리스트뷰 선택 전후, 고정 시드로 시작한 게임, 빌더의 콜백과 온도 설정 화면을 추가하고 재현 절차를 기록했습니다.

## 2026-12-20 · 링크 방식에 따른 실행 파일 이름

- `libex2`를 정적으로 링크하는 앱과 도구의 실행 파일에 `_a`를 붙였습니다. 공유 링크에는 별도 접미사를 붙이지 않습니다. 라이브러리 파일명은 그대로 유지합니다.
- [appdemo2](../../appdemo2/Makefile)는 MX8에서 기본 빌드로 `appdemo2_fb0_a64_a.bin`을 만들고, `LINK_LIBEX2_AR=n`으로 빌드하면 `appdemo2_fb0_a64.bin`을 만듭니다. 두 방식은 같은 오브젝트를 사용합니다.

## 2026-12-20 · MX8 교차 빌드

- 교차 빌드 기준을 i.MX8(AArch64, `CONF_SDK=MX8`)로 정했습니다. 호스트 빌드는 기존처럼 SDK를 지정하지 않습니다.

## 2026-12-19 · 디버그와 릴리스 빌드 경로 분리

- [config.mk](../../mkcore/config.mk)에서 기본 빌드는 `out/dbg/`, `make release`와 `RELEASE_BUILD=y` 빌드는 `out/rel/`을 사용합니다.
- 릴리스 전용 접미사를 없애 두 구성에서 오브젝트 디렉터리, 실행 파일, 라이브러리 이름을 통일했습니다. 예를 들어 X11 x64 빌드는 각각 `out/dbg/libexux_x11_x64.a`와 `out/rel/libexux_x11_x64.a`를 만듭니다.
- [빌더가 생성하는 Makefile](../../extkbldr/src/projectgen.cpp)과 실행·배포 스크립트가 구성에 맞는 디렉터리를 찾도록 변경했습니다. `OUTDIR`을 지정하면 그 경로를 우선합니다.

## 2026-12-19 · 최초 설계

`libexux` 개발을 시작했습니다.
[초기 버전](../../libex2/exux/exbuilder.h)은 `EXLIBVER 0x20261219`입니다.

| 구성 | 제공 기능 | 공개 헤더 |
| --- | --- | --- |
| [libex2](../../libex2/) | 기본 위젯, 윈도우, 이벤트, 타이머, 포커스와 화면 좌표 변환 | [extk2.h](../../libex2/extk/extk2.h) |
| [libexux](../../libex2/exux/README.md) | 버튼과 버튼 그룹, 레이아웃, 리스트뷰, 대화상자, 텍스트 입력, [HanShape 글자 배치](ko/api/ExTextLayout.md#shape)와 리소스 관리 | [exux2.h](../../libex2/exux/exux2.h) |
| `libexux` 빌더 런타임 | XML 화면과 프로젝트 로드, C++ 코드 생성, 윈도우 관리와 PNG 출력 | [exbuilder.h](../../libex2/exux/exbuilder.h) |

`libexux`는 `libex2`에 의존합니다.
Linux의 `extk-1.2/`에서 `make libexux`를 실행하면 두 라이브러리를 빌드합니다.
정적 링크 순서는 `libexux`, `libex2`, 시스템 라이브러리입니다.
공유 링크를 사용하는 앱에는 같은 화면 구성과 아키텍처의 두 공유 라이브러리를 함께 배포합니다.

개발을 시작할 때 [extkbldr](ko/app/extkbldr.md)는 표준 위젯 17종으로 화면 편집, 미리보기와 코드 생성을 지원했습니다.
[appdemo](ko/app/appdemo.md)는 기본 위젯과 이벤트 처리, [appdemo2](ko/app/appdemo2.md)는 리스트뷰와 설정 대화상자,
[apptetris](ko/app/apptetris.md)는 윈도우 크기 변경과 타이머를 사용하는 예제입니다.

[빌드와 검증](../../libex2/exux/README.md#빌드와-검증) · [항목별 회귀 테스트](../../libex2/exux/CHANGELOG.md#회귀-테스트)
