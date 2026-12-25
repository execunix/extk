# ExListenerList의 `influx`와 `flag` 정의 및 적합성 검토

[개발 문서 목록](README.md) · [ExListenerList API](../refdoc/ko/api/ExCallback.md#exlistenerlist) · [콜백 목록 구현](../../libex2/excallback.cpp)

**검토 결론** — 중첩 호출 깊이는 목록별로 세고, 삭제 예정과 실행 보류는 등록별로 표시하는 현재 방식이 적합합니다. 실행 중인 목록을 복사하면 복사본의 보류 상태가 풀리지 않는 문제가 있어 **목록의 복사와 이동을 컴파일 단계에서 차단했습니다.**

2026-12-21에 `dev-test`의 `36224a9`를, 네 가지 `remove()` 오버로드와 복사 방지를 적용한 작업 트리와 비교했습니다. 아래에서는 변경된 `ExListenerList`를 기준으로 설명합니다.

---
## 1. 목록과 등록 항목이 관리하는 값

[ExListenerList 선언](../../libex2/excallback.h#L260)에서 `influx`와 `change`는 목록 하나에 한 쌍씩 존재합니다. `flag`와 `mask`는 같은 콜백을 여러 번 등록해도 각 등록에 따로 존재합니다. 모두 초깃값은 0입니다.

| 범위 | 멤버 | 현재 자료형 | 의미와 판단 |
| --- | --- | --- | --- |
| 목록 | `influx` | `uint16` | 아직 끝나지 않은 이 목록의 `invoke()` 호출 수입니다. 중첩 깊이 1과 2를 구분해야 하므로 카운터가 적합합니다. |
| 목록 | `change` | `uint16` | 가장 바깥 호출이 끝날 때 정리할 변경이 있으면 1입니다. 변경 건수는 세지 않으므로 `bool`로 표현할 수 있습니다. |
| 등록 | `flag` | `uint8` | 삭제 예정과 실행 보류를 독립된 비트로 저장합니다. 두 상태가 동시에 필요하므로 비트 조합이 적합합니다. |
| 등록 | `mask` | `uint16` | 현재 콜백의 등록·호출·제거 경로에서 읽지 않습니다. `flag` 검사에도 사용하지 않습니다. |

[상수 정의](../../libex2/excallback.cpp#L10)는 다음과 같습니다.

```cpp
enum CallbackFlags {
    fRemoved = 1 << 0,
    fHoldOff = 1 << 1,
};
```

| `flag` 값 | 설정된 비트 | `invoke()` 순회 | `remove()` 검색 | 가장 바깥 호출 종료 시 |
| --- | --- | --- | --- | --- |
| `0x00` | 없음 | 타입이 맞으면 실행합니다. | 대상입니다. | 유지합니다. |
| `0x01` | `fRemoved` | 건너뜁니다. | 건너뜁니다. | 삭제합니다. |
| `0x02` | `fHoldOff` | 건너뜁니다. | 대상입니다. | 보류를 해제합니다. |
| `0x03` | `fRemoved`와 `fHoldOff` | 건너뜁니다. | 건너뜁니다. | 삭제합니다. |

[호출 루프](../../libex2/excallback.cpp#L173)는 `flag & (fRemoved | fHoldOff)`를 검사합니다. [제거 루프](../../libex2/excallback.cpp#L129)는 `flag & fRemoved`만 검사합니다. 이 차이 덕분에 콜백에서 방금 추가한 등록을 실행 전에 취소할 수 있고, 이미 제거한 등록은 반환 건수에 다시 포함되지 않습니다.

---
## 2. 정리 시점과 중첩 호출

[InvocationGuard](../../libex2/excallback.cpp#L48)는 생성될 때 `influx`를 1 늘리고, 소멸할 때 [finishInvocation()](../../libex2/excallback.cpp#L31)을 호출합니다. 같은 목록에서 다른 이벤트 타입을 호출해도 깊이를 공유합니다. 다른 목록의 호출은 독립적으로 셉니다.

다음은 바깥 콜백이 새 항목 B를 추가하고, 같은 목록의 안쪽 콜백이 B를 취소하는 경우입니다.

| 단계 | `influx` | `change` | B의 상태 |
| --- | ---: | ---: | --- |
| 바깥 `invoke()` 진입 | 1 | 0 | 아직 등록하지 않았습니다. |
| [insertCallback()](../../libex2/excallback.cpp#L18)으로 B 추가 | 1 | 1 | `0x02`로 실행을 보류합니다. |
| 같은 목록의 안쪽 `invoke()` 진입 | 2 | 1 | B는 실행되지 않습니다. |
| 안쪽 콜백에서 B 제거 | 2 | 1 | `0x03`으로 삭제를 예약합니다. |
| 안쪽 호출 종료 | 1 | 1 | B가 목록에 남아 있어 바깥쪽 반복자가 유효합니다. |
| 바깥 호출 종료 | 0 | 0 | B를 한 번만 삭제하고 정리를 마칩니다. |

호출 중에는 `size()`에 실행 보류 및 삭제 예정 항목도 포함됩니다. 호출 밖에서 제거하면 즉시 `erase()`를 호출합니다.

`finishInvocation()`은 `--influx != 0U || !change`이면 바로 반환합니다. 따라서 중첩 호출에서 복귀하거나 변경 사항이 없을 때 종료 처리는 O(1)입니다. 변경이 있는 가장 바깥 호출에서만 목록을 한 번 순회해 O(n)으로 정리합니다. `fRemoved`가 있으면 먼저 삭제하고 살아남은 항목에서만 `fHoldOff`를 지웁니다. 콜백이 예외를 던지거나 순회를 중단해도 가드의 소멸자가 같은 절차를 밟습니다.

---
## 3. 명시적 제거와 콜백 반환값

[반환 코드](../../libex2/extypes.h#L58)와 내부 `flag`는 쓰이는 위치와 의미가 다릅니다. 예를 들어 `Ex_Break`와 `fHoldOff`의 값은 모두 `0x02`입니다. `Ex_Break`는 현재 순회를 끝내고, `fHoldOff`는 그 등록의 실행을 보류합니다.

- `remove()`와 `remove(type)`은 각각 모든 등록과 `type`의 모든 등록을 제거하고, 새로 제거한 건수를 반환합니다. `remove(type, prio)`와 `remove(type, cb)`는 목록 순서상 첫 일치 항목 한 건을 제거하고 성공 여부를 반환합니다.
- `Ex_Remove`를 반환하면 [현재 실행한 항목](../../libex2/excallback.cpp#L192)에 `fRemoved`를 설정하고 순회를 계속합니다. `Ex_End`는 현재 항목을 제거하고 순회도 끝냅니다.
- 명시적 제거와 `Ex_Remove`는 독립적입니다. 같은 등록에 `fRemoved`를 두 번 설정해도 한 번만 삭제합니다. 우선순위 3과 7에 같은 콜백이 등록되어 있고 7을 실행할 때 `remove(type, cb)`가 3을 선택한 뒤 `Ex_Remove`를 반환하면 두 건 모두 삭제합니다. 이를 구별하기 위한 추가 호출 상태는 필요하지 않습니다.
- `Ex_Halt`는 [삭제 비트 검사보다 먼저 처리](../../libex2/excallback.cpp#L187)합니다. 명시적으로 제거하지 않은 단일 등록에서 `Ex_Halt` 또는 `Ex_Halt | Ex_Remove`를 반환하면 `invoke()` 결과는 `0x83`이고 등록은 남습니다.

[ExCallbackList](../../libex2/excallback.h#L200), [ExListenerList](../../libex2/excallback.h#L260), [ExWidget::ListenerList](../../libex2/exwidget.h#L284), [ExWindow::CallbackList](../../libex2/exwindow.h#L124)는 같은 깊이 관리와 지연 정리 규칙을 사용합니다. 네 가지 `remove()` 오버로드는 독립 목록인 `ExListenerList`에 적용됩니다.

---
## 4. 목록 복사를 금지한 이유

변경 전에는 콜백 내부에서 `saved = original`을 실행하면 원본의 `influx == 1`까지 복제됐습니다. 원본 호출이 끝나도 가드는 원본의 깊이만 줄입니다. 복사본은 이후 호출에서 깊이가 `1 → 2 → 1`로 변하므로 가장 바깥 호출의 정리 조건을 만족하지 못합니다. 복사 당시 보류 중인 항목이 없어도 발생합니다.

저장소의 앱과 테스트에서 목록 자체를 복사하거나 이동하는 사용처는 찾지 못했습니다. [appdemo](../../appdemo/src/watch.cpp#L405)와 [appdemo2](../../appdemo2/src/watch.cpp#L31)는 전역 목록을 직접 사용합니다. [위젯의 관리형 연결](../../libex2/exwidget.h#L322)은 등록한 목록의 주소를 저장하므로 그 목록의 주소도 유지해야 합니다.

네 목록과 독립 목록의 내부 저장 클래스에 복사 생성자와 복사 대입 연산자를 `= delete`로 선언했습니다. C++17에서는 이 선언으로 암시적 이동 생성자와 이동 대입 연산자도 생성되지 않습니다. 호출 중인지와 관계없이 같은 목록을 함수에 전달할 때는 참조를 사용해주세요. 개별 `ExCallback` 값과 `ExConnection` 핸들은 계속 복사할 수 있습니다.

### 4.1. 변경 전 재현 결과

Linux x86-64, GCC 14.2, C++17에서 기준 커밋 `36224a9`와 `remove()`만 변경한 구현의 결과가 같았습니다. 복사본에서 유일한 등록을 제거한 뒤 새 콜백을 추가하고 한 번 호출했습니다.

| 복사 시점 | 제거 직후 복사본의 `size()` | 신규 콜백 실행 횟수 |
| --- | ---: | ---: |
| 호출 밖 | 0 | 1 |
| 원본 콜백 실행 중 | 1 | 0 |

### 4.2. 변경 전후 확인 방법

다음 코드를 빈 임시 디렉터리에 `copy.cpp`로 저장해주세요. 현재 헤더에서는 두 곳의 `saved = original`이 모두 컴파일 오류가 되어야 합니다.

```cpp
/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */
#include <ex.h>
#include <cstdio>

struct Sender : ExObject {};

struct Probe {
    ExListenerList original, saved;
    int calls = 0;

    uint32 copyList(Sender*, ExCbInfo*) {
        saved = original;
        return Ex_Continue;
    }
    uint32 count(Sender*, ExCbInfo*) {
        ++calls;
        return Ex_Continue;
    }
    void run(bool active) {
        Sender sender;
        ExCbInfo info(Ex_CbActivate);
        original.add(this, &Probe::copyList, info.type);
        if (active) {
            original.invoke(info.type, &sender, &info);
        } else {
            saved = original;
        }
        saved.remove(info.type, 5U);
        const auto remaining = saved.size();
        saved.add(this, &Probe::count, info.type);
        saved.invoke(info.type, &sender, &info);
        std::printf("%s size=%zu calls=%d\n", active ? "active" : "idle", remaining, calls);
    }
};

int main() {
    Probe{}.run(false);
    Probe{}.run(true);
}
```

Linux 호스트의 `extk-1.2/`에서 `demo`에 예제를 저장한 디렉터리 경로를 지정해주세요. 기준 커밋의 소스를 임시 디렉터리에 풀어 위 표의 결과를 확인합니다.

```sh
demo=/path/to/example
git archive 36224a9 libex2 | tar -x -C "$demo"
g++ -std=c++17 -O2 -I"$demo/libex2" -ffunction-sections -fdata-sections \
    "$demo/copy.cpp" "$demo/libex2/excallback.cpp" -Wl,--gc-sections -o "$demo/copy.bin"
"$demo/copy.bin"
```

같은 예제를 현재 헤더로 검사하면 삭제된 대입 연산자를 사용했다는 오류가 발생합니다.

```sh
g++ -std=c++17 -Ilibex2 -fsyntax-only "$demo/copy.cpp"
```

---
## 5. 정의와 이름에 대한 권장 사항

| 현재 정의 | 검토안 | 판단 근거 |
| --- | --- | --- |
| `uint16 influx` | `uint16 invokeDepth` | 중첩 깊이라는 의미를 이름에 드러냅니다. |
| `uint16 change` | `bool pendingChanges` | 정리 필요 여부만 표현합니다. 정렬 때문에 전체 객체 크기는 같을 수 있습니다. |
| `uint8 flag` | `uint8 flags` | 한 항목에 여러 비트가 함께 설정됩니다. |
| `enum CallbackFlags` | `enum CallbackFlags : uint8` | 저장 필드와 같은 기반형을 명시하고 비트 상수는 `1U << 0`, `1U << 1`로 표현합니다. |
| `uint16 mask` | 용도와 ABI 확인 후 결정 | 미사용 필드를 제거해도 정렬에 따라 공간이 줄지 않을 수 있습니다. |
| `InvocationGuard` | 유지 | 중첩 호출 및 예외 시 깊이 복원과 일괄 정리를 담당합니다. |

[보류 비트를 지우는 식](../../libex2/excallback.cpp#L39)인 `it->flag &= ~fHoldOff;`는 현재 의도대로 동작합니다. 다만 정수 승격으로 `~fHoldOff`가 `int` 값 `-3`이 되어 GCC 14.2의 `-Wsign-conversion`에서 경고가 발생합니다. 열거형의 기반형만 `uint8`로 바꿔도 경고가 남습니다. 실험에서는 `it->flag &= static_cast<uint8>(~fHoldOff);`로 비트 마스크의 폭을 명시하자 네 목록에서 모두 경고가 사라졌습니다.

이 절의 변경은 검토안입니다. 구현을 변경할 때는 [복사·이동 금지 검사](../../libextk/tests/connection.cpp#L19)와 [목록 추가·삭제 및 예외 회귀 테스트](../../libextk/tests/connection.cpp#L157)를 함께 확인해주세요.
