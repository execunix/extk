# ExMsg 구조체

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExMsg.md)

윈도우에 전달할 메시지에 인자와 좌표를 설정합니다. 같은 객체를 다시 쓸 때는 `clear()`로 이전 값을 지울 수 있습니다.

[libex2/extk/exmessage.h](../../../../libex2/extk/exmessage.h) · [libex2/extk/exmessage.cpp](../../../../libex2/extk/exmessage.cpp)

[`ExMsg`](#exmsg) · [`set`](#set) · [`clear`](#clear)

## ExMsg

새 메시지를 초기화하거나 기존 메시지를 복사합니다.

**Synopsis**

```cpp
#include <extk2.h>

HWND hwnd;
int32 message;
uint32 wParam;
int64 lParam, lResult;
uint32 time, flag;
ExPoint pt;
ExSize sz;
uint64 u64[2];
ExObject* emitter;
ExObject* collector;
void* data;

ExMsg() noexcept;

ExMsg(HWND hwnd, int32 message = 0, uint32 wParam = 0U, int64 lParam = 0LL) noexcept;

ExMsg(const ExMsg&) noexcept = default;
```

**Arguments**

- `hwnd` — 대상 윈도우의 핸들입니다. 일반 메시지에서 `None`을 지정하면 전달할 때 메인 윈도우의 핸들을 사용합니다.
- `message` — `WM_COMMAND` 등 메시지 번호입니다.
- `wParam` — 부호 없는 32비트 인자입니다.
- `lParam` — 부호 있는 64비트 인자입니다.

**Library**

`libex2`

**Description**

기본 생성은 `ExMsg(None)`과 같습니다. 대상을 지정한 생성자는 나머지 숫자, 위치, 크기와 `u64` 배열을 0으로 채우고 포인터를 `nullptr`로 초기화합니다. 복사 생성은 포인터가 가리키는 데이터의 수명을 늘리지 않습니다.

| 필드 | 읽는 방법 |
| --- | --- |
| `hwnd`, `message` | 일반 메시지를 메인 윈도우로 보내려면 `None`을 지정합니다. 메시지 번호는 `WM_*` 값입니다. |
| `wParam`, `lParam` | 키 입력은 `wParam`에 `VK_*` 키 코드를 담습니다. X11 기본 처리기는 키의 `lParam`에 `Ex_KeyModShift`, `Ex_KeyModCtrl`, `Ex_KeyModAlt`를, 포인터의 `wParam`에는 `Ex_PtrModShift`와 `Ex_PtrModCtrl`을 기록합니다. |
| `pt`, `sz` | 포인터의 윈도우 기준 좌표와 `WM_SIZE`의 윈도우 크기입니다. |
| `lResult`, `time`, `flag` | 처리 결과, 메시지 시각과 상태 비트입니다. 입력 취소는 `Ex_PtrCancelled`로 확인합니다. |
| `u64[2]`, `emitter`, `collector`, `data` | `u64[0]`과 `u64[1]`에 64비트 값 두 개(총 16바이트)를 저장합니다. 큐는 포인터를 복사하지만 대상 객체를 소유하지 않습니다. |

Linux와 Windows의 내부 큐는 `ExMsg` 전체를 보관합니다. Windows에서 [ExPeekMessage](Global.md#expeekmessage)로 네이티브 `MSG`로 변환할 때는 `hwnd`, `message`, `wParam`, `lParam`, `time`, `pt`만 전달됩니다.

**Returns**

생성자이므로 반환값이 없습니다.

**Classification**

메시지 값. 다른 스레드에 넘기기 전에 구성을 완료합니다.

**See also**

[`ExMsg::set`](ExMsg.md#set) · [`ExMsg::clear`](ExMsg.md#clear) · [`ExPostMessage`](Global.md#expostmessage) · [예제](#examples)

## set

대상, 번호와 두 인자만 교체합니다.

**Synopsis**

```cpp
#include <extk2.h>

ExMsg& set(HWND wnd, int32 msg, int32 wpa, int64 lpa) noexcept;
```

**Arguments**

- `wnd` — 대상 윈도우 핸들입니다.
- `msg` — 메시지 번호입니다.
- `wpa` — `wParam`에 대입할 정수입니다.
- `lpa` — `lParam`에 대입할 정수입니다.

**Library**

`libex2`

**Description**

`set()`은 `hwnd`, `message`, `wParam`, `lParam`만 덮어씁니다. `lResult`, `time`, `flag`, 위치와 크기, `u64`와 포인터는 그대로 둡니다. `wpa`는 `int32`로 받아 `uint32`인 `wParam`에 저장합니다.

이전 입력을 취소한 `Ex_PtrCancelled`가 남아 있으면 새 버튼 뗌도 클릭으로 이어지지 않을 수 있습니다. 다른 입력을 만들 때는 [`clear()`](#clear)로 초기화한 뒤 좌표와 시각을 다시 설정해주세요.

**Returns**

자기 자신의 참조입니다.

**Classification**

메시지 값. 다른 스레드에 넘기기 전에 구성을 완료합니다.

**See also**

[`ExMsg::clear`](ExMsg.md#clear) · [`Ex_PtrCancelled`](Global.md#ex_ptrcancelled) · [예제](#examples)

## clear

메시지의 모든 필드를 기본 상태로 되돌립니다.

**Synopsis**

```cpp
#include <extk2.h>

void clear() noexcept;
```

**Library**

`libex2`

**Description**

대상을 `None`으로 설정하고 숫자 필드와 사용자 배열을 0으로 채웁니다. 포인터는 `nullptr`로 바꾸되 포인터가 가리키던 데이터는 해제하지 않습니다.

**Returns**

반환값이 없습니다.

**Classification**

메시지 값. 다른 스레드에 넘기기 전에 구성을 완료합니다.

**See also**

[`ExMsg::ExMsg`](ExMsg.md#exmsg) · [`ExMsg::set`](ExMsg.md#set) · [예제](#examples)

## Examples

![set()만 호출하면 취소 플래그와 좌표가 남습니다. 먼저 clear()를 호출하면 두 값이 초기화됩니다.](img/ExMsg.svg)

포인터 입력을 취소하는 메시지를 만듭니다. GUI 스레드에서 `postCancel(window, ExPoint(12, 8))`을 호출하면 대상 윈도우에 버튼을 뗐다는 `WM_LBUTTONUP` 메시지를 보냅니다. `Ex_PtrCancelled`를 지정하면 누른 위젯에 `Ex_CbButRelease`를 전달하지만 최종 클릭 이벤트인 `Ex_CbActivate`는 생략합니다.

```cpp
#include <extk2.h>
#include <cstdio>

ExMsg cancelRelease(HWND hwnd, ExPoint logical) {
    ExMsg up(hwnd, WM_LBUTTONUP, 0, MAKELPARAM(logical.x, logical.y));
    up.pt = logical;
    up.flag |= Ex_PtrCancelled;
    return up;
}

bool postCancel(ExWindow& window, ExPoint logical) {
    const HWND hwnd = window.getHwnd();
    if (hwnd == None) return false;
    return ExPostMessage(cancelRelease(hwnd, logical), window.lifetime());
}

int main() {
    ExMsg msg = cancelRelease(None, ExPoint(12, 8));
    msg.set(None, WM_LBUTTONUP, 0, 0);
    std::printf("set: cancelled=%d x=%d\n",
                (msg.flag & Ex_PtrCancelled) != 0, msg.pt.x);

    msg.clear();
    msg.set(None, WM_LBUTTONUP, 0, 0);
    std::printf("clear + set: cancelled=%d x=%d\n",
                (msg.flag & Ex_PtrCancelled) != 0, msg.pt.x);
}
```

`main()`은 윈도우에 메시지를 보내지 않고 메시지 재사용 시 남는 값을 확인합니다. `set()`만 호출하면 `cancelled=1 x=12`가 출력됩니다. `clear()` 후 다시 설정하면 `cancelled=0 x=0`이 됩니다. 새 입력을 처리할 때는 좌표를 다시 지정합니다.

진행률을 알릴 때는 `exWatchDisp`가 유효한 동안 작업 번호와 두 카운터를 값으로 게시할 수 있습니다.

```cpp
#include <extk2.h>

bool sendProgress(uint32 job, uint64 done, uint64 total) {
    ExMsg progress(None, WM_APP + 20, job);
    progress.u64[0] = done;
    progress.u64[1] = total;
    return ExPostMessage(progress);
}
```

[이 예제 빌드와 실행](README.md#독립-예제-실행) · [test.cpp](../../../../libex2/exux/tests/test.cpp) · [페이지 처음](#exmsg-구조체) · [API 색인](README.md)
