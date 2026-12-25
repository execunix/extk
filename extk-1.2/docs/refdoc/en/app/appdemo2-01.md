# appdemo2 01 · From a command to the first frame

[appdemo2](appdemo2.md) · [App index](README.md) · [한국어](../../ko/app/appdemo2-01.md)

## Overview

What does a `capture` command save when the shell sends it before the window opens? Save the Widgets and About pages in succession, then check what happens when a request for the second page reuses the first filename. Trace when the application reads the command and when it finishes drawing.

**Key points**

- A `capture` request travels as a window message. `LcdOut::capturePng()` applies pending changes with `flush()` and writes the canvas as a PNG.
- `WndMain::start()` builds the canvas and widget tree and runs the initial layout in a `WM_CREATE` filter. Commands sent in advance from the shell are processed afterward in `ExMainLoop()`.
- A repeated request for an existing file name fails instead of overwriting, so automation should check the `capture: saved` path together with the exit code.

## Check two images and one failed request

Start in `extk-1.2` in an X11 session on x86-64 Linux. Use the default debug build and run in a new working directory to preserve existing settings and captures.

```sh
make -C appdemo2 CONF_X11=y
bin="$PWD/out/dbg/appdemo2_x11_x64_a.bin"
work=$(mktemp -d) && (
    cd "$work" || exit 1
    printf '%s\n' 'capture first.png' 'page 2' 'capture first.png' \
        'capture about page.png' 'quit' | "$bin" > run.log 2>&1 || exit 1
    grep 'capture: saved' run.log
    test -s first.png && test -s 'about page.png'
)
printf '%s\n' "$work"
```

In the printed directory, open `first.png` to see the counter at its initial value of 40. The logo on the About page should appear in `about page.png`. Expect two success messages in `run.log` and one error for the duplicate filename. The application handles the third capture even after the second request fails.

## State established before the first command

[`app_main_proc()` and `run_window()`](../../../../appdemo2/src/appdemo2.cpp) prepare the GUI watch and attach output callbacks to the window. [`WndMain::start()`](../../../../appdemo2/src/view/wndmain.cpp) builds the canvas and widget tree. Its one-shot `WM_CREATE` filter runs the initial layout, so buttons get their positions even if the window and canvas already have identical dimensions.

Once `run_window()` sets `ExApp::mainWnd`, the application can register the X11 event reader. It starts recording or replay if requested, calls `window.flush()`, and enters `ExMainLoop()`. Commands already waiting in the shell pipe run through callbacks in this loop.

## Follow a command line to the canvas

| Processing step | Data and next action |
| --- | --- |
| [`WatchApp::read_commands()`](../../../../appdemo2/src/watch.cpp) | Appends complete lines from each input source to `pending_commands`. The first line in an empty queue starts the command timer. |
| `on_pending_command()` | Takes one line from the front when the GUI queue has room for the [maximum of ten messages per command](../../../../appdemo2/src/message.h). Otherwise it checks again on the next tick. |
| `run_cmdline()` → `cmdline_app()` | `page 2` posts `WM_COMMAND` with `CMD_PAGE_SHOW` and page number 2. `capture` takes the rest of the line as one path, preserving embedded spaces. |
| [`queueCapture()` → `onHandler()`](../../../../appdemo2/src/view/wndmain.cpp) | Stores the request ID and a copy of the path in `capturePaths`. The handler uses `wParam` from `WM_APP_CAPTURE` to retrieve the path and erase the entry. |

The line buffer is reused when more input arrives. Copying each path into a [`std::map<uint32, std::string>`](../../../../appdemo2/src/view/wndmain.h) lets the window select the correct file later. If posting fails, the code removes just the entry it added.

## Distinguish the PNG from the display

[`LcdOut::capturePng()`](../../../../appdemo2/src/lcdout.cpp) creates a file exclusively, calls `flush()` to apply pending changes, and writes the window canvas as a PNG. Panel rotation on fb0 leaves the file unchanged. If writing or closing the stream fails, the function attempts to delete the new file.

In automation, check the path reported by `capture: saved` along with the process exit status. The application can exit successfully after encountering an existing file. A test that checks only for file existence could mistake an old image for a new capture.

## Wrapping up

Because a capture saves the screen after pending changes are applied, the result is reliable even when commands are sent in advance. Existing files are never overwritten, so checking the saved path clearly separates old results from new ones.

The next article covers pointer input and button repeat. Thank you for reading.

[App index](README.md) · [App contents](appdemo2.md) · [Next · 02](appdemo2-02.md)
