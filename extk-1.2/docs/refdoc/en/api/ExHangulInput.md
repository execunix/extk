# ExHangulInput class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExHangulInput.md)

Compose modern Hangul with Dubeolsik keys or Cheonjiin buttons. The input method keeps the syllable being composed separate from committed text, even on devices without a system input method.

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

`key` is a case-sensitive Latin key. Pass a compatibility jamo or a modern Hangul leading, medial, or trailing code point as `jamo`.

**Library**

`libexux` → `libex2`

**Description**

In Dubeolsik, `gkrry` produces “학교” and `gkRy` produces “하꾜”. A vowel following a compound final moves the second consonant to the next syllable. Ordinary characters flush the pending syllable before joining the output. Send text already committed by a system input method directly to the [input target](ExTextInput.md#extextinputtarget).

**Returns**

`dubeolsikJamo()` returns the mapped jamo or zero for a nonletter. `inputJamo()` returns the UTF-32 text completed by this stroke. It ignores zero, surrogates, and values outside the Unicode range.

**Classification**

Use one composer per editing target to keep input states separate.

**See also**

[`preedit`](#preedit) · [`inputCheonjiin`](#inputcheonjiin) · [Examples](#examples)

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

`key` selects a vowel stroke or consonant button. Set `cycle` to `true` only when the same consonant button is tapped again within the repeat interval.

**Library**

`libexux` → `libex2`

**Description**

The application times repeated taps. For example, one `Giyeok` tap and two cycles select ㄱ, ㅋ, and ㄲ in turn. After the timeout, start a new consonant.

**Returns**

Returns the UTF-32 text completed by this stroke. Pending strokes carry over to the next input.

**Classification**

Use one composer per editing target to keep input states separate.

**See also**

[`preedit`](#preedit) · [`dispatch`](#dispatch) · [Examples](#examples)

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

Display the current composition with `preedit()`. Offer Backspace to `backspace()` first. Delete a document grapheme only when the composer has nothing to remove. `commit()` completes the composition and `reset()` discards it.

**Returns**

`preedit()` returns UTF-32 text without changing the state. `commit()` returns UTF-32 text and clears the state. `backspace()` returns `true` if it removed a composition element. `reset()` returns no value.

**Classification**

Use one composer per editing target to keep input states separate.

**See also**

[`inputJamo`](#inputjamo) · [`dispatch`](#dispatch) · [Examples](#examples)

## dispatch

**Synopsis**

```cpp
#include <exux2.h>

bool dispatch(ExTextInputTarget& target, std::u32string_view committed = {}) const;
```

**Arguments**

`target` receives the input. `committed` is the UTF-32 output of this keystroke or `commit()`.

**Library**

`libexux` → `libex2`

**Description**

Sends completed text as a UTF-8 `Commit`, followed by any remaining `Preedit` with the cursor at the end. When both strings are empty, it sends `Cancel`. After resetting the composer, call `dispatch(target)` to clear the displayed composition.

Both strings are converted before either event is sent. A conversion failure sends no events. If the target accepts `Commit` but rejects the subsequent `Preedit`, the inserted text remains. Avoid sending the same committed text twice.

**Returns**

Returns `true` if conversion and delivery succeed. A rejected event returns `false`. Earlier accepted events remain in effect.

**Classification**

Call on the GUI thread.

**See also**

[`ExTextInput`](ExTextInput.md) · [`ExTextField`](ExTextField.md) · [Examples](#examples)

## Examples

![The fourth key of gkrry commits 학. The final commit() completes 교.](img/ExHangulInput.svg)

Pass an empty field to `enterSchool()` to enter “학교” with the Dubeolsik key sequence `gkrry`. The final `commit()` commits “교”. [ExTextField::commit()](ExTextField.md#commit) validates the field value separately.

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

[libex2/exux/tests/hangul.cpp](../../../../libex2/exux/tests/hangul.cpp) · [Back to top](#exhangulinput-class) · [API index](README.md)
