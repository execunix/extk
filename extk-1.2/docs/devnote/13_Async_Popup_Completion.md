# 비동기 팝업의 완료 조건을 콜백 하나에서 처리하기

[English](en/13_Async_Popup_Completion.md)

[개발 노트 목록](README.md) · [12. 모달 대화상자의 중첩 루프 보강과 완료 처리](12_Sync_Popup_Nested_Loop_Design.md) · [ExDialog API](../refdoc/ko/api/ExDialog.md#open) · [ExCbInfo](../refdoc/ko/api/ExCallback.md#excbinfo)

2026-12-24 · `dev-test`의 `534132c`를 기준으로 비동기 완료 통지를 비교한 시험 기록입니다.

> **현재 API와의 차이** · `openNotify()`, `CbCompleted`와 `Reply`는 이 글의 시험 패치에만 있습니다. 현재 [`ExDialog::open()`과 `openInline()`](../refdoc/ko/api/ExDialog.md#open)은 시작 여부를 반환합니다. 시작하지 못하면 완료 함수를 호출하지 않습니다. 시작하면 [세션을 분리하고 포커스 복원을 시도한 뒤](../../libex2/exux/exdialog.cpp#L139-L178) 등록한 완료 함수를 한 번 호출합니다. 인자는 승인하면 `true`, 거절하거나 응답 전에 숨기거나 파기하면 `false`입니다. 완료 함수가 참조하는 수신자의 수명은 앱이 확인합니다.

시험 코드와 패치, 실행 기록은 임시 디렉터리 `wip/main-watch/`에 두었다가 삭제했습니다. 본문의 시험 결과는 삭제 전에 기록한 값입니다.

시험 화면에서 설정을 편집하다가 종료 확인 팝업을 엽니다. 종료를 거절하면 설정으로 돌아갑니다. 이어서 설정을 승인하면 한 번만 저장합니다. 두 응답을 한 함수에서 처리하려면 **화면을 초기화할 때 리스너를 한 번 연결하고 `ExDialog`가 `ExCbInfo`로 팝업 ID와 결과를 직접 알리도록** 설계하는 편이 좋습니다.

동기 `exec()`의 등록과 복귀 순서는 [12번 글](12_Sync_Popup_Nested_Loop_Design.md)에서 다룹니다. 이 글의 시험 코드는 당시의 `connect()`를 씁니다. 현재 위젯 리스너에는 [ExWidget::link()](../refdoc/ko/api/ExWidget.md#link)를 쓰고, 비동기 대화상자의 완료 함수는 [ExDialog::open()](../refdoc/ko/api/ExDialog.md#open)에 전달합니다.

---
## 1. 완료 통지는 ExDialog가 맡고 다음 동작은 화면이 정합니다

현재 [`WndMain::openPopup()`](../../appdemo2/src/view/wndmain.cpp#L592-L624)은 종료 확인과 설정을 동기식으로 처리합니다. `askModal()`이 돌아오면 호출한 자리에서 다음 동작을 정합니다. 비동기식으로 바꾸면 응답이 오는 시점에 어떤 팝업을 열었는지 알아야 합니다.

제안한 방식에서는 설정을 열 때 `settings.openNotify(POPUP_SETTINGS, ++serial)`만 호출합니다. `ExDialog`는 열 때 받은 두 값을 세션에 보관합니다. 닫힐 때는 완료 사유를 더해 대화상자를 소유한 `ExWindow`에 알립니다. `libextk`는 앱이 정한 팝업 ID를 그대로 돌려주므로 앱의 `message.h`를 참조할 필요가 없습니다.

| 호출 방법 | 호출부가 받는 값 | 완료를 처리하는 곳 |
| --- | --- | --- |
| 기존 [`exec()`](../../libex2/exux/exdialog.cpp#L298-L316) | 중첩 이벤트 루프를 마치고 승인 여부를 반환합니다. | 호출한 함수에서 반환값으로 분기합니다. |
| 기존 [`open(initialFocus, completed)`](../../libex2/exux/exdialog.h#L50-L52) | 시작 여부를 반환합니다. | 요청마다 지정한 `Completion(bool)`이 승인 여부를 받습니다. |
| 제안 `openNotify(id, request, initialFocus)` | 시작 여부를 반환합니다. `initialFocus`의 기본값은 `nullptr`입니다. | 화면에 한 번 연결한 `onPopupDone()`이 ID, 요청 번호, 완료 사유를 받습니다. |

**완료 통지를 한곳에 모으는 이유** — `openNotify()`에서는 `ExDialog`가 팝업을 열 때 받은 ID와 요청 번호를 직접 알립니다. 따라서 앱이 `open()`을 호출할 때마다 람다를 작성해 수신자 수명을 확인하고 앱의 [`Ex_CbPopupClose`](../../appdemo2/src/message.h#L43-L46) 같은 통지로 변환할 필요가 없습니다. `Completion(bool)`의 `false`와 달리 `Result`가 사용자의 거절과 팝업이 사라진 경우를 구분합니다.

시험 패치는 `ExDialog`에 다음 공개 API를 추가합니다.

```cpp
static constexpr uint32 CbCompleted = Ex_CbUser + 0x22U;
enum class Result { Accepted, Rejected, Cancelled };
struct Reply {
    uint64 request;
    Result result;
};
bool openNotify(uint32 id, uint64 request, ExWidget* initialFocus = nullptr);
```

![종료 확인과 설정 변경을 한 콜백에서 처리하고 승인된 요청만 ID별로 분기하는 흐름](img/13-01-popup-completion.svg)

[도식 원본](img/13-01-popup-completion.svg)

---
## 2. ExCbInfo로 완료 조건을 분기하는 C++17 예제

아래 시험용 화면은 종료 확인과 설정 변경에 같은 리스너를 사용합니다. `openPopup()`은 어떤 대화상자를 열지 정합니다. `onPopupDone()`은 모든 응답을 기록하고, 승인된 요청에 한해 팝업 ID로 분기합니다. 실제 종료와 설정 저장은 각각 `exits`와 `saves`를 늘리는 동작으로 대신했습니다.

```cpp
using Result = ExDialog::Result;

struct Answer {
    uint32 id;
    uint64 request;
    Result result;
};

class Screen : public ExWindow {
public:
    ExDialog popup, settings;
    uint64 serial = 0;
    unsigned exits = 0, saves = 0;
    std::vector<Answer> answers;

    Screen() {
        init("screen", 320, 240);
        popup.initDialog(this, "quit");
        settings.initDialog(this, "settings");
        const auto link = connect(this, &Screen::onPopupDone, ExDialog::CbCompleted);
        assert(link.connected());
    }

    bool openPopup(const uint32 id) {
        switch (id) {
            case POPUP_QUIT_ASK: return popup.openNotify(id, ++serial);
            case POPUP_SETTINGS: return settings.openNotify(id, ++serial);
            default: return false;
        }
    }

    uint32 onPopupDone(ExWidget* sender, ExCbInfo* info) {
        assert(sender == this && info->type == ExDialog::CbCompleted);
        assert(!info->exmsg && info->data);
        const auto& reply = *static_cast<const ExDialog::Reply*>(info->data);
        answers.push_back({info->subtype, reply.request, reply.result});
        if (reply.result != Result::Accepted) return Ex_Continue;
        switch (info->subtype) {
            case POPUP_QUIT_ASK: ++exits; break;
            case POPUP_SETTINGS: ++saves; break;
        }
        return Ex_Continue;
    }
};
```

[`ExCbInfo`](../../libex2/excu/excallback.h#L22-L30)의 기존 필드만으로 필요한 값을 전달할 수 있습니다. [`ExListView`의 선택 통지](../../libex2/exux/exlistview.cpp#L386-L395)처럼 이벤트 종류(`type`)는 고정하고 세부 값은 `subtype`과 `data`로 전달합니다.

| 매개변수 | 예제에서 전달하는 값 | 완료 함수에서의 의미 |
| --- | --- | --- |
| `sender` | `Screen` 객체를 가리키는 `this` | 리스너를 호출한 소유 `ExWindow`입니다. 팝업이 이미 파괴됐어도 남은 화면에서 취소를 처리할 수 있습니다. |
| `info->type` | `ExDialog::CbCompleted` | 이 값으로 대화상자의 완료 통지를 식별합니다. |
| `info->subtype` | [`POPUP_QUIT_ASK` 또는 `POPUP_SETTINGS`](../../appdemo2/src/message.h#L34-L41) | 어떤 팝업이 끝났는지 구분합니다. |
| `info->data` | `ExDialog::Reply`를 가리키는 포인터 | `request`는 열 때 지정한 요청 번호이고 `result`는 `Accepted`, `Rejected`, `Cancelled` 중 하나입니다. |
| `info->exmsg` | `nullptr` | 숨김과 파괴로도 완료되므로 입력 메시지에 의존하지 않습니다. |

**반환값은 용도별로 구분합니다.** `openNotify()`가 `true`를 반환하면 요청을 시작했다는 뜻입니다. 승인 여부는 `reply.result`에서 읽습니다. 리스너는 다음 응답도 받기 위해 `Ex_Continue`를 반환합니다. 승인 여부를 그대로 반환하면 `true`가 [`Ex_Remove`와 같은 값](../../libex2/excu/extypes.h#L58-L64)이어서 [리스너가 제거됩니다](../../libex2/excu/excallback.cpp#L259-L279).

**콜백에서 필요한 값만 복사합니다.** `info`와 `info->data`가 가리키는 `reply`는 `invokeListener()`가 실행되는 동안에만 유효합니다. 예제의 `answers`에는 ID와 요청 번호, 결과를 값으로 남깁니다. `ExCbInfo`만 복사하면 `data`에 지역 변수의 주소가 남습니다.

---
## 3. 중첩 요청과 즉시 완료를 구별하는 방법

중첩 시험에서는 설정을 먼저 열고 그 위에 종료 확인을 엽니다. 2번 종료 요청을 거절해도 1번 설정 요청은 여전히 유효합니다. 가장 최근에 발급한 번호와 같은 응답만 받으면 1번 설정을 저장할 수 없습니다. 현재 `appdemo2`의 `openPopup()`은 이미 활성 대화상자가 있으면 요청을 막으므로 이 순서는 별도 시험 화면에서 재현했습니다.

![설정 1번과 종료 확인 2번을 차례로 열고 2번을 거절한 뒤 1번을 승인하는 순서](img/13-02-nested-requests.svg)

[도식 원본](img/13-02-nested-requests.svg)

**팝업 ID는 작업의 종류를 구분하고 요청 번호는 한 번의 열기 시도를 식별합니다.** 예제에서는 화면의 모든 팝업이 `serial`을 공유하므로 실패한 시도도 번호를 하나 사용합니다. 앱에서 요청별 편집본을 관리할 때는 다음 순서로 처리합니다.

1. `openNotify()`를 호출하기 전에 요청 번호를 배정하고 그 번호로 편집본을 보관합니다.
2. 시작에 실패하면 방금 준비한 요청만 지웁니다. 이미 열려 있는 같은 ID의 요청은 그대로 둡니다.
3. 완료 함수에서 `reply.request`로 편집본을 찾고 ID까지 확인합니다. 이미 무효화한 요청이면 건너뜁니다. 유효한 요청은 목록에서 먼저 꺼낸 뒤 저장하거나 버립니다.

이 순서가 필요한 이유는 [첫 포커스를 전달하는 도중](../../libex2/exux/exdialog.cpp#L270-L296)에 응답이 올 수 있기 때문입니다. 재진입 시험에서는 첫 요청을 포커스 콜백에서 승인하고 완료 처리 중에 같은 팝업을 다시 엽니다. 첫 `openNotify()`가 반환될 때는 이미 두 번째 요청이 진행 중입니다. 반환 직후 첫 요청을 대기 상태로 기록하면 끝난 요청이 되살아납니다.

---
## 4. 완료 콜백 순서도(Flowchart)

[`exDismiss()`](../../libex2/exux/exdialog.cpp#L139-L167)는 끝난 세션을 목록에서 먼저 빼고 포커스 복원을 시도합니다. 그 과정에서 새 팝업이 열리거나 소유 `ExWindow`가 파괴될 수 있습니다. 시험 패치에서는 분리한 세션 `s`에서 요청 값을 읽습니다. 새 팝업의 요청과 섞이지 않게 하려는 것입니다. 통지 직전에는 수신자가 살아 있는지 다시 확인합니다.

```cpp
if (s.notifyId) {
    if (!s.windowAlive.expired()) {
        using Result = ExDialog::Result;
        const auto outcome = s.cancelled ? Result::Cancelled :
                             accepted ? Result::Accepted : Result::Rejected;
        ExDialog::Reply reply{s.request, outcome};
        ExCbInfo info(ExDialog::CbCompleted, *s.notifyId, nullptr, &reply);
        (void)s.window->invokeListener(info.type, &info);
    }
} else if (s.completed) {
    s.completed(accepted);
}
```

![세션 정리 후 수신자 수명을 확인하고 응답을 기록한 뒤 승인된 팝업별로 종료와 설정 저장 횟수를 늘리는 순서도](img/13-03-completion-flowchart.svg)

[순서도 원본](img/13-03-completion-flowchart.svg)

`openNotify()`는 사용자 응답을 기다리는 중첩 루프를 만들지 않습니다. 다만 완료 시점에는 [`invokeListener()`](../../libex2/extk/exwidget.h#L380-L387)가 리스너를 직접 호출합니다. 다음 팝업도 곧바로 닫히면 콜백 호출이 중첩될 수 있습니다. 이런 연쇄 처리를 끊어야 할 때는 [지연 전달 예제](#7-appdemo2에-적용한-예제-openpopup과-onpopupdone)처럼 리스너가 값만 복사해 게시하고 후속 작업을 GUI 루프에 맡길 수 있습니다. 이때는 결과와 편집본을 복사하고 실행 시점에 수신자의 수명과 요청의 유효성을 다시 확인합니다.

---
## 5. 승인과 거절, 화면이 사라진 경우의 처리

사용자가 **취소** 버튼을 누르면 설정 팝업은 `reject()`를 호출합니다. 이때 결과는 `Rejected`입니다. `Cancelled`는 응답을 받기 전에 프로그램이 팝업을 숨기거나 파괴한 경우에 씁니다. [12번 글의 결과 구분](12_Sync_Popup_Nested_Loop_Design.md#33-대화상자-결과와-취소)을 비동기 통지에 적용했습니다.

| 상황 | 제안한 통지 | 설정 화면에서 할 일 |
| --- | --- | --- |
| 저장 버튼으로 `accept()` 호출 | `Accepted` | 승인 시점의 편집본으로 저장을 시도합니다. |
| 취소 버튼 또는 Esc로 `reject()` 호출 | `Rejected` | 편집본을 버리고 이전 화면으로 돌아갑니다. |
| 응답 전에 팝업을 [숨김](../../libex2/exux/exdialog.cpp#L197-L206) 또는 [파괴](../../libex2/exux/exdialog.cpp#L331-L337) | 소유 `ExWindow`가 살아 있으면 `Cancelled` | 요청만 정리합니다. 닫힌 위젯에서 값을 읽지 않습니다. |
| 소유 `ExWindow`까지 파괴 | 통지 생략 | 화면이 소유한 편집본도 함께 정리합니다. |
| 열기 실패 | `false` 반환, 통지 없음 | 호출부가 실패한 요청만 정리합니다. |

거절과 취소에 같은 동작을 하면 [2장의 C++17 예제](#2-excbinfo로-완료-조건을-분기하는-c17-예제)처럼 결과부터 검사합니다. 팝업마다 거절 후 동작이 다르면 `switch (info->subtype)`을 먼저 두고 각 분기에서 `reply.result`를 확인합니다. 두 경우 모두 완료 함수에서는 다음 작업을 고르고, 파일 저장이나 오류 복구는 기능별 함수에서 처리합니다.

---
## 6. 설정 변경의 사용자 활동 다이어그램(User Activity Diagram)

그림은 현재 `appdemo2`의 동기식 [설정 팝업](../../appdemo2/src/view/wgtsettings.cpp#L88-L123)과 [메인 윈도우의 저장 처리](../../appdemo2/src/view/wndmain.cpp#L708-L734)를 보여 줍니다. [Esc](../../libex2/exux/exdialog.cpp#L373-L376)로 닫으면 기존 설정을 유지합니다. 저장을 선택하면 파일 저장에 성공한 경우에만 새 스킨과 언어를 적용합니다.

![사용자와 설정 팝업, 메인 윈도우가 설정 변경을 처리하고 취소, 저장 성공, 저장 실패에 따라 각기 다른 결과를 표시하는 활동 다이어그램](img/13-04-settings-user-activity.svg)

[사용자 활동 다이어그램 원본](img/13-04-settings-user-activity.svg)

**사용자가 승인해도 저장에 실패할 수 있습니다.** [`WgtSettings::askModal()`](../../appdemo2/src/view/wgtsettings.cpp#L163-L186)은 `exec(gWatchGui, …)`에서 승인받으면 선택한 값을 편집본에 복사합니다. [`saveEnv()`](../../appdemo2/src/env.cpp#L598-L660)는 변경 내용을 저장할 때 잠금을 잡고 최신 파일을 다시 읽습니다. [`showSettings()`](../../appdemo2/src/view/wndmain.cpp#L709-L735)는 `EnvSaveResult::Saved`일 때만 화면에 적용하고 실패하면 이전 설정을 복원합니다. 비동기로 바꾸면 포커스를 복원하면서 같은 팝업이 다시 열릴 수 있으므로 `accept()` 전에 선택값을 요청별 편집본에 복사해야 합니다.

사용자 목록에 적용할 때는 통지를 받는 곳부터 정해야 합니다. [`POPUP_USER_EDIT`](../../appdemo2/src/view/wndmain.cpp#L614-L616)는 이름과 달리 사용자 목록을 엽니다. 개별 사용자의 편집 결과는 목록에서 처리하고, 메인 윈도우는 목록 전체를 승인했을 때 [저장과 충돌 처리](../../appdemo2/src/view/wndmain.cpp#L680-L700)를 맡는 편이 자연스럽습니다. 그러나 시험 패치는 통지를 항상 소유 `ExWindow`에 보내므로 [목록이 연 편집기](../../appdemo2/src/view/wgtuserlistpopup.cpp#L187-L212)의 완료도 `WndMain`의 리스너에 도착합니다. 보완 방안은 [검토 의견](#9-완료-통지-검토-의견)에 정리했습니다.

---
## 7. appdemo2에 적용한 예제: `openPopup()`과 `onPopupDone()`

[1장의 흐름도](#1-완료-통지는-exdialog가-맡고-다음-동작은-화면이-정합니다)처럼 12번 글의 [B·C 방안](12_Sync_Popup_Nested_Loop_Design.md#342-개선-방안-비교)에서 쓰는 결과 처리부를 **화면당 리스너 하나로 모읍니다**. 팝업은 사용자 입력을 가로막는 모달로 남지만, 호출부는 응답을 기다리지 않고 반환합니다. 여는 곳인 `openPopup()`은 팝업 ID와 요청 번호를 넘기고, `ExDialog`는 닫힐 때 그 두 값과 결과를 [`ExCbInfo`](../../libex2/excu/excallback.h#L22-L30)에 담아 소유 `ExWindow`의 `CbCompleted` 리스너에 알립니다. `openPopup()`과 `onPopupDone()`을 위아래에 두면 같은 ID 목록을 나란히 비교할 수 있습니다.

아래는 [`appdemo2`의 `WndMain::openPopup()`](../../appdemo2/src/view/wndmain.cpp#L592-L624)을 이 방식으로 바꾼 스케치입니다. `openNotify()`, `CbCompleted`, `Result`, `Reply`는 이 글의 `libextk` 시험 패치에만 있습니다. 앱 쪽에서는 `askModal()`에서 `exec()` 앞의 준비 부분을 `prepare()`로 떼어 낸다고 가정합니다. 선언과 리스너 매개변수는 [2장의 C++17 예제](#2-excbinfo로-완료-조건을-분기하는-c17-예제)와 같습니다.

```cpp
// Sketch: openNotify(), CbCompleted, Result, and Reply come from the libextk
// test patch of this article. prepare() is the setup part of askModal().
//
// The constructor connects the listener once:
//     (void)connect(this, &WndMain::onPopupDone, ExDialog::CbCompleted);
uint32 WndMain::openPopup(const uint32 popupId)
{
    if (ExDialog::active(*this)) {
        return Ex_Break;
    }
    pageWidgets.stopInputFilter();
    const uint64 request = ++popupSerial;      // before opening: it may complete at once
    switch (popupId) {
        case POPUP_QUIT_ASK:
            popup.prepare(res.s.quit, res.s.popup_quit_message, true);
            (void)popup.openNotify(popupId, request);
            break;
        case POPUP_SETTINGS:
            settingsDrafts[request] = env.ui;  // the popup writes its choice here before accept()
            settings.prepare(&settingsDrafts[request]);
            if (!settings.openNotify(popupId, request)) {
                settingsDrafts.erase(request);
            }
            break;
        default:
            return Ex_Continue;
    }
    return Ex_Break;                           // no nested loop
}

uint32 WndMain::onPopupDone(ExWidget*, ExCbInfo* info)
{
    const auto& reply = *static_cast<const ExDialog::Reply*>(info->data);
    handlePopupDone(info->subtype, reply);
    return Ex_Continue;                        // true would equal Ex_Remove
}

void WndMain::handlePopupDone(const uint32 id, const ExDialog::Reply& reply)
{
    using Result = ExDialog::Result;
    switch (id) {
        case POPUP_QUIT_ASK:
            if (reply.result == Result::Accepted) {
                ExQuitMainLoop();
            }
            break;
        case POPUP_SETTINGS: {
            const auto draft = settingsDrafts.find(reply.request);
            if (draft == settingsDrafts.end()) {
                break;                         // already invalidated
            }
            const UiSettings edited = draft->second;
            settingsDrafts.erase(draft);       // take it out before saving
            if (reply.result == Result::Accepted) {
                saveAndApplySettings(edited);  // the code after askModal() in showSettings()
            }
            break;
        }
    }
}
```

- **요청 번호는 열기 전에 배정합니다.** 첫 포커스를 받은 위젯이 곧바로 승인하면 [`openNotify()`가 반환되기 전에](../../libex2/exux/exdialog.cpp#L270-L296) 완료될 수 있습니다. 시작에 실패하면 방금 준비한 편집본만 지웁니다.
- **편집본은 요청 번호로 화면이 보관합니다.** 지역 변수를 람다에 캡처하지 않으므로 `shared_ptr`이 필요 없고, 같은 팝업을 다시 열어도 이전 응답과 섞이지 않습니다. 승인 후 저장과 적용은 현재 [`showSettings()`](../../appdemo2/src/view/wndmain.cpp#L708-L734)에서 `askModal()` 다음에 있는 코드를 옮긴 함수입니다.
- **리스너는 `Ex_Continue`를 반환합니다.** 승인 여부를 그대로 반환하면 `true`가 `Ex_Remove`와 같은 값이어서 다음 통지부터 리스너가 빠집니다.
- **`Rejected`와 `Cancelled`를 구별합니다.** 사용자의 취소 버튼과 Esc는 `Rejected`이고, 응답 전에 프로그램이 팝업을 숨기거나 파괴하면 `Cancelled`입니다. 위 예제는 두 경우 모두 편집본만 버립니다.

`openNotify()`의 통지는 [`exDismiss()`](../../libex2/exux/exdialog.cpp#L139-L167) 안에서 직접 호출되므로 `onPopupDone()`은 팝업이 닫히는 도중에 실행됩니다. 승인 후 다음 팝업을 열거나 다른 팝업을 닫는 연쇄 작업이 있으면 [완료 호출이 다시 중첩](12_Sync_Popup_Nested_Loop_Design.md#26-exmodalblock과-exmodalunblock의-호출-깊이)될 수 있습니다. 이럴 때는 리스너가 값만 복사해 기존 [`ExPostMessage(em, receiver)`](../../libex2/extk/exmessage.h#L334-L335)로 게시하고, GUI 스레드에서 `exWatchDisp`가 그 메시지를 꺼낼 때 `handlePopupDone()`을 호출하게 합니다. 12번 글의 [메시지 방식 완료(B)](12_Sync_Popup_Nested_Loop_Design.md#346-b의-예제-메시지-방식-완료)와 같은 실행 시점을 얻습니다. `WM_APP_POPUP_DONE`은 앱의 [`WM_APP_*` 목록](../../appdemo2/src/message.h#L25-L32)에 추가할 번호입니다.

```cpp
// Deferred variant: the listener posts a copy, and the work runs on a later pass.
uint32 WndMain::onPopupDone(ExWidget*, ExCbInfo* info)
{
    const auto& reply = *static_cast<const ExDialog::Reply*>(info->data);
    const ExMsg em(getHwnd(), WM_APP_POPUP_DONE, info->subtype,
                   int64((reply.request << 2) | static_cast<uint64>(reply.result)));
    if (!ExPostMessage(em, lifetime())) {
        handlePopupDone(info->subtype, reply); // the queue is full: finish now
    }
    return Ex_Continue;
}

// WndMain::onHandler()
if (em->message == WM_APP_POPUP_DONE) {
    const ExDialog::Reply reply{uint64(em->lParam) >> 2,
                                static_cast<ExDialog::Result>(em->lParam & 3)};
    handlePopupDone(em->wParam, reply);
    return Ex_Break;
}
```

설정 팝업을 열고 저장할 때까지의 순서는 다음과 같습니다. 직접 통지는 ④에서 `accept()`가 복귀하기 전에 저장을 마치고, 지연 전달은 ④에서 게시만 한 뒤 ⑤에서 저장합니다. 두 경우 모두 ②에서 `openPopup()`이 반환되므로 응답을 기다리는 동안 호출 프레임과 중첩 루프가 남지 않습니다.

```text
① 메뉴 선택        WM_APP_SHOW(POPUP_SETTINGS)   onHandler() -> openPopup()
② openPopup()      settings.openNotify(id, n)     Ex_Break 반환, GUI 루프로 복귀
③ 사용자 입력      GUI 루프                       팝업이 입력을 받고 아래 위젯은 입력을 받지 않음
④ 저장 버튼        settings.accept()              직접: onPopupDone() 실행 / 지연: WM_APP_POPUP_DONE 게시
⑤ 후속 전달        onHandler()                    지연: handlePopupDone() -> saveAndApplySettings()
```

다음 표의 A·B·E는 12번 글의 [개선 방안 비교](12_Sync_Popup_Nested_Loop_Design.md#342-개선-방안-비교)에서 쓴 이름입니다. 이 글의 방식은 E에 해당합니다.

| 비교 항목 | A. 동기 `askModal()` | E. 비동기 팝업 (`openNotify()`) | B. 메시지 방식 완료 |
| --- | --- | --- | --- |
| 응답 후 코드의 위치 | 같은 함수의 다음 줄 | `handlePopupDone()`의 `case` | `onDialogDone()`의 `case` |
| 응답을 기다리는 동안 | 호출 프레임과 중첩 루프가 남음 | 남지 않음 | 남지 않음 |
| 완료 처리 시점 | `exec()` 복귀 직후 | 직접: 닫히는 도중 / 지연: 다음 반복 | 다음 반복 |
| 편집본 | 지역 변수 | 요청 번호별로 화면이 보관 | 팝업이 소유 |
| 필요한 변경 | 중첩 루프 보강(코어) | `libextk`의 `openNotify()`, 앱 팝업의 `prepare()` | 대화상자 API와 메시지 번호 |

**12번 글의 [권장안](12_Sync_Popup_Nested_Loop_Design.md#344-권장안-동기-우선-필요한-곳만-비동기-완료)대로 동기 A를 기본으로 둡니다.** 응답을 기다리면 안 되는 팝업에는 B보다 E를 먼저 검토합니다. `libex2`의 원형을 바꾸지 않고 `libextk`에 이름이 다른 함수 하나를 더하며, 지연 전달까지 쓰면 B와 같은 실행 순서를 얻습니다. [8장의 시험 결과](#8-완료-통지-시험-결과)는 시험 패치를 적용한 fb0·X11 구성에서 위젯을 직접 조작해 확인한 것입니다. 위 스케치의 `prepare()`와 지연 전달은 컴파일하거나 시험하지 않았습니다.

---
## 8. 완료 통지 시험 결과

Linux x86-64에서 fb0·X11 두 구성으로 `libextk` 테스트와 C++17 시험 `dialog_notify`를 실행했습니다. `dialog_notify`는 `ExDialog`가 결과를 직접 알리는 방식을 검증합니다. 두 구성 모두 시험을 통과했습니다.

| 직접 통지 예제의 시험 | 확인한 결과 |
| --- | --- |
| 1번 설정과 2번 종료 확인 | 2번 거절 후 1번 승인이 도착했습니다. 종료는 0회, 저장은 1회였습니다. `accept()`를 다시 호출해도 중복 통지는 없었습니다. |
| 3번 설정을 열고 4번으로 같은 팝업 열기 | 4번은 시작에 실패했고 3번은 유지됐습니다. 두 번 숨겨도 3번의 `Cancelled`는 한 번만 도착했습니다. |
| 5번 종료 승인과 6번 설정 팝업 파괴 | 5번은 `Accepted`, 6번은 `Cancelled`였습니다. 첫 화면의 통지 순서는 2 → 1 → 3 → 5 → 6입니다. |
| 기존 `open()` 호출과 수신자 파괴 | 기존 `open(nullptr, {})`에서 새 통지는 발생하지 않았습니다. 별도 화면에서 소유 `ExWindow`를 파괴했을 때 외부 카운터로 확인한 통지도 0회였습니다. |
| 포커스에서 즉시 승인하고 같은 팝업 다시 열기 | 첫 `openNotify()`가 반환되기 전에 두 번째 요청을 열었습니다. 첫 요청의 승인과 두 번째 요청의 거절을 각각 한 번 받았습니다. |

수신자 파괴 시험에는 `addListener()`로 외부 카운터를 연결했습니다. `connect()`로 등록한 리스너는 [수명이 끝날 때 자동으로 해제](../../libex2/excu/exlink.cpp#L11-L21)되므로 화면의 응답 기록만으로는 통지 자체를 생략했는지 확인하기 어렵습니다. fb0 구성에서 통지 직전의 수명 검사를 뺀 임시 패치로 같은 시험을 실행하자 외부 카운터가 통지를 감지해 시험이 의도대로 실패했습니다.

재현 스크립트는 Linux x86-64의 `extk-1.2/`에서 다음 명령으로 실행했습니다. 스크립트는 임시 디렉터리에 소스를 복사하고 `extk-1.2/libex2/exux/exdialog.h`와 `extk-1.2/libex2/exux/exdialog.cpp`에만 패치를 적용했습니다. 시험 패치는 이 시험에만 사용했고 저장소 소스에는 적용하지 않았습니다.

```bash
bash wip/main-watch/dialog_notify.sh .
```

시험은 콜백 호출과 분기 횟수를 확인했습니다. 실제 파일 저장과 앱 종료, Windows에서의 사용자 입력과 크기 조절은 시험 범위에 포함하지 않았습니다.

---
## 9. 완료 통지 검토 의견

2026-12-24에 시험 패치와 재현 스크립트를 다시 확인한 결과입니다. 스크립트 결과는 실행 기록과 같았습니다. 채택 전에 다음 네 가지를 정해야 합니다.

1. **통지를 받는 곳을 고를 수 있어야 합니다.** 시험 패치는 [`exDismiss()`](../../libex2/exux/exdialog.cpp#L139-L167)에서 항상 소유 `ExWindow`의 리스너를 호출합니다. 대화상자가 다른 대화상자를 여는 사용자 목록 → 편집에서는 목록이 편집 결과를 받아야 합니다. 목록이 윈도우에 리스너를 따로 연결하면 그 윈도우의 모든 팝업 완료를 받아 ID로 걸러야 합니다. `openNotify(receiver, id, request, initialFocus)`처럼 수신자를 받고 통지 직전에 그 수신자의 수명을 확인하는 방법을 제안합니다. 수신자를 생략하면 지금처럼 소유 `ExWindow`에 알립니다. 대화상자의 부모 위젯에 알리는 방법도 있지만, 부모와 처리 주체가 다른 화면에서는 다시 전달 코드가 필요합니다.
2. **한 수신자 안에서 팝업 ID가 겹치지 않아야 합니다.** 소유 `ExWindow`에 알리면 같은 윈도우의 앱 화면과 라이브러리 위젯이 하나의 `CbCompleted`를 공유합니다. 각자 `openNotify()`를 쓰면 ID 범위를 나누는 규칙이 필요합니다. 1의 수신자 인수를 쓰면 수신자별로 ID를 정할 수 있습니다.
3. **콜백 번호의 예약 범위를 정해야 합니다.** [`appdemo2`의 콜백 번호 주석](../../appdemo2/src/message.h#L43-L46)은 라이브러리가 `Ex_CbUser` 아래 값만 예약한다고 설명합니다. 그러나 이미 [`ExListView::CbSelect`](../../libex2/exux/exlistview.h#L23)가 `Ex_CbUser + 0x21U`를 쓰고, 시험 패치의 `CbCompleted`도 같은 관례로 `Ex_CbUser + 0x22U`를 씁니다. `libextk`가 `Ex_CbUser + 0x20U`부터 `0x3FU`까지를 예약하고 앱은 그 밖의 값을 쓰도록 정한 뒤 주석을 함께 고치는 방법을 제안합니다.
4. **동기 `exec()`와 섞어 쓰는 경우를 시험해야 합니다.** 동기 대화상자가 기본 정책이므로 완료 리스너 안에서 `askModal()`을 여는 경우가 생길 수 있습니다. 이때 중첩 루프는 `exDismiss()`가 리스너를 호출한 상태에서 실행되고, 복귀한 뒤 가장 안쪽 `exec()` 세션을 확인하는 처리가 이어집니다. 시험 화면은 `ExInitProcess()`를 호출하지 않아 `exWatchDisp`가 비어 있고 `exec()`가 시작되지 않으므로 이 경로는 확인하지 못했습니다. [`libextk` 대화상자 시험의 `ModalWatch`](../../libex2/exux/tests/dialog.cpp#L51-L62)처럼 임시 Watch를 지정한 시험에서 리스너 안의 `exec()`, `exec()` 위에서 연 `openNotify()`, 그 반대 순서를 확인해야 합니다.

---
## 10. 최종 의견

**비동기 대화상자에는 `libextk`가 `ExCbInfo`로 직접 완료를 알리는 `ExDialog::openNotify()`를 제안합니다.** 앱은 화면 초기화 때 `CbCompleted` 리스너를 한 번만 연결합니다. 팝업을 열 때는 ID와 요청 번호를 전달하고, 완료 함수 하나에서 `info->subtype`과 `info->data`를 읽어 다음 동작을 정합니다. 팝업을 열 때마다 람다를 작성할 필요가 없습니다.

`libex2`의 API와 `ExCbInfo` 구조는 유지합니다. 기존 `ExDialog::exec()`와 `open()`도 그대로 두고 `openNotify()`로 시작한 요청에만 새 통지를 보냅니다. 별도 이름을 쓰면 기존 `open(nullptr, {})` 호출에도 모호함이 생기지 않습니다.

시험 패치의 `CbCompleted` 값은 `Ex_CbUser + 0x22U`로 임시 지정했습니다. 배포 전에는 [검토 의견](#9-완료-통지-검토-의견)대로 `libextk`의 콜백 번호 예약 범위를 정하고, 통지 수신자를 소유 `ExWindow`로 고정할지 인수로 받을지 결정해야 합니다. 실제 반영 여부와 공개 API 이름은 다음 버전 릴리스 때 결정합니다.
