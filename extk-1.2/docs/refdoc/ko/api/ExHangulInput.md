# ExHangulInput 클래스

[API 색인](README.md) · [App 색인](../app/README.md) · [사용 예제](#examples) · [English](../../en/api/ExHangulInput.md)

두벌식 키나 천지인 버튼으로 현대 한글을 조합합니다. 운영체제 입력기가 없는 장치에서도 조합 중인 음절과 확정한 문자열을 구분합니다.

[libex2/exux/exhangulinput.h](../../../../libex2/exux/exhangulinput.h) · [libex2/exux/exhangulinput.cpp](../../../../libex2/exux/exhangulinput.cpp)

[`inputJamo`](#inputjamo) · [`inputCheonjiin`](#inputcheonjiin) · [`preedit`](#preedit) · [`dispatch`](#dispatch)

## inputJamo

**Synopsis**

```cpp
#include <exux2.h>

static char32_t dubeolsikJamo(char32_t key) noexcept;
std::u32string inputJamo(char32_t jamo);
```

**Arguments**

`key`는 대소문자를 구분하는 영문 키입니다. `jamo`에는 호환 자모 또는 현대 한글 초성·중성·종성 코드 포인트를 전달해주세요.

**Library**

`libexux` → `libex2`

**Description**

두벌식에서 `gkrry`는 “학교”, `gkRy`는 “하꾜”가 됩니다. 겹받침 뒤에 모음을 넣으면 뒤 자음이 다음 음절의 초성으로 이동합니다. 일반 문자는 앞 음절을 확정한 뒤 출력에 추가합니다. 운영체제 입력기가 이미 확정한 문자열은 [입력 대상](ExTextInput.md#extextinputtarget)에 바로 전달해주세요.

**Returns**

`dubeolsikJamo()`는 대응 자모를 반환하며 영문자가 아니면 0을 반환합니다. `inputJamo()`는 이번에 확정한 UTF-32 문자만 반환합니다. 0, 서로게이트 또는 유니코드 범위를 벗어난 입력은 무시합니다.

**Classification**

입력 상태가 섞이지 않도록 편집 대상마다 별도의 조합기를 사용합니다.

**See also**

[`preedit`](#preedit) · [`inputCheonjiin`](#inputcheonjiin) · [예제](#examples)

## inputCheonjiin

**Synopsis**

```cpp
#include <exux2.h>

enum class CheonjiinKey {
    Vertical, Dot, Horizontal,
    Giyeok, Nieun, Digeut, Bieup, Siot, Jieut, Ieung,
};
std::u32string inputCheonjiin(CheonjiinKey key, bool cycle = false);
```

**Arguments**

`key`는 모음 획이나 자음 버튼입니다. 같은 자음 버튼을 제한 시간 안에 다시 눌렀을 때만 `cycle`에 `true`를 전달해주세요.

**Library**

`libexux` → `libex2`

**Description**

앱에서 반복 시간을 판정합니다. 예를 들어 `Giyeok`을 한 번 누른 뒤 두 번 순환하면 ㄱ, ㅋ, ㄲ 순으로 바뀝니다. 제한 시간이 지났으면 새 자음으로 입력해주세요.

**Returns**

이번에 확정한 UTF-32 문자열을 반환합니다. 대기 중인 획은 다음 입력에 사용합니다.

**Classification**

입력 상태가 섞이지 않도록 편집 대상마다 별도의 조합기를 사용합니다.

**See also**

[`preedit`](#preedit) · [`dispatch`](#dispatch) · [예제](#examples)

## preedit

**Synopsis**

```cpp
#include <exux2.h>

std::u32string preedit() const;
bool backspace();
std::u32string commit();
void reset() noexcept;
```

**Library**

`libexux` → `libex2`

**Description**

`preedit()`으로 조합 중인 음절을 표시해주세요. Backspace는 먼저 `backspace()`로 처리하고 조합 요소가 남아 있지 않을 때만 문서에서 이전 글자를 지워주세요. `commit()`은 조합을 확정하고 `reset()`은 버립니다.

**Returns**

`preedit()`은 상태를 유지하며, `commit()`은 상태를 비우며 UTF-32 문자열을 반환합니다. `backspace()`는 조합 요소를 지우면 `true`를 반환합니다. `reset()`은 반환값이 없습니다.

**Classification**

입력 상태가 섞이지 않도록 편집 대상마다 별도의 조합기를 사용합니다.

**See also**

[`inputJamo`](#inputjamo) · [`dispatch`](#dispatch) · [예제](#examples)

## dispatch

**Synopsis**

```cpp
#include <exux2.h>

bool dispatch(ExTextInputTarget& target, std::u32string_view committed = {}) const;
```

**Arguments**

`target`은 입력 대상이며 `committed`는 이번 키 처리나 `commit()`에서 반환한 UTF-32 문자열입니다.

**Library**

`libexux` → `libex2`

**Description**

확정한 문자는 UTF-8로 변환해 `Commit`으로 보냅니다. 남은 조합이 있으면 커서를 조합 끝에 둔 `Preedit`을 이어서 보냅니다. 둘 다 비어 있으면 `Cancel`을 보냅니다. 조합기를 초기화한 뒤에는 `dispatch(target)`으로 화면의 조합 표시도 지워주세요.

확정 문자열과 조합 문자열은 두 이벤트를 보내기 전에 모두 변환합니다. 변환에 실패하면 아무 이벤트도 보내지 않습니다. `Commit`을 처리한 대상이 다음 `Preedit`을 거부하면 이미 삽입한 문자는 남으므로 같은 확정 문자열을 다시 보내지 않습니다.

**Returns**

변환과 전달에 성공하면 `true`를 반환합니다. 대상이 이벤트를 거부하면 `false`를 반환합니다. 먼저 처리한 이벤트는 유지됩니다.

**Classification**

GUI 스레드에서 호출합니다.

**See also**

[`ExTextInput`](ExTextInput.md) · [`ExTextField`](ExTextField.md) · [예제](#examples)

## Examples

![gkrry 입력에서 네 번째 키로 학을 확정합니다. 마지막 commit()으로 교를 확정합니다.](img/ExHangulInput.svg)

빈 입력란을 `enterSchool()`에 넘기면 두벌식 키 `gkrry`를 차례로 입력해 “학교”를 만듭니다. 마지막 `commit()` 호출로 “교”를 확정합니다. 입력값은 [ExTextField::commit()](ExTextField.md#commit)이 별도로 검사합니다.

```cpp
#include <exux2.h>

bool enterSchool(ExTextField& field) {
    ExHangulInput input;
    for (char32_t key : std::u32string_view(U"gkrry")) {
        const auto done = input.inputJamo(ExHangulInput::dubeolsikJamo(key));
        if (!input.dispatch(field, done)) return false;
    }
    return input.dispatch(field, input.commit()) && field.getText() == "학교";
}
```

[libex2/exux/tests/hangul.cpp](../../../../libex2/exux/tests/hangul.cpp) · [페이지 처음](#exhangulinput-클래스) · [API 색인](README.md)
