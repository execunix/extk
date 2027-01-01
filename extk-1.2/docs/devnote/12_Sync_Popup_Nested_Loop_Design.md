# 모달 대화상자의 중첩 루프 보강과 완료 처리

[English](en/12_Sync_Popup_Nested_Loop_Design.md)

[개발 노트 목록](README.md) · [11. 윈도우 메시지 처리를 위한 스레드 설계](11_Window_Message_Thread_Design.md) · [13. 비동기 팝업의 완료 조건을 콜백 하나에서 처리하기](13_Async_Popup_Completion.md) · [ExWatch 모달 API](../refdoc/ko/api/ExWatch.md#beginmodal) · [ExDialog API](../refdoc/ko/api/ExDialog.md#open) · [22편 · 통합 설계](22_Integrated_Design.md)

2026-12-24 · `534132c` 기준의 설계 검토와 시험 기록입니다.

> **2026-12-26 적용 결과** · 현재 [ExWatch](../refdoc/ko/api/ExWatch.md#beginmodal)는 호출자의 스택에 둔 `ExModalCtrl`을 `beginModal()`로 연결합니다. `endModal()`과 `cancelModal()`은 핸들로 첫 응답을 기록합니다. `runModal()`은 안쪽부터 복귀하며 자기 제어 객체를 분리합니다. 기본 한도는 메인 루프를 포함해 8단계입니다. 아래 32단계 시험은 변경 전 구성에서 측정했습니다.
>
> 모달 전역 함수와 제어 객체 포인터로 응답하던 호환 메서드는 제거했습니다. 응답자는 등록한 워치의 `endModal(handle, value)` 또는 `cancelModal(handle)`을 호출합니다. 콜백에서 제어 객체의 주소를 보관하지 않습니다. 종료 사유와 응답 값은 `ExModalResult`에서 읽습니다.
>
> [ExDialog::exec(watch, initialFocus)](../refdoc/ko/api/ExDialog.md#exec)는 `exWatchDisp`를 확인한 뒤 동기 세션과 함께 응답에 쓸 워치 참조와 핸들을 스택에 둡니다. appdemo2에서는 `exec(gWatchGui, &btn_ok)`처럼 호출합니다. 다른 워치를 전달하면 표시 전에 `false`를 반환합니다. 비동기 세션은 스레드별 고정 슬롯 8개로 관리합니다. 작은 완료 함수는 `openInline()`으로 등록합니다. 아래 비교와 예제는 검토 당시의 구현을 기준으로 합니다. 당시 Main Watch가 맡은 GUI 루프와 모달은 현재 [GUI Thread](11_Window_Message_Thread_Design.md#4-적용한-구조)에서 실행합니다. 소스 링크는 같은 역할을 맡는 현재 코드를 가리킵니다.

> **현재 API와의 차이** · 아래 검토안에서 ‘현재’는 시험 당시를 가리킵니다. 지금 사용할 수 있는 API와 중첩 한도는 위 적용 결과를 기준으로 확인해주세요.

[exmodal.h](../../libex2/extk/exmodal.h)와 [exmodal.cpp](../../libex2/extk/exmodal.cpp)에 GUI 모달 타입과 루프를 분리했습니다. `EX_CORE_ONLY`로 빌드하는 `libec2`에는 모달 상태가 없습니다. 중첩 호출 중 바깥 요청에 응답해도 바깥 호출이 복귀할 때까지 제어 객체는 스택에 남습니다.

`exWatchDisp`가 지정되면 [GUI 담당 워치](../../libex2/extk/exmodal.cpp#L80-L88)만 모달 루프에 진입합니다. 단일 스레드 GUI에서는 Main Watch, `ExApp::runGui()` 실행 중에는 GUI 스레드의 워치입니다. [워치 시험](../../appdemo/tests/watch_gui.cpp)은 보조 워치에서 `beginModal()`이 빈 핸들을 반환하고 `guiloop()`이 `WM_QUIT`를 소비하지 않는지 확인합니다. `exWatchDisp`가 없는 독립 실행 환경에서는 잠근 워치에 등록할 수 있습니다.

**현재 모달 루프의 등록과 복귀 순서**

1. [`ExDialog::exec()`](../../libex2/exux/exdialog.cpp#L302-L320)는 GUI 담당 워치인지 확인하고 대화상자를 표시하기 전에 핸들을 등록합니다. 첫 포커스 콜백이 바로 승인해도 등록된 요청에 응답할 수 있습니다. 표시 준비에 실패하면 지역 `ExModalCtrl`이 소멸하면서 등록을 해제합니다.
2. 다른 스레드에는 [`ExModalHandle`](../../libex2/extk/exmodal.h) 값을 복사해 전달합니다. [`finishModal()`](../../libex2/extk/exmodal.cpp#L132-L147)은 워치와 등록 번호가 일치하는 대기 중 요청의 첫 응답만 받습니다. 핸들은 워치의 수명을 연장하지 않으므로 응답자가 끝날 때까지 워치를 유지합니다.
3. [`runModal()`](../../libex2/extk/exmodal.cpp#L157-L201)은 게시 콜백에서 진입해도 같은 묶음에 남은 작업을 먼저 확인합니다. 실행 중인 맨 안쪽 루프의 응답이나 워치의 종료를 감지하면 다음 처리 단계로 넘어가지 않습니다. 복귀할 때 자신의 등록을 먼저 풀고 `ExApp::collect()`를 호출합니다.
4. [중첩 시험](../../libex2/exux/tests/dialog.cpp#L105-L213)에서는 동기 루프의 깊이와 비동기 세션의 빈자리를 따로 확인합니다. `open()`과 `openInline()`은 비동기 슬롯을 사용하며, 완료 함수가 같은 대화상자를 다시 열 수 있도록 호출 전에 슬롯을 돌려줍니다.

시험 코드와 패치, 실행 기록은 임시 디렉터리 `wip/main-watch/`에 두었다가 삭제했습니다. 본문의 시험 결과는 삭제 전에 기록한 값입니다.

---
## 1. 원인

검토 당시 EXTK의 동기 대화상자는 [`ExMainLoop()`](../../libex2/extk/exapp.cpp#L160-L164)가 쓰는 [`modalBlock()`](../../libex2/extk/exmodal.cpp#L11-L16)을 다시 호출했습니다. 타이머와 I/O는 계속 처리됐지만 안쪽 호출이 바깥 호출에서 아직 처리하지 않은 I/O를 덮어쓸 수 있었습니다. 비동기 대화상자를 여러 개 겹쳐 열고 중간 대화상자를 닫으면 맨 위 대화상자의 입력 상태가 풀릴 수도 있었습니다. 두 문제가 함께 생기면 **모달 결과가 확정된 시점과 호출자가 실제로 복귀하는 시점**도 어긋났습니다.

Windows의 이동·크기 조절 중에 Main Watch가 멈추는 문제와 스레드 구성은 [11. 윈도우 메시지 처리를 위한 스레드 설계](11_Window_Message_Thread_Design.md)에서 다룹니다.

---
## 2. 검토안

### 2.1. 검토 전제와 비교 기준

`libex2`는 기존 API와 문서화된 동작을 유지하고, 아직 배포 전인 `libexux`는 대화상자 API와 호출부를 함께 바꿀 수 있다는 전제로 검토했습니다. 비교 기준은 호출자의 복귀 시점과 결과 전달 순서, 중첩 중 입력과 객체 수명, 기존 앱의 수정 범위입니다. 실험 패치는 시험용 복사본에만 적용했습니다.

### 2.2. 동기식과 비동기식 모달의 장단점

**모달은 입력을 받을 대상을 정하고, 동기식과 비동기식은 호출자가 응답을 기다릴지 정합니다.** 두 방식 모두 GUI 스레드에서 동작합니다. [윈도우 필터](../../appdemo2/src/view/wndmain.cpp#L415-L514)는 [`ExDialog::active(window)`](../../libex2/exux/exdialog.cpp#L213-L217)로 입력 대상을 찾습니다. [`ExWatch::runModal()`](../refdoc/ko/api/ExWatch.md#beginmodal) 자체는 입력 범위를 제한하지 않습니다.

| 비교 기준 | 동기식 `ExDialog::exec()` | 비동기식 `ExDialog::open()` |
| --- | --- | --- |
| 실행 흐름 | 응답까지 호출자가 기다립니다. [중첩 루프](../../libex2/exux/exdialog.cpp#L302-L320)는 [`ExModalCtrl`](../../libex2/extk/exmodal.h#L35-L52)이나 Main Watch에 종료 표시가 생길 때까지 [메시지·타이머·화면 갱신·I/O를 처리](../../libex2/extk/exmodal.cpp#L157-L201)합니다. | [세션을 등록](../../libex2/exux/exdialog.cpp#L230-L300)하고 호출자에게 제어를 돌려줍니다. 응답 후 작업은 완료 함수나 메시지 처리부가 맡습니다. |
| 반환값 | [현행 `true`](../refdoc/ko/api/ExDialog.md#exec)는 승인 후 대화상자가 살아 있다는 뜻입니다. `false`만으로 거절·취소·시작 실패를 구분하기 어렵습니다. | [현행 `true`](../refdoc/ko/api/ExDialog.md#open)는 열기 성공을 뜻합니다. 승인 여부는 등록한 완료 함수로 받습니다. 열기 실패 시 완료 함수는 호출되지 않습니다. |
| 가독성과 상태 관리 | 입력 → 승인 → 저장 → 실패 시 복구를 한 함수에 쓰고 지역 변수에 편집본을 둘 수 있습니다. | 대기 없이 호출부의 작업을 마칠 수 있습니다. 단계가 이어지면 코드가 흩어지기 쉽고, 편집본과 요청을 응답이 올 때까지 보관해야 합니다. |
| 재진입과 수명 | 기다리는 동안 다른 콜백이 같은 데이터를 바꾸거나 위젯을 파괴할 수 있습니다. 중첩이 깊어지면 호출 스택과 미처리 I/O 관리 부담이 늘어납니다. | 중첩 대기를 피할 수 있습니다. 첫 포커스 처리 중에 응답하면 `open()`이 반환되기 전에 [완료 함수](../../libex2/exux/exdialog.cpp#L138-L166)가 실행될 수 있습니다. 완료 함수가 다음 작업을 직접 호출하면 재귀가 생길 수 있습니다. |
| 취소와 종료 | 가장 안쪽 대기부터 해제합니다. 중간 대화상자를 취소해도 그 함수는 안쪽 대기가 모두 끝난 뒤에야 복귀합니다. | 중간 세션만 분리할 수 있습니다. 남은 대화상자의 입력을 보존하고, 닫았다 다시 연 세션에 이전 응답이 전달되지 않도록 해야 합니다. |

두 방식의 [종료 확인 예제](#271-방안별-예제)와 [32단계 호출 깊이 시험](#26-exmodalblock과-exmodalunblock의-호출-깊이)을 함께 보면 호출자의 복귀 시점과 완료 함수의 중첩을 구분할 수 있습니다. 검토 당시 단일 스레드 구성에서는 두 방식 모두 긴 콜백이나 Windows의 기본 이동·크기 조절 처리 때문에 Main Watch가 늦어질 수 있습니다([11번 글](11_Window_Message_Thread_Design.md#1-원인)).

### 2.3. 모달 루프 구현 방식

| 방식 | 이벤트 처리와 결과 전달 | 사례 |
| --- | --- | --- |
| 중첩 루프 | 열기 함수가 이벤트를 처리하며 기다리다가 결과를 반환합니다. | EXTK `exec()`, Win32 `DialogBox()`·`MessageBox()`·`IFileDialog::Show()` |
| 세션과 반복 분리 | 호출자가 세션을 시작하고 대기 중인 이벤트를 처리할 때마다 다른 작업을 끼워 넣습니다. | Cocoa `beginModalSessionForWindow:`·`runModalSession:` |
| 완료 통지 | 호출자가 기다리지 않고 결과를 콜백·메시지·시그널로 받습니다. | EXTK `open()`, Qt `open()`, GTK 4의 `GtkAlertDialog`, Cocoa 시트, 웹 `<dialog>`, Android `Dialog` |
| 상태 기반 | 메인 루프에서 매번 모달 상태와 사용자 입력을 확인합니다. | Dear ImGui `BeginPopupModal()` |

Win32에서 `CreateDialog()`로 만든 비모달 대화상자도 소유자에게 사용자 메시지로 결과를 보낼 수 있습니다. [Qt][qtdialog]와 [GTK 4][gtk4Migration]는 중첩 루프에서 발생할 수 있는 재진입 문제를 줄이기 위해 비동기 응답 방식을 안내합니다.

### 2.4. 모달 방식별 사용 사례

| 사용 사례 | 검토 당시 구현 | 선택 근거와 전환 시 주의점 |
| --- | --- | --- |
| 앱 정보와 모달 시연 | [두 팝업](../../appdemo2/src/view/wndmain.cpp#L601-L606) 모두 [`askModal() → exec()`](../../appdemo2/src/view/wgtpopup.cpp#L161-L180)를 사용합니다. | 앱 정보는 결과를 쓰지 않아 완료 함수 없이 `open()`으로 열 수 있습니다. 동기 시연은 호출자가 기다리는 동작 자체를 보여 주므로 `exec()`를 유지합니다. |
| 종료 확인 | [승인 직후 종료](../../appdemo2/src/view/wndmain.cpp#L607-L611)하는 동기식입니다. | 조건문 하나로 끝나는 현재 흐름이 읽기 쉽습니다. 호출자가 먼저 복귀해야 하면 승인했을 때만 [기존 `CMD_QUIT` 명령](../../appdemo2/src/view/wndmain.cpp#L566-L571)을 보내는 방법이 있습니다. |
| 목록 선택과 설정 저장 | [선택 인덱스](../../appdemo2/src/view/wgtlistpopup.cpp#L233-L251)를 반환하거나 [설정 편집본을 저장하고 실패 시 복원](../../appdemo2/src/view/wndmain.cpp#L709-L735)합니다. | 응답 다음 줄에서 결과를 사용하고 복구까지 한 함수에서 처리하므로 동기식이 단순합니다. |
| 사용자 목록 → 사용자 편집 | [편집기](../../appdemo2/src/view/wgtuseredit.cpp#L711-L748)에서 저장한 값은 [목록 편집본](../../appdemo2/src/view/wgtuserlistpopup.cpp#L188-L214)에 반영되고, [목록을 승인](../../appdemo2/src/view/wgtuserlistpopup.cpp#L391-L401)해야 [파일에 저장](../../appdemo2/src/view/wndmain.cpp#L681-L701)됩니다. | 사용자 목록 시험에서 `John`에 `a`를 붙여 편집기를 저장한 뒤 목록을 취소하면 파일에 `John`이 남고, 목록까지 저장하면 `Johna`가 남았습니다. 안쪽 편집을 비동기로 바꾸면 편집 결과가 반영될 때까지 삭제·저장을 보류해야 합니다. |
| XML 대화상자와 프로젝트 뷰 | 두 곳 모두 `open()`을 사용합니다. [XML 대화상자](../../libex2/exux/exxmldialog.cpp#L40-L45)는 승인 시 1, 그 외에는 0을 변경 이벤트에 담아 보냅니다. [프로젝트 뷰](../../libex2/exux/exprojectview.cpp#L254-L266)는 표시한 대화상자를 정리합니다. | 결과를 이벤트나 수명 관리 코드에 넘기는 곳이라 비동기가 잘 맞습니다. 완료 시점에 수신자가 살아 있고 같은 대화상자가 아직 표시 중인지 확인합니다. |
| 빌더의 파일 열기·저장 | [같은 `FileDialog::start()`](../../extkbldr/src/filedlg.h#L26-L35)라도 [POSIX](../../extkbldr/src/filedlg_posix.cpp#L251-L276)는 `open()`을 쓰고, [Windows](../../extkbldr/src/filedlg_w32.cpp#L83-L105)는 시스템 대화상자가 닫힌 뒤 `start()`가 반환되기 전에 완료 함수를 호출합니다. | 콜백을 받는다고 해서 비동기로 실행된다고 가정할 수 없습니다. [호출부](../../extkbldr/src/editwin.cpp#L2990-L2995)에서는 완료에 필요한 상태를 호출 전에 준비합니다. POSIX에서 `FileDialog::cancel()`로 직접 닫으면 외부 완료 함수를 호출하지 않습니다. |

### 2.5. 중첩 이벤트 루프 구현 사례와 EXTK 비교

사용자 목록(A) 안에서 편집기(B)를 열고 B가 실행 중일 때 A의 종료를 요청한다고 가정합니다. **같은 스레드의 동기 호출은 B부터 복귀합니다.** 그 전에 A의 응답을 받아 두는지, 중복 응답으로 결과가 바뀌는지, 어느 시점에 대기 목록에서 A를 빼는지가 구현마다 다릅니다.

Qt, WPF, OpenJFX, GTK와 GLib은 표에 연결한 버전의 소스를 확인했습니다. QNX Photon, Win32, Java AWT와 AppKit은 공개 문서와 예제를 기준으로 비교했습니다.

| 구현 | 종료 요청과 실제 복귀 | EXTK와 비교 |
| --- | --- | --- |
| QNX Photon 6.5.0 SP1 | [`PtModalBlock()`][qnx]과 [`PtModalUnblock()`][photonUnblock]은 같은 제어 객체를 사용합니다. 복귀 전 첫 해제만 유효합니다. [진행 대화상자 예제][photonDialog]는 입력 차단과 해제를 따로 처리합니다. | EXTK도 제어 객체로 대기를 지정합니다. [중복 해제에 관한 주석과 실제 동작](#251-exmodalunblock의-동작과-api-설명의-차이)은 다릅니다. |
| Qt 6.8.3 | [`QEventLoop::exec()`][qtloop]는 같은 객체의 재진입을 거절하고 스레드별 스택에 자신을 넣습니다. [`exit(code)`][qtExit]는 대상의 코드와 종료 표시를 쓰고 디스패처를 깨웁니다. `exec()`를 나갈 때 지역 객체의 소멸자가 자신의 항목을 뺍니다. | Qt는 A의 종료를 요청해도 B를 스택에 유지합니다. 같은 콜백에서 `A.exit(1)`, `A.exit(2)`를 호출하면 루프의 반환 코드는 2가 됩니다. EXTK 코어는 해제할 때 목록 맨 앞 항목을 뺍니다. |
| WPF 9.0 | [`ShowDialog()`의 표시 경로][wpfShow]는 여전히 모달이면 `DispatcherFrame`을 만듭니다. [숨길 때][wpfHide] [`Continue`][wpfContinue]를 끄면 빈 작업이 게시되고, [`PushFrameImpl()`][wpf]은 자기 조건을 다시 확인해 `finally`에서 호출 깊이를 복원합니다. | 표시 중 응답해 아직 프레임이 없는 경우도 처리합니다. EXTK도 [첫 포커스에서 응답하면](../../libex2/exux/exdialog.cpp#L106-L115) 결과를 기록하고 [루프 진입을 건너뜁니다](../../libex2/exux/exdialog.cpp#L302-L320). |
| JavaFX 21 | [`exitNestedEventLoop(key, value)`][fxApi]는 키로 대기를 지정합니다. [키 등록을 해제][fxKey]한 뒤 [`leave()`][fxLoop]가 결과와 `LEAVING` 상태를 기록합니다. B가 빠질 때 A가 종료 대기 중이면 후속 작업에서 다시 맨 앞을 확인합니다. | JavaFX는 이미 제거한 키로 종료를 요청하면 예외를 냅니다. EXTK의 [침입형 목록 패치](#352-침입형-목록의-구조)는 연결이 끊긴 항목의 중복 해제를 무시합니다. |
| GLib 2.84.4와 GTK 3.24.49 | [`gtk_dialog_run()`][gtkRun]마다 응답 ID와 별도 `GMainLoop`를 둡니다. [`g_main_loop_quit()`][glibQuit]는 그 루프의 실행 표시를 끄고 공유 컨텍스트를 깨웁니다. | [같은 컨텍스트의 이벤트 소스][glibMain]가 안쪽에서도 실행됩니다. EXTK도 Main Watch를 공유합니다. 두 방식의 결과 차이는 [중복 응답 시험](#252-바깥-승인과-안쪽-중복-응답-시험)에서 확인하면 됩니다. |
| Win32 | [`DialogBoxParamW()`][winDialog]가 소유자 윈도우를 비활성화하고 메시지 루프를 실행합니다. [`EndDialog()`][winEnd]가 종료를 표시하면 대화상자 프로시저가 제어를 돌려준 뒤 다음 메시지를 읽기 전에 정리합니다. | EXTK도 현재 콜백이 끝난 뒤 대기한 호출자가 복귀합니다. [Win32 예제][winQuit]는 `WM_QUIT`를 다시 게시합니다. [EXTK](../../libex2/extk/exmodal.cpp#L59-L66)는 현재 제어 객체에 종료 코드를 기록하고 `dispatch()`를 실행하는 워치를 멈춥니다. 분리 실행에서는 GUI 스레드의 워치입니다. |
| AWT·Swing, Java 21 | [`SecondaryLoop.enter()`][awtLoop]는 호출자를 대기시키고 이벤트 디스패치 스레드에서 중첩 루프를 실행합니다. 다른 스레드도 `exit()`를 요청할 수 있습니다. 같은 객체로 실행 중에 다시 진입하면 `false`를 반환합니다. | AWT는 안쪽 루프까지 끝나야 바깥 호출이 재개된다고 명시합니다. EXTK의 직접 호출은 GUI 스레드와 Main Watch 잠금을 전제로 합니다. |
| AppKit | [`runModal(for:)`][appkitRun]은 모달 루프에 속한 이벤트와 타이머를 처리합니다. [`runModalSession(_:)`][appkitStep]은 대기 중인 이벤트를 처리한 뒤 호출자에게 돌아와 다른 작업을 끼워 넣을 수 있습니다. | EXTK의 [`dispatch()`](../../libex2/extk/exmodal.cpp#L18-L69)는 메시지 단계만 맡습니다. 이 함수만 반복하면 타이머와 I/O 대기가 빠집니다. |

**스레드와 대기 방식** — Photon은 [이벤트를 처리할 다른 스레드가 있는지][photonThread]에 따라 자체 이벤트 처리와 조건 변수 대기를 선택합니다. `Pt_EVENT_PROCESS_ALLOW`와 `Pt_EVENT_PROCESS_PREVENT`로 선택을 지정할 수도 있습니다. EXTK의 [조건 변수 대기](#352-침입형-목록의-구조)는 실험 패치에만 있습니다.

**재진입** — WPF는 [`Dispatcher.DisableProcessing()` 구간에서 중첩 루프 진입을 거부][wpfPush]합니다. [GLib은 이벤트 소스별로 재호출을 제한][glibSource]할 수 있습니다. EXTK의 [중첩 I/O](#210-중첩-io와-타이머-최적화-비교)에서는 같은 콜백의 재호출과 바깥 순회가 아직 읽지 않은 이벤트의 보존을 각각 확인해야 합니다.

**객체 수명** — [`QDialog::exec()`][qtDialogImpl]는 일반 위젯 경로에서 지역 `QEventLoop`를 사용하고 네이티브 경로는 플랫폼에 위임합니다. 대화상자가 삭제되면 `QPointer`로 확인해 거절을 반환합니다. `ExDialog`는 [세션에 저장한 약한 수명 토큰](../../libex2/exux/exdialog.cpp#L53-L87)으로 객체가 살아 있는지 확인합니다. `ExModalBlock()`을 직접 호출할 때는 호출자가 제어 객체의 수명을 보장해야 합니다.

#### 2.5.1. ExModalUnblock의 동작과 API 설명의 차이

검토 당시 공개 레퍼런스는 가장 안쪽 제어 객체를 한 번만 해제하도록 안내했습니다. 헤더에는 [Photon의 규칙][photonUnblock]인 “복귀 전 첫 호출만 유효하다”는 설명이 있었습니다. 당시 구현은 다음과 같습니다.

```cpp
exassert(ctrl == mclist.front());
ctrl->flags |= Ex_Halt;
ctrl->result = result;
mclist.pop_front();
```

검토 당시 [`exassert`](../../libex2/excu/exdebug.h#L51-L58)는 조건이 맞지 않아도 메시지만 출력하고 실행을 계속했습니다. 지정한 `ctrl`에 종료 표시와 결과를 기록한 뒤 목록에서는 무조건 맨 앞 항목을 뺐습니다. 같은 `ctrl`을 두 번 해제하거나 바깥 대기를 먼저 해제하면 [다른 항목이 빠질 수 있었습니다](#253-exdialog와-exmodalblock을-섞어-호출한-시험). 헤더 주석에는 `void` 원형과 맞지 않는 반환값 `0`·`-1`과 `PtModalUnblock()`이라는 이름도 남아 있었습니다.

#### 2.5.2. 바깥 승인과 안쪽 중복 응답 시험

시험 당시 `ExDialog`의 [`finish()`](../../libex2/exux/exdialog.cpp#L322-L333)는 대화상자가 소속 `ExWindow`에서 활성인지, 같은 스레드의 가장 안쪽 동기 세션인지 확인했습니다. 바깥 A의 승인·거절은 무시했지만 [숨김·파괴에 따른 취소](../../libex2/exux/exdialog.cpp#L168-L180)는 기록해 두었다가 B를 정리할 때 처리했습니다. 현재는 [`isActive()`](../../libex2/exux/exdialog.cpp#L219-L228)로 윈도우별 활성 세션을 확인하고 동기 응답은 [워치의 핸들](../../libex2/exux/exdialog.cpp#L106-L115)로 전달합니다.

A와 B를 차례로 열고 한 콜백에서 **A 승인 → B 승인 → B 거절** 순서로 응답했습니다. GTK 3은 유휴 콜백, EXTK는 타이머 콜백으로 직접 응답했습니다. B가 복귀한 뒤에도 A가 응답을 기다리는 경우에만 시험 코드가 A를 거절했습니다.

| 구성 | A 승인 직후 | B가 돌려준 결과 | A가 돌려준 결과 |
| --- | --- | --- | --- |
| GTK 3.24.49 | A의 응답을 기록합니다. | 거절(`GTK_RESPONSE_REJECT`, −2) | 승인(`GTK_RESPONSE_ACCEPT`, −3) |
| EXTK, 같은 `ExWindow` | A가 비활성이므로 무시합니다. | 승인(`true`) | B 복귀 뒤 별도로 거절해 `false`입니다. |
| EXTK, 서로 다른 `ExWindow` | A와 B의 `isActive()`가 모두 참이어도 A의 승인은 무시합니다. | 승인(`true`) | B 복귀 뒤 별도로 거절해 `false`입니다. |
| EXTK, A 승인 대신 `A.setVisible(false)` | A를 숨기고 취소를 기록합니다. | 승인(`true`) | 추가 거절 없이 `false`입니다. |

GTK 3은 [응답마다 ID를 대입][gtkResponse]하고 루프 복귀 후 신호 연결을 해제합니다. EXTK는 B를 승인한 직후 [`isActive()`](../../libex2/exux/exdialog.cpp#L219-L228)가 종료 표시를 감지하므로 두 번째 응답을 무시합니다. 이 검사는 `ExDialog`에만 있습니다.

#### 2.5.3. ExDialog와 ExModalBlock을 섞어 호출한 시험

검토 당시 [`appdemo2`](../../appdemo2/src/appdemo2.cpp#L539)에서는 [`ExMainLoop()`](../../libex2/extk/exapp.cpp#L160-L164)도 대화상자와 같은 [`modalBlock()`](../../libex2/extk/exmodal.cpp#L11-L16)을 호출했습니다. 두 대화상자가 대기할 때 목록은 안쪽부터 `[B, A, 메인]` 순이었습니다. 진단 프로그램은 메인 루프를 따로 열지 않아 대화상자 두 개만 대기 목록에 있었습니다.

혼용 시험에서는 B 대신 `ExModalBlock(&raw)`로 안쪽 루프 R을 열었습니다. R 안에서 `A.accept()`를 호출하고 목록의 길이와 맨 앞 항목, R의 종료 표시를 읽은 뒤 R을 해제했습니다. 가장 안쪽의 루프부터 해제해야 한다는 코어의 사용 조건을 의도적으로 벗어난 시험입니다.

![바깥 A를 승인한 직후 시험 당시 코드는 A만 남기고 침입형 목록 패치는 실행 중인 R을 유지합니다.](img/12-01-nested-loop-order.svg)

[도식 원본](img/12-01-nested-loop-order.svg)

**두 경우 모두 R이 먼저 결과를 받고 A가 승인으로 복귀했습니다.** 다만 시험 당시 코드에서는 단언 메시지가 두 번 나왔습니다. [`exInnermostLoop()`](../../libex2/exux/exdialog.cpp#L89-L115)가 살펴보는 세션에는 A만 있고 [`mclist`](../../libex2/extk/exmodal.cpp#L80-L155)에는 R과 A가 있습니다. 첫 해제는 A에 결과를 쓰고 R을 뺐습니다(`R.front=0`, `R.halt=0`). 이어서 R을 해제할 때 A가 빠졌습니다. 마지막 목록은 비어 있어 반환값과 최종 길이만 검사하면 놓치는 차이입니다.

침입형 목록 패치는 A를 그 자리에서 빼고 응답을 기다리는 R만 남깁니다(`R.front=1`, `R.halt=0`). 단언 메시지가 없었고, `ExDialog`끼리 중첩한 앞 시험의 응답 규칙도 유지했습니다.

**제어 객체의 수명** — 시험 당시 `appdemo`의 설정 위젯은 위젯 안의 `ctrl`을 넘기고 닫을 때 파괴를 요청했습니다. 현재는 [`WgtSetup::showModal()`](../../appdemo/src/view/wgtsetup.cpp#L483-L503)이 지역 변수로 `ctrl`을 만들고 위젯에는 응답용 핸들을 보관합니다. 침입형 패치의 지역 객체는 `collect()` 호출 뒤 소멸할 때도 `ctrl->prev`를 읽습니다. 위젯이 [회수 대상](../../libex2/extk/exwidget.cpp#L432-L434)이면 정리를 회수 전에 끝내거나 제어 객체를 호출자 쪽에서 복귀까지 유지해야 합니다. 이 경로는 소스에서 확인했습니다. 혼용 시험은 호출자의 지역 변수로 제어 객체를 만들었습니다.

#### 2.5.4. 중첩 루프 비교 시험 재현 방법

재현 스크립트는 Linux x86-64 호스트의 `extk-1.2/`에서 다음 명령으로 실행했습니다. GTK 3 개발 패키지와 `xvfb-run`을 사용했고, 기준 코드와 침입형 목록 패치를 적용한 코드는 별도의 임시 디렉터리에서 빌드했습니다.

```sh
bash wip/main-watch/nested_loops.sh .
```

시험 기록은 GCC 14.2.0, C++17, `-O0` 기준입니다. 기준 코드와 침입형 목록 패치 모두 fb0·X11에서 `libexux`와 `appdemo2`의 기본 시험을 통과했습니다. EXTK 진단은 메모리의 `ExWindow`를 사용하고 GTK 3과 X11 앱은 Xvfb에서 실행했습니다. 진단과 [사용자 목록의 저장·취소 시험](#24-모달-방식별-사용-사례)은 구성별로 세 번씩 실행해 결과가 같은지 확인하고 한 번만 기록했습니다. 이번 비교에서는 Windows 실기와 실제 보드의 화면·터치를 시험하지 않았습니다.

### 2.6. ExModalBlock과 ExModalUnblock의 호출 깊이

이 절에서는 대화상자를 여러 개 열어도 **응답을 기다리는 C++ 호출 프레임이 단계마다 쌓이지 않게 할 수 있는지** 검토합니다. 다만 열린 대화상자마다 입력 범위, 복원할 포커스, 결과는 계속 보관해야 합니다.

검토 당시 동기 API에서 `void* r = ExModalBlock(&ctrl)` 다음 문장은 응답이 오거나 Main Watch가 종료된 뒤에 실행됩니다. [`ExModalUnblock()`](../../libex2/extk/exmodal.cpp#L132-L155)은 결과와 종료 표시를 기록하고 목록에서 한 건을 뺍니다. 호출자는 현재 콜백이 끝나고 `ExModalBlock()`이 복귀한 뒤에야 `r`을 쓸 수 있습니다. **C++17의 일반 함수 호출에서 이 동기 반환 규약을 지키려면 호출자의 지역 변수와 복귀 지점을 보존해야 합니다.**

**요청과 완료를 나누는 방식을 검토했습니다.** [`open()`](../../libex2/exux/exdialog.cpp#L230-L300)은 세션을 등록하고 바로 복귀합니다. 다만 [완료 함수](../../libex2/exux/exdialog.cpp#L138-L166)가 다른 대화상자를 직접 닫으면 완료 호출이 다시 중첩됩니다. 그래서 후속 작업을 큐에 넣고 메인 루프가 차례로 실행하는 방식도 함께 비교했습니다.

**적합 판정 사유** — 요청과 완료를 나누면 호출자가 먼저 복귀하므로 응답을 기다리는 프레임이 남지 않고, 후속 작업을 큐에서 실행하면 완료 호출도 한 겹으로 유지됩니다. 반대로 동기 반환값을 지키는 한 호출자는 복귀까지 기다리므로 프레임은 줄지 않습니다. 동기 결과가 필요한 곳은 [중첩 호출 프레임 없이 처리하는 방안](#27-중첩-호출-프레임-없이-처리하는-방안)에 따라 현재 중첩 루프를 보강해 씁니다.

호출 깊이 시험은 Linux x86-64의 fb0·X11 빌드에서 `ExMainLoop()` 한 번에 1·8·32단계를 연 뒤 역순으로 닫았습니다. 각 단계는 `ExEvCnt`의 I/O 콜백에서 시작했습니다. 다음 표는 32단계 기록에서 뽑은 **동시에 복귀하지 않은 각 호출의 최대 개수**와 대기 목록의 최대 길이입니다. 두 구성의 결과는 같았습니다.

| 경로 | `mclist` | I/O 콜백 | 완료 콜백 |
| --- | ---: | ---: | ---: |
| `ExDialog::exec()` | 33 | 33 | 사용 안 함 |
| `open()` 완료 함수가 다음 대화상자를 직접 닫음 | 1 | 1 | 32 |
| `open()` 완료 함수가 후속 처리를 큐에 넣음 | 1 | 1 | 1 |

목록 길이 1은 [메인 루프 자체의 대기](../../libex2/extk/exmodal.cpp#L11-L16)입니다. 모든 경로가 역순으로 한 번씩 완료됐습니다. 스택 사용량(바이트)·전체 메모리·처리 시간은 측정하지 않았고, 큐 방식의 중간 취소는 따로 검증해야 합니다.

### 2.7. 중첩 호출 프레임 없이 처리하는 방안

동기 반환값을 지키려면 호출자의 지역 변수와 복귀 지점을 어딘가에 보존해야 합니다. 어디에 보존하느냐에 따라 효과가 달라집니다.

| 방안 | 호출자 상태의 위치 | 루프 중첩 | Main Watch 반복의 중단 | API 호환 |
| --- | --- | --- | --- | --- |
| 현재 중첩 루프 | 같은 스택 | 있음 | 있음 | 유지 |
| 완료 콜백 | 콜백이 소유한 힙 객체 | 없음 | 없음 | 호출부 변경 |

"Main Watch 반복의 중단"은 I/O 콜백이 `evrepo` 순회 도중에 대화상자를 열어 그 순회가 멈춘 채 다른 반복이 실행되는 상황을 말합니다. 완료 콜백은 I/O 콜백이 정상적으로 복귀한 뒤 결과를 처리하므로 [중첩 I/O 덮어쓰기](#210-중첩-io와-타이머-최적화-비교)가 생기지 않습니다.

**적합 판정 사유** — 동기 결과가 필요한 곳은 현재 중첩 루프를 보강해 호출부를 그대로 두고, 기다리지 않아도 되는 곳은 완료 처리로 호출 프레임을 남기지 않습니다. 두 방식 모두 현재 C++17 빌드와 [i.MX8 교차 빌드](../../mkcore/config.mk) 툴체인에서 새 의존성이나 플랫폼별 스택 전환 없이 구현할 수 있습니다.

아래 도식은 I/O 콜백 `onReady()`가 대화상자를 열고, 사용자가 아직 응답하지 않은 순간의 호출 프레임을 두 방안에서 비교합니다. 프레임은 아래에서 위로 호출한 순서입니다.

![안쪽 대화상자가 열려 있을 때 방안별로 남아 있는 호출 프레임](img/12-02-modal-call-frames.svg)

[도식 원본](img/12-02-modal-call-frames.svg)

#### 2.7.1. 방안별 예제

두 방안 모두 [`appdemo2`의 종료 확인](../../appdemo2/src/view/wndmain.cpp#L607-L611)을 같은 결과로 처리합니다. 중첩 루프는 검토 당시 코드입니다. 완료 콜백은 `ask()`를 추가한다고 가정한 예입니다.

**검토 당시의 중첩 루프** — 호출부는 한 문장입니다. [`exec()`](../../libex2/exux/exdialog.cpp#L302-L320)가 [`ExModalBlock()`](../../libex2/extk/exmodal.cpp#L157-L201)으로 같은 반복문을 다시 실행하고, 확인 버튼의 [`exUnblock()`](../../libex2/exux/exdialog.cpp#L106-L115)이 `ExModalUnblock()`을 호출하면 복귀합니다.

```cpp
if (popup.askModal(res.s.quit, res.s.popup_quit_message, true)) {
    ExQuitMainLoop();
}
```

**완료 콜백** — `ask()`는 문구를 설정하고 [`ExDialog::open()`](../../libex2/exux/exdialog.cpp#L230-L249)을 호출한 뒤 바로 복귀합니다. 확인 버튼이 [`exDismiss()`](../../libex2/exux/exdialog.cpp#L138-L166)를 거쳐 람다를 호출합니다.

```cpp
popup.ask(res.s.quit, res.s.popup_quit_message, true, [](bool accepted) {
    if (accepted) {
        ExQuitMainLoop();
    }
});
```

### 2.8. 모달 목록의 중간 삭제 허용 여부

같은 윈도우에서 형제 대화상자를 A → B → C 순으로 열고, C가 활성인 상태에서 B만 취소하는 경우입니다. 아래 목록 표기는 대화상자만 나타내며 맨 앞이 가장 안쪽입니다. `libex2`의 [대기 목록](../../libex2/extk/exmodal.cpp#L80-L155)에는 동기 호출만 들어가고 `libexux`의 [세션 목록](../../libex2/exux/exdialog.cpp#L53-L87)에는 `open()`과 `exec()`가 함께 들어갑니다.

| 비교 항목 | B 취소 시 동작 | 비용과 영향 |
| --- | --- | --- |
| 동기 대기에서 B만 즉시 삭제 | B의 결과를 별도로 저장하고 `[C, A]`로 만듭니다. B가 복귀할 때 다시 해제하지 않도록 표시해 둡니다. | [침입형 목록](#35-침입형-exmodalctrl-검토)에서는 탐색 없이 O(1)로 지우고 반복자도 보관하지 않습니다. 호출 스택은 여전히 C → B → A 순으로 복귀합니다. |
| 비동기 세션에서 B만 즉시 삭제 | `ExModalCtrl`이 따로 없으므로 B를 분리하고 콜백을 한 번 호출하면 됩니다. C가 닫힐 때 A의 원래 포커스를 복원하도록 B의 복원 대상을 넘깁니다. | 세션 탐색은 O(깊이), 찾은 반복자로 삭제하면 O(1)입니다. C의 캡처와 눌림 상태를 초기화하지 않아야 합니다. |

목록에서 [응답을 기다리는 항목](#253-exdialog와-exmodalblock을-섞어-호출한-시험)을 추적할 때는 B만 즉시 빼고, 복귀하지 않은 호출을 추적할 때는 [Qt처럼][qtloop] 호출을 나갈 때 자신의 항목을 뺍니다. B에 `Ex_Halt`만 설정하면 [당시 `modalBlock()`](../../libex2/extk/exmodal.cpp#L157-L201)은 복귀할 때 자동 해제를 건너뜁니다. C가 해제돼 맨 앞이 B로 바뀌어도 C의 콜백은 실행 중일 수 있으므로 목록 길이와 호출 깊이를 구분해야 합니다. 바깥 응답을 받아 둘지 무시할지는 `ExDialog`에서 별도로 정합니다.

**적합 판정 사유** — B만 즉시 빼면 목록에는 아직 응답을 기다리는 항목만 남습니다. C의 응답과 입력 상태를 유지하면서 B의 결과를 바로 확정할 수 있습니다. B의 세션과 반복자를 C가 끝날 때까지 보관하지 않아도 되며, 동기와 비동기 세션이 같은 규칙으로 동작합니다.

### 2.9. 중간 취소 시험과 수명 문제

동기 시험에서는 기준 소스로도 C 승인 → B 취소 → A 승인과 포커스 복원이 정상이었습니다. 비동기 시험에서는 B를 두 번 숨겨도 완료 콜백이 한 번만 호출됐지만, [`exDismiss()`](../../libex2/exux/exdialog.cpp#L138-L166)가 윈도우 전체의 포인터 상태를 초기화했습니다.

시험 패치는 같은 윈도우에서 B 바로 위의 세션에 복원 대상과 약한 수명 참조를 넘기고, 포인터 초기화와 즉시 포커스 복원은 생략합니다. Linux 호스트 시험에서 **C의 캡처·눌림·포인터 진입 상태 유지와 A의 원래 포커스 복원을 확인했습니다. 두 항목 모두 fb0·X11 각 구성에서 성공 횟수가 0/10회에서 10/10회로 늘었습니다.** 전후 기록에서 동기 시험도 모두 통과했고 `libex2` 정적 라이브러리는 바이트 단위로 같았습니다. 새 API는 이 시험 범위에 없습니다.

| 추가 사례 | 검토 결과와 남은 확인 사항 |
| --- | --- |
| 시작 실패·즉시 응답·중복 취소 | [`open()`](../refdoc/ko/api/ExDialog.md#open)이 실패하면 완료 콜백도 호출되지 않습니다. 초기 포커스 처리 중에 승인되면 반환 전에 완료될 수 있습니다. 한 세션에서는 첫 종료 요청만 반영하고, 콜백이 다시 연 세션과 구분합니다. |
| 부모 파괴·여러 윈도우·동기와 비동기 혼용 | [부모 파괴 시험](../../libex2/exux/tests/dialog.cpp#L84-L103)과 형제 B만 취소하는 경우를 구분합니다. 포커스 복원은 같은 윈도우의 살아 있는 대상에 한정합니다. 입력을 받는 세션과 그 스레드에서 가장 안쪽에 있는 동기 대기가 서로 다를 수 있습니다. |
| 콜백 예외·앱 종료 | 예외 시험에서 코어 목록만 비우면 모든 조합에서 활성 세션이 남았습니다. 예외가 발생한 호출과 그 세션을 함께 정리하는 경로가 필요합니다. 개별 취소와 Main Watch 전체 종료도 구분해야 합니다. |

### 2.10. 중첩 I/O와 타이머 최적화 비교

Linux x86-64에서 기본 `epoll`을 사용해 fb0·X11 구성을 각각 10회 시험했습니다. 시험 코드와 재현 스크립트로 기준, I/O 보존, I/O 보존과 대기 시간 보정을 함께 적용한 세 조합을 비교했습니다.

| 사례 | 측정 결과와 해석 |
| --- | --- |
| 첫 I/O 콜백 안에서 다시 대기 | 기준은 에지 트리거 10건 중 9건만 소비했습니다. 전달하지 않은 이벤트만 보존하고 같은 등록의 이벤트를 합치면 10건을 소비하고, 레벨 트리거 입력의 재호출은 0건이었습니다. |
| 순서와 배열 할당 | 미전달분 보존 방식은 같은 기한의 타이머 A → B → 복귀 순서를 유지했습니다. 최대 32개 등록, 바깥 9건 미전달, 안쪽 2건씩 64회 조건에서 두 보정을 함께 적용한 경우의 배열 할당 요청은 1회·108바이트였습니다. 입력이 많을 때는 바깥 결과와 비교하는 비용도 측정해야 합니다. |
| 출력 후 대기 시간 | 40 ms 단발 타이머에 모의 출력 지연 20 ms를 넣었을 때 기한 초과 중앙값은 I/O 보존만 적용한 경우 20.24 ms, 대기 시간까지 보정한 경우 0.10 ms였습니다. 지연이 60 ms이면 각각 60.22 ms와 20.31 ms였습니다. 출력하는 동안 이미 지난 시간은 보정할 수 없습니다. |

**적합 판정 사유** — 미전달분 보존은 바깥 호출이 아직 전달하지 않은 이벤트만 남기므로 이미 전달한 레벨 트리거 입력을 다시 호출하지 않고, 같은 기한 타이머의 실행 순서를 바꾸지 않으며, 배열 할당도 한 번으로 끝납니다. 대기 시간 보정은 화면 출력에 쓴 시간만큼 다음 타이머가 늦어지는 문제를 줄입니다.

### 2.11. libexux의 ExDialog API 개선안

[현행 `exec()`](../../libex2/exux/exdialog.h#L62-L68)는 시작 실패, 사용자 거절, 취소에 모두 `false`를 반환합니다. `bool`을 유지하면 호출부 수정은 적지만 실패 사유를 구분하기 어렵습니다. 비동기 호출로 바꾸면 중첩 대기가 줄지만, `exec()`를 아예 없애면 동기 시연과 편집·저장 순서까지 바뀝니다. 제안 API는 [대화상자 결과와 취소](#33-대화상자-결과와-취소)에서 다룹니다.

---
## 3. 대안

### 3.1. 권장 설계

**대화상자는 동기 `exec()`를 기본으로 유지하고 중첩 루프를 보강합니다. 호출자가 응답을 기다리면 안 되는 곳에만 비동기 완료를 씁니다.** 비동기 완료에서는 안내만 표시하면 완료 함수를 생략하고, 승인 후 한 가지 동작만 필요하면 명령이나 멤버 함수를 한 번 연결합니다. 여러 단계가 이어지면 후속 작업을 Main Watch의 다음 반복에서 차례로 실행합니다.

Windows의 이동·크기 조절 중에도 타이머와 I/O를 처리하는 스레드 구성은 [11번 글의 권장 설계](11_Window_Message_Thread_Design.md#4-적용한-구조)에서 다룹니다. 아래 보강은 GUI 루프를 실행하는 스레드에 적용합니다.

**동기 대화상자는 다음 방침으로 보강합니다.** 근거는 [완료 콜백의 가독성 문제와 개선 방안](#34-완료-콜백의-가독성-문제와-개선-방안)에 있습니다.

- **완료 콜백보다 동기 호출이 읽기 쉽습니다.** 완료 콜백 방식은 이미 적용해 봤지만 응답 후 코드가 콜백 안으로 옮겨져 흐름을 읽기 어렵고, Win32 `DialogBox()`의 동기 관례와도 다릅니다.
- **중첩 루프에서는 스택 깊이보다 공유 상태에 더 주의해야 합니다.** 안쪽 루프가 I/O 결과 배열을 덮어쓰지 않도록 하고, 맨 앞 항목만 해제하는 `modalUnblock()`과 결과 회수 순서, 예외 후 정리를 보강하면 동기 API를 그대로 쓸 수 있습니다. 검토 당시에는 같은 호출을 두 번 해제하면 [프로세스가 비정상 종료했습니다](#354-침입형-목록-시험-결과).
- **해제 처리는 `ExModalCtrl`에 `prev`·`next`를 두는 [침입형 목록](#35-침입형-exmodalctrl-검토)으로 고칩니다.** 어느 위치의 항목이든 O(1)로 즉시 빼고, 예외로 빠져나갈 때도 목록을 정리하며, 노드를 할당하지 않습니다. `cond`를 두면 다른 스레드가 Main Watch를 중첩하지 않고 결과를 기다릴 수 있습니다.
- **호출자가 기다리지 않아야 하는 대화상자에는 람다 대신 [`openNotify()`](13_Async_Popup_Completion.md) 완료 통지나 메시지 방식 완료를 씁니다.** 대화상자가 소유자 윈도우에 완료를 알리고 기존 처리부가 결과를 받습니다. Win32 비모달 대화상자의 관례와 같습니다.

### 3.2. 중첩 대기 없이 모달 처리하기

**이 경로는 호출자가 응답을 기다리면 안 되는 대화상자에만 씁니다.** 동기 호출은 지금처럼 `ExModalBlock()`과 `ExModalUnblock()`을 사용합니다. 새 경로에서는 두 함수를 호출하지 않고 `libexux`의 `ExDialog`가 시작과 완료를 나눠 맡습니다. 모달 입력 제한은 활성 세션과 윈도우 필터가 맡습니다. 이 경로는 중첩 대기만 없애고 Windows의 이동·크기 조절 루프는 그대로 남으므로, [11번 글의 스레드 구성](11_Window_Message_Thread_Design.md#4-적용한-구조)과 따로 적용합니다.

1. **시작** — 호출자는 응답 후 사용할 값과 수신자의 약한 수명 참조를 세션에 저장하고 `open()`을 호출한 다음 복귀합니다. 첫 포커스 처리 중에 응답이 올 수 있으므로 세션 번호와 후속 작업을 먼저 등록하고, 열기에 실패하면 등록을 취소합니다.
2. **응답** — `accept()`·`reject()`·`cancel()`이 첫 결과를 확정하고, 세션을 분리한 뒤 입력 상태와 포커스를 정리합니다. 완료 함수는 결과와 요청 번호를 후속 작업 큐에 넣고 복귀할 뿐 다음 대화상자를 직접 열거나 닫지 않습니다.
3. **재개** — 이전 콜백이 복귀하면 Main Watch가 큐에서 작업을 꺼냅니다. 수신자가 살아 있고 요청 번호가 맞을 때만 결과를 한 번 반영합니다. 처리 중에 재진입하면 새 작업만 큐에 남기고 바깥 처리자가 차례로 실행합니다. 결과는 큐가 소유하며 [`ExPostMessage()`](../../libex2/extk/exmessage.h#L332-L335)나 `ExEvCnt`는 알림에만 씁니다. [게시 실패](../../libex2/extk/exmessage.cpp#L120-L172) 시에는 작업을 보존했다가 다음 처리 기회에 알림을 다시 보냅니다. 종료할 때는 남은 작업과 수신자 참조를 정리합니다.

[`libex2`만 링크하는 앱](../../appdemo/Makefile#L96-L107)에도 같은 원리를 적용할 수 있습니다. 설정 위젯을 연 호출자는 입력 필터와 응답 처리 대상을 등록하고 즉시 복귀합니다. 닫기 처리에서는 `ExModalUnblock()`을 호출하는 대신 요청 번호와 결과값을 큐에 복사하고, 위젯이나 지역 변수의 주소는 넘기지 않습니다. 이 전환에는 호출부 수정이 필요하므로 기존 동기 경로와 구분해 다룹니다.

### 3.3. 대화상자 결과와 취소

**중간 취소는 두 방식 모두 허용하고 B를 즉시 제거합니다.** 동기 호출은 [침입형 목록](#35-침입형-exmodalctrl-검토)에서 B만 빼고 결과를 확정하며, 호출 스택은 C → B → A 순으로 복귀합니다. 비동기 호출은 B의 포커스 복원 대상을 C에 넘겨 C의 입력 상태를 지킵니다.

| 제안 API | 권장 동작 |
| --- | --- |
| `bool open(ExWidget* initialFocus, Completion completed)` | 기존 기본 인수를 유지합니다. 반환값은 시작 여부만 나타내고, 시작에 성공한 세션은 분리와 포커스 처리를 마친 뒤 등록된 콜백을 한 번 호출합니다. |
| `Completion`과 `Result exec(ExWidget* initialFocus)` | `enum class Result`의 `Accepted`, `Rejected`, `Cancelled`를 `void(Result)` 콜백과 `exec()`가 공유합니다. 동기 시작 실패는 `NotOpened`로 반환합니다. |
| `accept()` · `reject()` · `void cancel()` | [활성 대화상자](../../libex2/exux/tests/focus.cpp#L237-L251)만 승인·거절합니다. `cancel()`은 가려진 세션도 취소합니다. 숨김과 파괴도 같은 취소 경로를 사용합니다. |

세션의 결과는 첫 종료 요청으로 확정합니다. [코어에 넘기는 값](../../libex2/exux/exdialog.cpp#L106-L115)은 지금처럼 승인 시 제어 객체 주소, 그 밖에는 `nullptr`입니다. 완료 콜백이 대화상자를 다시 열거나 수신자를 파괴할 수 있으므로 이전 세션의 반복자는 재사용하지 않습니다.

### 3.4. 완료 콜백의 가독성 문제와 개선 방안

#### 3.4.1. 읽기 어려워지는 이유

[`showUserList()`](../../appdemo2/src/view/wndmain.cpp#L681-L701)에서 완료 콜백을 사용하는 예입니다.

```cpp
// Completion style: the code after the dialog moves into the lambda.
void WndMain::showUserList()
{
    auto edited = std::make_shared<UserProfiles>(env.users);
    const ExWeakLifetime alive = lifetime();
    userList.ask(*edited, userEdit, [this, alive, edited](bool accepted) {
        if (!accepted || alive.expired()) {
            return;
        }
        env.users.swap(*edited);
        // ... save and status update
    });
}
```

- **흐름이 뒤집힙니다.** `ask()` 다음 줄은 응답 전에 실행되고, 응답 후 코드는 람다 안에 있습니다. [사용자 목록 → 편집](../../appdemo2/src/view/wgtuserlistpopup.cpp#L188-L214)처럼 연쇄되면 들여쓰기가 깊어집니다.
- **부수 코드가 늘어납니다.** 지역 편집본을 힙으로 옮기고 수신자 수명을 확인하는 코드가 호출부마다 반복됩니다.
- **Windows 코드와 다릅니다.** Win32의 `DialogBox()`와 `MessageBox()`는 동기 반환이므로 Windows 경험이 있는 개발자에게 `if (popup.askModal(...))` 형태가 더 자연스럽습니다.
- [호출 깊이 시험](#26-exmodalblock과-exmodalunblock의-호출-깊이)처럼 완료 함수가 다음 대화상자를 직접 닫으면 완료 호출이 다시 중첩됩니다. 이를 피하려고 후속 작업 큐를 두면 구조가 더 복잡해집니다.

#### 3.4.2. 개선 방안 비교

| 방안 | 호출부의 모양 | 가독성 | Windows와의 관계 | 루프 중첩 | 비용과 제약 |
| --- | --- | --- | --- | --- | --- |
| **A. 동기 `exec()` 유지와 중첩 루프 보강** | `if (popup.askModal(...)) { ExQuitMainLoop(); }` | 가장 좋음 | `DialogBox()`와 같음 | 있음 | 아래 보강 항목을 코어와 `libexux`에 적용합니다. |
| **B. 메시지 방식 완료** | `open(..., POPUP_QUIT_ASK)` 후 윈도우의 메시지 처리부에서 결과 처리 | 보통 | 소유자에게 사용자 메시지를 보내는 비모달 대화상자 관례와 같음 | 없음 | 결과 페이로드가 작으므로 편집본은 대화상자가 소유합니다. |
| C. 멤버 함수 완료와 수명 연결 | `open(this, &WndMain::onQuitAnswer)` | 보통 | 없음 | 없음 | [`ExTimer::init()`](../../libex2/excu/extimer.h#L110-L143)의 수신자·메서드·수명 연결 관례와 같습니다. 람다 캡처가 사라집니다. |
| D. 대화상자가 편집본 소유 | `settings.draft()`로 결과 조회 | 보조 | 없음 | 해당 없음 | B·C와 함께 쓰면 `shared_ptr` 복사본이 필요 없습니다. |
| **E. 완료 통지(`openNotify()`)** | 화면 초기화 때 리스너를 한 번 연결하고 `openNotify(id, request)` 후 `onPopupDone()`의 `switch`에서 결과 처리 | 보통 | 소유자 윈도우가 완료 통지를 받는 비모달 대화상자 관례와 같음 | 없음 | `libexux`에 함수 하나를 더합니다. 통지는 팝업이 닫히는 도중에 실행되므로 연쇄 작업은 B처럼 메시지로 넘깁니다. [13번 글](13_Async_Popup_Completion.md)에서 다룹니다. |

**적합 판정 사유** — A는 호출부를 바꾸지 않고 Win32 `DialogBox()`와 같은 동기 관례를 유지합니다. B·C·D는 C++17과 기존 `WM_APP_*` 메시지, 수신자·멤버 함수 연결 체계만으로 구현할 수 있고, 응답 후 처리가 Main Watch에서 실행되므로 중첩 루프를 만들지 않습니다. E는 `libex2`의 원형을 바꾸지 않고 `libexux`에 함수 하나만 더하며, [시험](13_Async_Popup_Completion.md#8-완료-통지-시험-결과)에서 fb0·X11 구성 모두 통과했습니다.

#### 3.4.3. 실행 흐름

두 권장 방식에서 사용자 목록을 열고 확인하는 순서를 비교합니다. A에서는 `showUserList()`가 ②에서 멈추고 안쪽 루프가 이벤트를 처리합니다. 응답이 오면 같은 함수의 다음 줄에서 저장합니다. B에서는 `showUserList()`가 ②에서 끝납니다. 메인 루프는 다음 반복에서 확인 버튼이 게시한 완료 메시지를 꺼내 `onDialogDone()`에서 저장합니다.

![동기 exec()와 메시지 방식 완료의 실행 순서](img/12-03-modal-sync-message.svg)

[도식 원본](img/12-03-modal-sync-message.svg)

#### 3.4.4. 권장안: 동기 우선, 필요한 곳만 비동기 완료

**기본은 A입니다.** `appdemo2`의 동기 모달은 최대 두 단계(사용자 목록 → 편집)입니다. [호출 깊이 시험](#26-exmodalblock과-exmodalunblock의-호출-깊이)에서는 32단계 동기 호출도 fb0·X11에서 역순으로 정상 복귀했습니다. 다만 스택 사용량은 측정하지 않았습니다. 중첩 루프에서 실제로 문제가 되는 공유 상태는 다음 순서로 보강합니다.

1. **해제 처리** — `modalUnblock()`을 [침입형 `ExModalCtrl` 목록](#35-침입형-exmodalctrl-검토)으로 바꿉니다. 위치와 관계없이 해제한 항목을 O(1)로 빼고, 이미 빠진 항목의 해제는 무시해 당시 API가 보장한 대로 첫 호출만 반영합니다. 원형은 바뀌지 않습니다.
2. **중첩 I/O 보존** — [I/O 보존](#210-중첩-io와-타이머-최적화-비교)을 적용합니다. 레벨 트리거의 재호출과 에지 트리거의 누락이 모두 0건이었습니다. `ppoll`과 Windows 핸들 배열은 별도로 시험합니다.
3. **결과와 회수 순서** — 결과를 복사한 뒤 `collect()`를 실행합니다. [시험 당시 `appdemo`](#253-exdialog와-exmodalblock을-섞어-호출한-시험)처럼 `ExModalCtrl`을 위젯 멤버로 두는 앱에서도 동작을 유지합니다.
4. **예외 후 정리** — 예외로 빠져나간 호출의 코어 대기 항목은 침입형 목록의 RAII 객체가 정리합니다. [예외 시험](#29-중간-취소-시험과-수명-문제)에서 확인한 대로 코어 목록만 비우면 `ExDialog` 세션이 남으므로 세션도 함께 정리합니다.

Windows의 이동·크기 조절 중 처리는 이 보강과 별개입니다. [11번 글의 권장 설계](11_Window_Message_Thread_Design.md#4-적용한-구조)에 따른 두 번째 스레드는 중첩 여부와 관계없이 동작합니다. Window Thread 분리에서는 Main Watch가 메시지 루프와 다른 스레드에 있고, 대기만 보조 스레드에 두는 구성에서는 깨우기 메시지가 가장 안쪽 루프에서도 디스패치되므로 중첩 루프 안에서도 타이머와 I/O가 계속 실행됩니다.

**호출자가 응답을 기다리면 안 되는 팝업에는 E를 먼저 검토합니다.** 화면당 리스너 하나로 결과를 모으고 `libex2`를 바꾸지 않습니다. 완료 후 다음 팝업을 열거나 다른 팝업을 닫는 연쇄 작업이 있으면 리스너가 결과를 복사해 B처럼 메시지로 게시합니다. `openNotify()`를 도입하기 전이거나 `ExDialog`가 아닌 대화상자에는 B를 씁니다.

#### 3.4.5. A의 예제: 호출부는 그대로 두고 해제 처리만 보강

A에서는 앱의 호출부를 바꾸지 않습니다. [`showUserList()`](../../appdemo2/src/view/wndmain.cpp#L681-L701)와 [사용자 편집](../../appdemo2/src/view/wgtuserlistpopup.cpp#L188-L214)의 두 단계 중첩도 현재 코드 그대로입니다.

```cpp
void WndMain::showUserList()
{
    UserProfiles edited = env.users;
    if (!userList.askModal(edited, userEdit)) {   // nested loop until the answer
        return;
    }
    env.users.swap(edited);                       // runs after the answer
    // ... save and status update
}
```

보강은 코어의 [`modalBlock()`과 `modalUnblock()`](../../libex2/extk/exmodal.cpp#L80-L155)에서 [침입형 `ExModalCtrl` 목록](#35-침입형-exmodalctrl-검토)으로 합니다.

**적합 판정 사유** — 침입형 목록은 바깥이나 중간 항목을 해제해도 그 항목만 즉시 O(1)로 빼고, 중복 해제는 연결 여부로 걸러 무시합니다. 콜백 예외로 빠져나갈 때도 RAII 객체가 목록을 정리하고 노드를 할당하지 않습니다. [시험 결과](#354-침입형-목록-시험-결과)에서 바깥 먼저 해제, 중복 해제, 중간 해제, 예외가 모두 정상 처리됐습니다. 이 보강이 들어가면 [`ExDialog::finish()`](../../libex2/exux/exdialog.cpp#L322-L333)가 가장 안쪽이 아닌 대화상자의 요청을 버리지 않고 코어에 넘기도록 바꿀 수 있습니다.

#### 3.4.6. B의 예제: 메시지 방식 완료

**B는 응답을 기다릴 필요가 없는 곳에만 씁니다.** 결과를 쓰지 않는 안내, 빌더의 파일 선택기처럼 오래 열려 있는 대화상자, 응답 전에도 호출자가 계속 진행해야 하는 경우입니다. 완료 처리를 기존 메시지 처리부에 모으면 [`WM_APP_CAPTURE`](../../appdemo2/src/view/wndmain.cpp#L554-L565)와 같은 형태로 읽을 수 있습니다. 아래는 제안 API의 스케치이며 현재 소스에는 없습니다.

```cpp
// Proposal sketch: WM_APP_DIALOG_DONE and open(..., id) do not exist yet.
void WndMain::askQuit()
{
    (void)popup.open(res.s.quit, res.s.popup_quit_message, true, POPUP_QUIT_ASK);
}

int32 WndMain::onDialogDone(const ExMsg& em)
{
    switch (em.wParam) {
        case POPUP_QUIT_ASK:
            if (em.lParam == DIALOG_ACCEPTED) {
                ExQuitMainLoop();
            }
            break;
        case POPUP_SETTINGS:
            applySettings(settings.draft());
            break;
    }
    return Ex_Continue;
}
```

- 대화상자는 세션을 분리하고 포커스를 정리한 뒤 소유자 윈도우에 [`ExPostMessage()`](../../libex2/extk/exmessage.cpp#L209-L217)로 대화상자 번호와 결과를 게시합니다. 수신자의 수명 참조를 함께 넘겨 파괴된 윈도우에는 전달하지 않습니다.
- 완료 처리는 이전 콜백이 복귀한 뒤 Main Watch가 FIFO 순서로 실행합니다. 별도의 후속 작업 큐 없이 [깊이 시험](#26-exmodalblock과-exmodalunblock의-호출-깊이)에서 후속 처리를 큐에 넣은 경로와 같은 효과를 얻습니다.
- [메시지 번호](../../appdemo2/src/message.h#L27-L36)는 앱의 기존 `WM_APP_*` 체계에 추가합니다. 큐가 가득 차 게시에 실패하면 결과를 대화상자에 남기고 다시 시도해야 합니다.
- 같은 대화상자를 동기와 메시지 방식에서 함께 쓰려면 C의 멤버 함수 연결은 선택 사항으로 둡니다. 두 방식의 결과 형식은 [대화상자 결과와 취소](#33-대화상자-결과와-취소)에서 제안한 `Result`를 공유합니다.

메시지 방식의 사용자 목록 → 편집 연쇄는 다음 순서로 진행합니다. 각 단계는 이전 콜백이 복귀한 뒤 메인 루프의 다른 반복에서 실행되므로 호출 프레임이 쌓이지 않습니다.

```text
메뉴 선택      showUserList()    userList.open(env.users, POPUP_USER_LIST) 후 복귀
목록의 편집    editProfile()     userEdit.open(profile, POPUP_USER_EDIT) 후 복귀
편집 확인      확인 버튼         WM_APP_DIALOG_DONE(POPUP_USER_EDIT) 게시
다음 반복      onDialogDone()    userList.applyEdit(userEdit.draft())
목록 확인      확인 버튼         WM_APP_DIALOG_DONE(POPUP_USER_LIST) 게시
다음 반복      onDialogDone()    env.users.swap(userList.draft()) 후 저장
```

#### 3.4.7. C·D의 예제: 멤버 함수 완료와 편집본 소유

람다 대신 이름 있는 멤버 함수를 연결하고, 편집본은 대화상자가 소유합니다. 완료 시점은 B와 같지만 결과 처리가 메시지 `switch`가 아니라 대화상자별 함수로 나뉩니다. 수신자 수명은 [`ExTimer::init()`](../../libex2/excu/extimer.h#L110-L143)처럼 연결할 때 함께 등록하므로 호출부에서 따로 확인하지 않습니다. 아래도 현재 소스에 없는 API의 스케치입니다.

```cpp
// Proposal sketch: open(receiver, method) and draft() do not exist yet.
void WndMain::showSettings()
{
    (void)settings.open(env.ui, this, &WndMain::onSettingsDone);
}

void WndMain::onSettingsDone(ExDialog::Result result)
{
    if (result != ExDialog::Result::Accepted) {
        return;
    }
    const UiSettings previous = env.ui;
    env.ui = settings.draft();
    // ... save, restore previous on failure, and apply
}
```

C·D는 `shared_ptr`과 수명 검사 코드를 없애 완료 콜백의 부수 코드를 줄입니다. 다만 응답 후 코드가 다른 함수에 있다는 점은 B와 같으므로, 가독성 면에서 A를 대신하지는 않습니다.

#### 3.4.8. 완료 처리 방식별 선택 기준

B·C처럼 응답 후 처리를 따로 둘 때는 동작 수와 분기 수에 따라 연결 방식을 고릅니다. [종료 확인](../../appdemo2/src/view/wndmain.cpp#L607-L611)은 승인 후 한 동작만 실행합니다. [사용자 목록 편집](../../appdemo2/src/view/wndmain.cpp#L681-L701)은 편집 결과를 적용한 뒤 저장 실패와 충돌까지 처리합니다. 두 곳에 같은 모양의 람다를 넣으면 사용자 목록 편집에서는 요청 수명·취소·저장·복구 코드가 한 블록에 섞입니다. 선택 기준은 **호출부에서 다음 동작을 알 수 있는지, 승인과 취소가 어디서 갈리는지, 응답까지 살아 있어야 하는 값이 드러나는지**입니다.

| 방식 | 잘 맞는 경우와 한계 |
| --- | --- |
| 짧은 람다 | 캡처가 없고 동작이 하나이면 바로 읽을 수 있습니다. 중첩 호출, 수명 검사, 저장 분기가 붙으면 요청과 응답을 따로 찾기 어려워집니다. |
| 승인 시 실행할 명령 | [기존 `CMD_QUIT` 처리](../../appdemo2/src/view/wndmain.cpp#L566-L571)처럼 동작이 명령으로 이미 정의된 경우에 적합합니다. 대화상자마다 완료 메시지 번호를 추가하면 호출부와 처리부가 멀어집니다. |
| 요청마다 멤버 함수 한 개 연결 | [기존 위젯의 수신자와 멤버 함수 표기](../../libex2/extk/exwidget.h#L330-L353)를 따릅니다. 시작 함수 바로 아래에 결과 처리 함수를 두면 다음 동작을 이름으로 찾을 수 있습니다. 반복해서 열어도 이전 연결이 누적되지 않아야 합니다. |
| 단계별 상태와 `switch` | 여러 응답에 따라 재시도·이전 단계 복귀·롤백이 갈리면 진행 상태를 한 함수에 모읍니다. 한 번 묻고 끝나는 확인에는 오히려 상태와 분기만 늘어납니다. |

**적합 판정 사유** — 네 방식 모두 [현재 C++17 빌드](../../appdemo2/Makefile#L77)와 기존 수신자·멤버 함수·명령 체계만으로 쓸 수 있고, 중단된 작업의 수명과 재개 시점을 따로 관리할 필요가 없습니다. 동작 수와 분기 수에 따라 고르면 됩니다.

#### 3.4.9. 요청 큐로 완료를 전달하는 예제

**앱은 대화상자를 여는 곳에 다음 동작을 명시합니다.** 공통 처리부가 세션별 요청 구분, 수신자 수명, 큐 전달과 중복 방지를 맡습니다. 아래는 C++17 시험 코드의 일부입니다. `DialogRequest`와 `Editor::edit()`은 검토용 예제입니다.

**단순 확인에는 승인 동작만 연결합니다.** `askQuit()`은 열기 성공 여부를 반환하고, `quit()`은 승인했을 때만 호출됩니다.

```cpp
bool askQuit() {
    return request.confirm(popup, this, &ExampleWindow::quit);
}
```

`appdemo2`에서는 [`WgtPopup`의 제목·버튼·초기 포커스 준비](../../appdemo2/src/view/wgtpopup.cpp#L161-L180)를 팝업 안에 두고, 승인 시 기존 `CMD_QUIT` 명령으로 연결할 수 있습니다. 안내만 표시하면 완료 함수를 생략합니다. 거절과 취소에 다른 동작이 필요하면 전체 `Result`를 받는 처리 함수를 연결합니다.

**편집에는 시작 함수와 결과 함수를 나란히 둡니다.** `Edit`은 대상 행, 스크롤 위치와 프로필을 값으로 보관하므로 호출부는 큐나 위젯 수명을 직접 관리하지 않습니다.

```cpp
bool editProfile(std::size_t row, int offset) {
    return editor.edit(request, {row, offset, draft.at(row)},
                       this, &ExampleWindow::onProfileEdited);
}

void onProfileEdited(const Edit& edit) {
    draft.at(edit.row) = edit.value;
    restored = edit.offset;
    ++applied;
}
```

예제의 `restored`와 `applied`는 복원 위치와 적용 횟수를 확인하는 시험 변수입니다. 현재 [사용자 편집기](../../appdemo2/src/view/wgtuseredit.cpp#L476-L482)는 입력 조합을 확정하고 [동기 호출이 복귀한 뒤 이름과 역할을 복사](../../appdemo2/src/view/wgtuseredit.cpp#L735-L748)합니다. 비동기로 바꾸면 이 값을 승인 직전에 요청으로 복사해야 합니다. [목록](../../appdemo2/src/view/wgtuserlistpopup.cpp#L188-L214)은 승인된 편집만 초안에 반영하고 `refreshRows()`로 선택과 스크롤을 복원합니다. 목록 저장과 실패 복구는 `WndMain`에서 별도로 처리합니다.

편집기가 닫힌 뒤 결과를 반영할 때까지 부모 목록의 [삭제·재편집·저장](../../appdemo2/src/view/wgtuserlistpopup.cpp#L237-L253)을 보류합니다. 결과 함수에서 다음 요청을 시작할 수 있도록 먼저 대기 상태를 해제합니다. 취소할 때도 대기 상태를 해제하며, 목록을 닫거나 다시 열면 이전 요청은 무효가 됩니다.

가독성 시험 예제는 기존 `ExDialog::open()`과 `Completion(bool)`을 사용합니다. 재현 스크립트로 Linux 호스트의 fb0·X11 구성에서 기준 소스와 입력 보존 패치 양쪽을 확인했습니다. 시작 실패, 거절, 중복 승인, 첫 포커스에서 즉시 승인, 결과값 보존, 전달 전 재편집 방지, 목록 재개방, 숨김과 수신자 파괴를 검사했습니다. 시험은 큐를 직접 한 건씩 실행하므로 실제 앱의 메시지 전달이나 가독성 자체를 측정하지는 않습니다.

#### 3.4.10. 비동기 팝업의 완료 통지

[개선 방안 비교](#342-개선-방안-비교)의 E는 B·C의 결과 처리부를 화면당 리스너 하나로 모으는 `ExDialog::openNotify()` 제안입니다. 제안 내용과 `appdemo2`의 `openPopup()`에 적용한 예제, 시험 결과는 [13. 비동기 팝업의 완료 조건을 콜백 하나에서 처리하기](13_Async_Popup_Completion.md)에서 다룹니다.

### 3.5. 침입형 ExModalCtrl 검토

`ExModalCtrl`에 `cond`·`prev`·`next`를 두어 대기 항목이 목록 연결을 직접 갖게 하는 방안을 검토했습니다. [ExModalUnblock의 동작 차이](#251-exmodalunblock의-동작과-api-설명의-차이)에서 본 해제 문제를 고치며, 이 구조로 중첩 호출 프레임을 대체할 수 있는지도 함께 확인했습니다.

#### 3.5.1. 이전 ExModalCtrl 구현

초기 커밋 `2ebb6c7`(2020-04)부터 `3942142`(2026-06) 직전까지 `libex/exapp.cpp`의 `ExModalCtrl`은 다음 필드를 가졌습니다. API 주석에 `PtModalUnblock()`이 남아 있어 QNX Photon의 설계를 따른 것으로 보입니다.

```cpp
struct ExModalCtrl {
    uint32          flags;
    void*           result;
    ExThreadCond*   cond;
    ExModalCtrl**   prev;
    ExModalCtrl*    next;
};
```

세 필드는 실제로 쓰이지 않았습니다. `ExModalBlock()`의 본문은 `#if 0 // tbd`로 막혀 있었고, 막힌 코드도 세 필드를 `NULL`로 초기화하기만 했습니다. `ExModalUnblock()`은 종료 표시를 기록하고 메인 스레드를 깨울 뿐 목록을 다루지 않았습니다. 검토 당시 `libex2`에서는 이 필드를 없애고 `std::list<ExModalCtrl*>`를 썼습니다. 현재는 [ExModalCtrl](../../libex2/extk/exmodal.h#L35-L52)의 `previous`가 바깥 호출의 제어 객체를 가리킵니다.

#### 3.5.2. 침입형 목록의 구조

침입형 목록 패치는 `exwatch.h`와 `exwatch.cpp`만 바꿉니다. 공개 원형인 `ExModalBlock()`·`ExModalUnblock()`은 그대로입니다.

- **`prev`·`next`** — `prev`는 자신을 가리키는 링크의 주소(`ExModalCtrl**`)입니다. BSD `LIST_ENTRY`와 같은 방식이라 위치와 관계없이 O(1)로 뺄 수 있고, `prev != nullptr`이면 아직 해제되지 않은 항목입니다. 복사본은 연결되지 않은 상태로 만듭니다.
- **`cond`** — 메인 스레드가 아닌 스레드가 기다릴 때만 설정합니다. Main Watch 잠금은 재귀 뮤텍스여서 조건 변수와 짝지을 수 없으므로 대기자마다 별도의 뮤텍스와 조건 변수를 둡니다. `libex2`에는 아직 조건 변수 클래스가 없어 시제품은 `std::condition_variable`을 썼습니다.
- **`ExModalCtrlList`** — 맨 앞 포인터와 개수만 가진 목록입니다. 노드를 할당하지 않으며 `empty()`·`size()`·`front()`·`push_front()`·`unlink()`·`pop_front()`를 제공합니다.

해제는 목록의 위치와 관계없이 즉시 처리합니다. `modalUnblock()`은 연결되지 않은 항목이면 무시하고, 연결된 항목이면 O(1)로 뺀 뒤 결과와 종료 표시를 기록합니다. 기다리는 쪽이 다른 스레드이면 그 스레드의 조건 변수에 알리고, 메인 스레드이면 Main Watch를 깨웁니다. 코드는 [침입형 목록 패치](#353-침입형-목록-패치)에 있습니다.

`modalBlock()`은 호출한 스레드에 따라 두 경로로 나뉩니다.

- **메인 스레드** — 기존처럼 루프를 실행합니다. 지역 RAII 객체가 복귀할 때 항목을 빼므로 콜백 예외로 빠져나가도 목록에 남지 않습니다. Main Watch가 멈추면 다른 스레드의 대기자를 `nullptr` 결과로 깨웁니다.
- **다른 스레드** — Main Watch의 잠금을 보유하지 않은 스레드가 이 경로를 사용합니다. 잠금을 얻어 항목을 넣고 잠금을 푼 뒤 자신의 조건 변수에서 기다립니다. Main Watch는 중첩되지 않고 그 스레드의 스택이 호출 프레임을 보관합니다. 시제품은 잠금 보유 여부로 스레드를 구분했지만, 실제 적용에서는 메인 스레드 ID와 비교해야 합니다.

형제 대화상자 A → B → C 중 C가 열린 상태에서 B를 해제하면 목록과 호출 스택은 다음과 같이 바뀝니다. 맨 앞이 가장 안쪽입니다. B는 즉시 빠지고, 호출 스택은 여전히 C → B → A 순으로 복귀합니다.

```text
단계                     목록         호출 스택
A, B, C 순으로 열기      [C, B, A]    C → B → A
C 실행 중 B 해제         [C, A]       C → B → A   B에 결과와 종료 표시를 기록
C 해제                   [A]          C 복귀 → B가 종료 표시를 보고 바로 복귀
A 해제                   []           A 복귀
```

작업 스레드가 사용자에게 확인을 요청하면 메인 스레드에는 A의 `modalBlock()` 프레임 하나만 남습니다.

```text
단계                          목록      메인 스레드          작업 스레드
작업 스레드가 W로 대기        [W, A]    A의 루프 하나        조건 변수에서 대기
대화상자 응답, W 해제         [A]       A의 루프 하나        신호를 받고 결과 회수
```

#### 3.5.3. 침입형 목록 패치

침입형 목록 패치의 전문입니다. `534132c` 기준이며, 삭제하기 전에 현재 작업 트리에도 `git apply --check`로 적용되는 것을 확인했습니다. 저장소 소스에는 적용하지 않았습니다. 읽기 쉽도록 파일에 담긴 순서와 달리 헤더를 먼저 싣습니다.

**`extk-1.2/libex2/excu/exwatch.h`** — 제어 객체에 링크와 대기자 포인터를 추가하고 `std::list` 대신 침입형 목록을 정의합니다. 복사 생성자와 대입 연산자는 링크를 복사하지 않아 복사본이 목록에 끼어들지 않습니다.

```diff
diff --git a/libex2/excu/exwatch.h b/libex2/excu/exwatch.h
index 6334366..38cacb8 100644
--- a/libex2/excu/exwatch.h
+++ b/libex2/excu/exwatch.h
@@ -26,15 +26,67 @@
 
 class ExTimer;
 
-// ExModalCtrl - tbd
+// ExModalCtrl
 //
+// The caller owns the control. While ExModalBlock() runs, prev and next link
+// it into the watch list, and cond refers to the waiter of another thread.
+struct ExModalWaiter;
 struct ExModalCtrl {
     uint32          flags;
     void*           result;
-    ExModalCtrl() noexcept : flags(Ex_Continue), result(nullptr) {}
+    ExModalWaiter*  cond;   // set while a thread other than the watch thread waits
+    ExModalCtrl**   prev;   // address of the link to this control, or nullptr
+    ExModalCtrl*    next;
+    ExModalCtrl() noexcept
+        : flags(Ex_Continue), result(nullptr), cond(nullptr), prev(nullptr), next(nullptr) {}
+    ExModalCtrl(const ExModalCtrl& r) noexcept // a copy is never linked
+        : flags(r.flags), result(r.result), cond(nullptr), prev(nullptr), next(nullptr) {}
+    ExModalCtrl& operator=(const ExModalCtrl& r) noexcept {
+        flags = r.flags;
+        result = r.result;
+        return *this;
+    }
+    bool linked() const noexcept { return prev != nullptr; }
 };
 
-typedef std::list<ExModalCtrl*> ExModalCtrlList;
+// Intrusive list of blocked controls, innermost first.
+class ExModalCtrlList {
+    ExModalCtrl*    head;
+    size_t          count;
+public:
+    ExModalCtrlList() noexcept : head(nullptr), count(0U) {}
+    ExModalCtrlList(const ExModalCtrlList&) = delete;
+    ExModalCtrlList& operator=(const ExModalCtrlList&) = delete;
+    bool empty() const noexcept { return head == nullptr; }
+    size_t size() const noexcept { return count; }
+    ExModalCtrl* front() const noexcept { return head; }
+    void push_front(ExModalCtrl* const c) noexcept {
+        c->next = head;
+        if (head != nullptr) {
+            head->prev = &c->next;
+        }
+        head = c;
+        c->prev = &head;
+        count++;
+    }
+    void unlink(ExModalCtrl* const c) noexcept {
+        if (c->prev == nullptr) {
+            return;
+        }
+        *c->prev = c->next;
+        if (c->next != nullptr) {
+            c->next->prev = c->prev;
+        }
+        c->prev = nullptr;
+        c->next = nullptr;
+        count--;
+    }
+    void pop_front() noexcept {
+        if (head != nullptr) {
+            unlink(head);
+        }
+    }
+};
 
 // Watch thread hook proc
 //
@@ -202,6 +254,9 @@ public:
     void* dispatch(ExModalCtrl* const ctrl);
     void* modalBlock(ExModalCtrl* const ctrl);
     void modalUnblock(ExModalCtrl* const ctrl, void* result = nullptr);
+private:
+    void* waitModal(ExModalCtrl* const ctrl);
+    void releaseWaiters();
 public:
     bool ioAdd(uint32 (*f)(void*, const epoll_event*), void* d, const ExOsFd mux_fd, const uint32 events = EPOLLIN | EPOLLERR) { // lambda
         return iomuxmap.add(mux_fd, events, ExNotify(f, d));
```

**`extk-1.2/libex2/excu/exwatch.cpp`** — 다른 스레드의 대기 경로(`ExModalWaiter`, `waitModal()`), Main Watch 정지 시 대기자 해제(`releaseWaiters()`), 예외에도 항목을 빼는 RAII 객체, 위치와 관계없는 즉시 해제를 추가합니다.

```diff
diff --git a/libex2/excu/exwatch.cpp b/libex2/excu/exwatch.cpp
index b4f80cb..f54b44b 100644
--- a/libex2/excu/exwatch.cpp
+++ b/libex2/excu/exwatch.cpp
@@ -6,6 +6,8 @@
 #include "exwatch.h"
 #include "exwproc.h"
 #include "exapp.h"
+#include <condition_variable>
+#include <mutex>
 #ifdef __linux__
 #include <atomic>
 #include <time.h>
@@ -484,11 +486,63 @@ void* ExWatch::dispatch(ExModalCtrl* const ctrl) {
     return ctrl->result;
 }
 
+// A thread that does not run this watch waits here instead of nesting a loop.
+struct ExModalWaiter {
+    std::mutex              lock;
+    std::condition_variable done;
+    bool                    signaled = false;
+    void notify() {
+        // Notify under the lock: the waiter may destroy this object on return.
+        std::lock_guard<std::mutex> guard(lock);
+        signaled = true;
+        done.notify_one();
+    }
+};
+
+void* ExWatch::waitModal(ExModalCtrl* const ctrl) {
+    ExModalWaiter waiter;
+    (void)enter();
+    exassert(ctrl->flags == Ex_Continue && !ctrl->linked());
+    const bool halted = ExIsHalt(getHalt());
+    if (!halted) {
+        ctrl->cond = &waiter;
+        mclist.push_front(ctrl);
+    }
+    (void)leave();
+    if (!halted) {
+        std::unique_lock<std::mutex> guard(waiter.lock);
+        waiter.done.wait(guard, [&waiter] { return waiter.signaled; });
+    }
+    (void)enter();
+    mclist.unlink(ctrl);
+    ctrl->cond = nullptr;
+    void* const result = ctrl->result;
+    (void)leave();
+    return result;
+}
+
+void ExWatch::releaseWaiters() {
+    for (ExModalCtrl* c = mclist.front(); c != nullptr;) {
+        ExModalCtrl* const next = c->next;
+        if (c->cond != nullptr) {
+            modalUnblock(c, nullptr);
+        }
+        c = next;
+    }
+}
+
 void* ExWatch::modalBlock(ExModalCtrl* const ctrl) {
+    if (!mutex.isowner()) {
+        return waitModal(ctrl);
+    }
+    struct Unlink { // also on an exception from a callback
+        ExModalCtrlList& list;
+        ExModalCtrl* const ctrl;
+        ~Unlink() { list.unlink(ctrl); }
+    } unlink{mclist, ctrl};
     int64 waittick = 0L;
+    exassert(ctrl->flags == Ex_Continue && !ctrl->linked());
     mclist.push_front(ctrl);
-    exassert(mutex.isowner());
-    exassert(ctrl->flags == Ex_Continue);
     while (!ExIsHalt(ctrl->flags | getHalt())) {
         // seq-2 : dispatch event
         (void)dispatch(ctrl);
@@ -522,20 +576,29 @@ void* ExWatch::modalBlock(ExModalCtrl* const ctrl) {
         #endif
     }
     void* result = ctrl->result;
-    if (ctrl->flags == Ex_Continue) {
+    if (ctrl->linked()) { // the watch halted
         modalUnblock(ctrl, result);
     }
+    if (ExIsHalt(getHalt())) {
+        releaseWaiters();
+    }
     ExApp::collect(); // invalidate ctrl
     return result;
 }
 
 void ExWatch::modalUnblock(ExModalCtrl* const ctrl, void* result) {
-    exassert(ctrl == mclist.front());
     exassert(mutex.isowner());
+    if (!ctrl->linked()) {
+        return; // only the first call matters
+    }
+    mclist.unlink(ctrl); // O(1) at any depth
     ctrl->flags |= Ex_Halt;
     ctrl->result = result;
-    mclist.pop_front();
-    (void)wakeup();
+    if (ctrl->cond != nullptr) {
+        ctrl->cond->notify();
+    } else {
+        (void)wakeup();
+    }
 }
 
 static ExWatch exWatchDflt("exWatchDflt");
```

대기자를 깨우거나 목록에서 제거할 때는 잠금 순서와 대기자 객체의 수명을 함께 확인해야 합니다.

- `ExModalWaiter::notify()`는 대기자의 뮤텍스를 쥔 채 알립니다. 대기 스레드가 깨어나 복귀하면서 지역 변수인 대기자 객체를 파괴하므로, 잠금 밖에서 알리면 파괴된 조건 변수를 건드릴 수 있습니다.
- `waitModal()`은 Main Watch가 이미 멈췄으면 목록에 넣지 않고 바로 `nullptr`을 반환합니다. 멈춘 뒤에는 `releaseWaiters()`를 호출할 루프가 없기 때문입니다.
- `modalBlock()` 끝의 `linked()` 검사는 기존의 `flags == Ex_Continue` 검사를 대신합니다. 루프가 종료 표시 없이 끝났다면 Main Watch가 멈춘 경우이므로 스스로 해제합니다.
- `Unlink`의 소멸자는 정상 복귀에서도 실행되지만, 이미 해제된 항목은 `prev`가 비어 있어 아무 일도 하지 않습니다.

#### 3.5.4. 침입형 목록 시험 결과

시험 프로그램을 `534132c`의 코어 소스 복사본에서 시나리오별로 3회 실행했고 결과는 매번 같았습니다. 값은 단계 직후의 목록 길이입니다.

| 시나리오 | 변경 전 코드 | 침입형 목록 |
| --- | --- | --- |
| 안쪽 실행 중 바깥 해제 → 안쪽 해제 | 단언 메시지 2회. 바깥 해제 때 안쪽 항목이, 안쪽 해제 때 바깥 항목이 빠집니다. | 1, 0 순으로 줄고 B → A 순으로 정상 복귀합니다. |
| 안쪽 해제를 두 번 호출 | `free(): invalid pointer`로 비정상 종료했습니다(3/3회). | 두 번째 호출을 무시하고 1을 유지합니다. |
| A → B → C 중 C 실행 중 B 해제 | 단언 메시지 2회. B 해제 때 C가, C 해제 때 B가 빠집니다. | B가 즉시 빠져 `[C, A]`가 되고, 복귀 순서 C → B → A를 유지합니다. |
| B의 콜백에서 예외 발생 | A와 B가 모두 복귀했는데 목록에 2개가 남습니다. | 0개입니다. |
| 작업 스레드가 대기 | 지원하지 않아 실행하지 않았습니다. | 메인 스레드가 W를 해제하자 작업 스레드가 결과를 받았습니다. 그동안 메인 스레드의 `modalBlock()` 프레임은 하나였습니다. |
| 작업 스레드 대기 중 Main Watch 정지 | 실행하지 않았습니다. | A와 W가 모두 `nullptr` 결과로 복귀했습니다. |

패치를 적용한 임시 복사본에서 fb0·X11 두 구성 모두 `libexux` 기본 시험을 통과했습니다. 소스 호환 검사도 통과했습니다. x86-64에서 `sizeof(ExModalCtrl)`은 16바이트에서 40바이트로 늘어납니다. Windows 빌드는 시험하지 않았습니다.

#### 3.5.5. 침입형 목록을 채택한 이유

**적합 판정 사유** — 해제한 항목을 위치와 관계없이 즉시 빼므로 목록이 언제나 해제되지 않은 대기만 나타냅니다. 중복 해제는 연결 여부(`prev`)로 구분하고, 예외로 빠져나갈 때는 RAII 객체가 정리하며, 호출마다 노드를 할당하지 않습니다. `cond`를 두면 다른 스레드의 대기도 같은 목록으로 처리할 수 있습니다.

[10번 글의 초기 실험](10_ExListenerList_Intrusive_List_Review.md#75-초기-실험을-취소한-이유)에서 침입형 목록을 되돌린 이유는 이벤트마다 목록을 순회하는 비용이었습니다. `mclist`는 순회하지 않고 맨 앞 삽입과 해제만 하므로 그 이유가 적용되지 않습니다. [중간 삭제 허용 여부](#28-모달-목록의-중간-삭제-허용-여부)의 "동기 대기에서 B만 즉시 삭제" 방식에 따르던 O(깊이) 탐색과 반복자 수명 관리도 사라집니다. 결과는 B의 제어 객체에 남고, B가 복귀할 때 연결 여부로 재해제를 건너뜁니다.

다음 사항은 적용 전에 정리해야 합니다.

- **호환성** — `ExModalCtrlList`가 `std::list`가 아니므로 반복자와 `back()`이 없습니다. 라이브러리와 앱 소스는 `empty()`·`size()`·`front()`만 쓰므로, 패치를 적용한 복사본에서 `libexux`와 `appdemo2`가 그대로 빌드되고 기본 시험을 통과했습니다.
- **수명** — 연결된 `ExModalCtrl`이 해제 전에 파괴되면 목록에 파괴된 객체를 가리키는 포인터가 남습니다. 메인 스레드의 [회수와 지역 객체 정리 순서](#253-exdialog와-exmodalblock을-섞어-호출한-시험)를 확인하고, 다른 스레드의 대기자도 복귀할 때까지 제어 객체를 유지해야 합니다.
- **교착** — 메인 스레드가 대기 중인 작업 스레드를 `join()`하면 그 대기자를 해제할 루프가 없습니다. 시험 프로그램은 잠금을 풀고 Main Watch 정지 후에 합류했습니다.
- **미시험 경로** — Windows 빌드, 다른 스레드에서 호출한 `fini()`, 예외로 중단된 `ExDialog` 세션 정리는 시험하지 않았습니다.

#### 3.5.6. 호출 프레임을 대체할 수 있는지

**메인 스레드에서 호출하면 대체할 수 없습니다.** `ExModalCtrl`은 결과와 종료 표시라는 상태만 보관하고, 호출자의 복귀 주소와 지역 변수는 보관하지 않습니다. `exec()` 다음 줄이 실행되려면 그 프레임이 스택에 남아 있어야 하므로 중첩 루프가 필요합니다. 침입형 목록은 해제 순서와 정리 문제를 고칠 뿐 중첩 자체를 없애지 않습니다.

**다른 스레드에서 호출하면 대체할 수 있습니다.** `cond`로 기다리는 동안 호출 프레임은 그 스레드의 스택에 있고 Main Watch는 한 겹으로 계속 실행됩니다. 작업 스레드가 진행 중에 사용자 확인을 받는 경우가 여기에 해당합니다.

메인 스레드에서 프레임을 없애려면 프레임을 다른 곳에 두어야 합니다. 힙의 후속 함수에 두면 완료 콜백(B·C)이 되고, 다른 스레드에 두면 위의 `cond` 경로가 됩니다. [중첩 호출 프레임 없이 처리하는 방안](#27-중첩-호출-프레임-없이-처리하는-방안)의 분류와 같은 결론입니다.

**권장** — `prev`·`next`는 [권장안](#344-권장안-동기-우선-필요한-곳만-비동기-완료) 1번의 해제 처리를 구현하는 방법으로 채택합니다. 4번 예외 후 정리 가운데 코어 목록 부분도 함께 해결됩니다. `cond`는 작업 스레드에서 사용자 확인을 받는 실제 사용처가 생길 때 추가합니다. 메인 스레드 판별, 수명 규칙, `libex2`의 조건 변수 클래스를 함께 정해야 하기 때문입니다.

### 3.6. 모달 보강의 남은 확인 사항

- 침입형 목록의 메인 스레드 판별을 정리하고 Windows 빌드를 확인해야 합니다.
- 메시지 방식 완료의 게시 실패·윈도우 파괴·재개방을 시험하고 한영 API 문서를 갖춰야 합니다.
- Windows 실기에서 동기 `exec()` 중에 윈도우를 이동하거나 크기를 조절하면서 11번 글의 [두 스레드 구성](11_Window_Message_Thread_Design.md#4-적용한-구조)이 타이머와 I/O를 계속 처리하는지 확인해야 합니다.
- 동기 중첩 단계별 스택 사용량을 측정해야 합니다.

### 3.7. 적용 순서와 채택 기준

1. **입력 상태 보존부터 적용합니다.** `libexux`에서 중간 취소 시 포커스·캡처 보존을 먼저 검증합니다. 이어서 `Result`와 `cancel()`을 도입하되, `bool` 콜백과 겹치는 오버로드를 두지 않고 호출부·한영 API·예제를 함께 갱신합니다. 동기 `exec()`는 그대로 두고 [침입형 `ExModalCtrl` 목록](#35-침입형-exmodalctrl-검토)과 [I/O 보존](#210-중첩-io와-타이머-최적화-비교)으로 중첩 루프를 보강합니다. 비동기 전환은 결과를 쓰지 않는 앱 정보처럼 호출자가 기다릴 필요가 없는 곳만 시험합니다. 완료 함수의 연쇄 호출, 즉시 응답, 중간 취소와 재개방을 조합해 호출 깊이와 결과 전달 횟수를 확인합니다.
2. **공통 루프를 검증합니다.** 미전달 I/O 보존과 `flush()`·`collect()` 후 대기 시간 재계산을 각각 적용해 콜백 순서와 기존 소스 호환성을 확인합니다. 예외·부모 파괴·재개방·다중 윈도우·동기와 비동기 혼용에서 남은 세션이나 이중 해제가 없어야 합니다. 직접 호출한 `ExModalBlock()`과 `exec()`를 섞어 쓰는 경로는 침입형 목록을 적용한 뒤 [혼용 시험](#253-exdialog와-exmodalblock을-섞어-호출한-시험)으로 확인합니다.

Windows 실기와 Linux 보드에서 확인할 항목은 11번 글의 [실제 환경 검증과 채택 기준](11_Window_Message_Thread_Design.md#33-실제-환경-검증과-채택-기준)에 정리했습니다. 위 보강과 새 API를 제품에 반영할지는 아직 정하지 않았습니다.

[qtloop]: https://github.com/qt/qtbase/blob/v6.8.3/src/corelib/kernel/qeventloop.cpp#L129-L189
[wpf]: https://github.com/dotnet/wpf/blob/v9.0.0/src/Microsoft.DotNet.Wpf/src/WindowsBase/System/Windows/Threading/Dispatcher.cs#L2101-L2149
[qnx]: https://www.qnx.com/developers/docs/6.5.0SP1.update/com.qnx.doc.photon_lib_ref/pt/ptmodalblock.html
[qtdialog]: https://doc.qt.io/qt-6/qdialog.html#exec
[photonUnblock]: https://www.qnx.com/developers/docs/6.5.0SP1.update/com.qnx.doc.photon_lib_ref/pt/ptmodalunblock.html
[photonDialog]: https://www.qnx.com/developers/docs/6.5.0SP1.update/com.qnx.doc.photon_prog_guide/window_mgmt.html#MODALDIALOGS
[photonThread]: https://www.qnx.com/developers/docs/6.5.0SP1.update/com.qnx.doc.photon_prog_guide/lengthy.html#ModalThreadOperations
[qtExit]: https://github.com/qt/qtbase/blob/v6.8.3/src/corelib/kernel/qeventloop.cpp#L252-L262
[qtDialogImpl]: https://github.com/qt/qtbase/blob/v6.8.3/src/widgets/dialogs/qdialog.cpp#L539-L589
[wpfShow]: https://github.com/dotnet/wpf/blob/v9.0.0/src/Microsoft.DotNet.Wpf/src/PresentationFramework/System/Windows/Window.cs#L5581-L5603
[wpfHide]: https://github.com/dotnet/wpf/blob/v9.0.0/src/Microsoft.DotNet.Wpf/src/PresentationFramework/System/Windows/Window.cs#L4429-L4461
[wpfContinue]: https://github.com/dotnet/wpf/blob/v9.0.0/src/Microsoft.DotNet.Wpf/src/WindowsBase/System/Windows/Threading/DispatcherFrame.cs#L22-L89
[wpfPush]: https://github.com/dotnet/wpf/blob/v9.0.0/src/Microsoft.DotNet.Wpf/src/WindowsBase/System/Windows/Threading/Dispatcher.cs#L313-L351
[fxApi]: https://openjfx.io/javadoc/21/javafx.graphics/javafx/application/Platform.html#exitNestedEventLoop(java.lang.Object,java.lang.Object)
[fxKey]: https://github.com/openjdk/jfx/blob/21%2B31/modules/javafx.graphics/src/main/java/com/sun/javafx/tk/quantum/QuantumToolkit.java#L629-L672
[fxLoop]: https://github.com/openjdk/jfx/blob/21%2B31/modules/javafx.graphics/src/main/java/com/sun/glass/ui/EventLoop.java#L98-L168
[gtkRun]: https://github.com/GNOME/gtk/blob/3.24.49/gtk/gtkdialog.c#L1352-L1420
[gtkResponse]: https://github.com/GNOME/gtk/blob/3.24.49/gtk/gtkdialog.c#L1240-L1275
[glibQuit]: https://github.com/GNOME/glib/blob/2.84.4/glib/gmain.c#L4514-L4550
[glibMain]: https://docs.gtk.org/glib/main-loop.html
[glibSource]: https://docs.gtk.org/glib/method.Source.set_can_recurse.html
[gtk4Migration]: https://docs.gtk.org/gtk4/migrating-3to4.html#stop-using-blocking-dialog-functions
[winDialog]: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-dialogboxparamw
[winEnd]: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-enddialog
[winQuit]: https://devblogs.microsoft.com/oldnewthing/20050401-00/?p=35993
[awtLoop]: https://docs.oracle.com/en/java/javase/21/docs/api/java.desktop/java/awt/SecondaryLoop.html
[appkitRun]: https://developer.apple.com/documentation/appkit/nsapplication/runmodal(for:)
[appkitStep]: https://developer.apple.com/documentation/appkit/nsapplication/runmodalsession(_:)
