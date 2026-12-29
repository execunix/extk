# appdemo2 06 · Recording and verifying input replay

[appdemo2](appdemo2.md) · [App index](README.md) · [한국어](../../ko/app/appdemo2-06.md)

## Overview

**The counter reaches 42 during recording but stops at 41 on replay.** Activate the same button once by name and once by coordinates. Compare the original commands with the recording to identify the missing input.

**Key points**

- `InputRecording` receives input with a priority-1 window filter ahead of pages and dialogs and records only registered message types.
- The `widget` command calls the activation listener directly, so the recorder skips it. The recorder captures `key f1` and `click` as key and pointer messages, respectively.
- The app checks the recording format before opening the window. During playback, a one-shot timer posts one event at a time.

## Activate a button twice and replay

In a Linux x86-64 X11 session, change to `extk-1.2/` and prepare the [debug build](appdemo2.md#examples). The default window in a fresh working directory is 800 × 480. Leave the mouse still and keep the window size unchanged during recording and replay. Use demonstration data because the file can also contain typed characters.

```sh
bin="$PWD/out/dbg/appdemo2_x11_x64_a.bin"
work=$(mktemp -d) && (
    cd "$work" || exit 1
    printf '%s\n' 'key f1' 'widget PageWidgets/btn_inc' 'click 350 210' \
        'capture both.png' 'quit' | "$bin" --record count.inputs || exit 1
    cat count.inputs
    "$bin" --replay count.inputs
)
printf '%s\n' "$work"
```

When the terminal prints `replay finished`, read the counter and press Esc to exit. Open `both.png` in the printed directory and compare it with the replay result. Running `--record count.inputs` again in that directory fails at startup to protect the existing file.

## Match commands to lines in the recording

[`InputRecording::start()`](../../../../appdemo2/src/inputrecording.cpp) writes the `appdemo2-input-v1` header and registers a window filter at priority `1U`. Its `onInput()` records only recognized message types before a page or dialog handles them. Sending `key f1` first ensures that recording and replay start on the first page.

| Command during recording | Recorded events | Counter while recording | Counter on replay |
| --- | --- | ---: | ---: |
| `key f1` | `key_down`, [key value 112](../../../../libex2/extk/exmessage.h) | 40 | 40 |
| `widget PageWidgets/btn_inc` | None | 41 | 40 |
| `click 350 210` | `down` followed by `up` | 42 | 41 |
| `capture both.png` and `quit` | None | 42 | 41 |

The [widget command](../../../../appdemo2/src/widgetcommand.cpp) directly invokes the target's activation listener. The [`click` handler](../../../../appdemo2/src/appdemo2.cpp) sends a press and release with `EmitPtrEvent()`. During replay the window looks up the button at those coordinates again. A different window size or page may put a different widget there. To reproduce both increments, replace the `widget` line with another identical `click` command and record to a new file.

## Handle two events at the same time

Each row after the header contains seven fields in this order: elapsed milliseconds, event name, `wParam`, `lParam`, window coordinates x and y, and flags. The first recorded input sets the time origin. Even when both pointer rows have the same timestamp, they are handled separately in their order in the [`events` vector](../../../../appdemo2/src/inputrecording.h).

`scheduleReplay()` subtracts elapsed replay time from the target time, limits the delay to 1–60,000 ms, and sets a one-shot timer. `onReplay()` posts one event at a time. If an event opens a modal dialog that clears pending pointer input, the next recorded event remains available. An early callback reschedules the timer. If `ExPostMessage()` fails, the player leaves `next_event` unchanged and retries the same event after 1 ms.

## Distinguish completion from file errors

If the recording ends with the pointer down, the player cancels the press with `CancelPtrEvent()`. The window stays open after replay because the file contains no quit command. For an automated screenshot, wait for the completion message before sending separate `capture` and `quit` commands.

In the same shell, run the following commands to check that the app rejects an invalid recording. `prepare()` validates the entire file before opening a window. Cancellation flag `1` is allowed only on `up`, so the app should report `invalid recording event in bad.inputs:2` and exit with a nonzero status.

```sh
(
    cd "$work" || exit 1
    printf '%s\n' 'appdemo2-input-v1' '0 down 0 0 350 210 1' > bad.inputs
    "$bin" --replay bad.inputs
)
```

## Wrapping up

Even when both commands target the same button, the recorder skips `widget` and records `click`. To reach 42 on replay, record two `click` commands. Replay them with the same window size and starting page you used for recording.

This concludes the appdemo2 code walkthrough. The [apptetris walkthrough](apptetris-01.md) explores an example with a game screen. Thank you for reading to the end.

[Previous · 05](appdemo2-05.md) · [App contents](appdemo2.md) · [App index](README.md)
