# appdemo2 01 · From a command to the first frame

[appdemo2](appdemo2.md) · [App index](README.md) · [한국어](../../ko/app/appdemo2-01.md)

## Overview

What does `capture` save if you send it as soon as the app starts? Capture the Widgets page. On the About page, request a capture with the same filename and then another with a new name. Compare the two PNG files with the log to check the result of each request.

**Key points**

- The app delivers each `capture` request as a window message. `LcdOut::capturePng()` calls `flush()` to apply pending changes and saves the canvas as a PNG only if rendering succeeds.
- `WndMain::start()` builds the canvas and widget tree and runs the initial layout in a `WM_CREATE` filter. Commands sent in advance from the shell are processed afterward in `ExMainLoop()`.
- If the file already exists, the request fails and leaves the file unchanged. Automated tests should check both the `capture: saved` path and the exit code.

## Check two images and one failed request

Start in `extk-1.2/` in an X11 session on x86-64 Linux. Use the default debug build and run in a new working directory to preserve existing settings and captures.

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

[`WatchApp::runApp()`](../../../../appdemo2/src/appdemo2.cpp) initializes the Main Watch with `init(16U, 0U)` on the main thread, then calls `initEnv()` and `initRes()` in that order. After `WatchApp::startup()` registers command inputs, `ExApp::runGui()` runs `gWatchGui.runGui()` on a new GUI thread. The main thread handles command inputs and timers in `process()`.

`WatchGui::runGui()` prepares the display devices with `startup()` and registers the command callbacks. After `gLcdOut.init()` succeeds, `beginEnvSession()` updates the settings baseline to reflect the actual display size. The GUI thread then creates `WndMain`. `run_window()` attaches output callbacks to the window and calls `window.start(gWatchApp)`. The display timer in `WndMain` runs on the Main Watch passed as an argument. [`WndMain::start()`](../../../../appdemo2/src/view/wndmain.cpp) builds the canvas and widget tree. Its one-shot `WM_CREATE` filter runs the initial layout, so buttons get their positions even if the window and canvas already have identical dimensions.

Once `run_window()` sets `ExApp::mainWnd`, the application can register the X11 event reader. It starts recording or replay if requested, calls `window.flush()`, and enters `ExMainLoop()`. Commands already waiting in the shell pipe run in callbacks of this loop.

When the GUI loop ends, the GUI thread stops the display timer, finishes recording or replay, destroys the window, releases the output surface, and calls `WatchGui::cleanup()`. Once `ExApp::runGui()` joins the GUI thread and returns, the main thread calls `WatchApp::cleanup()` and `finiRes()` to release command inputs and resources. On success, it saves settings with `saveEnv()`. Finally, it calls `fini()` and `ExApp::fini()` in that order.

## Follow a command line to the canvas

| Processing step | Data and next action |
| --- | --- |
| [`WatchApp::read_commands()`](../../../../appdemo2/src/watch.cpp) | Collects complete lines from one read in `CommandInput::lines` for each source. A `post()` notifies the GUI thread, where `WatchGui::on_commands()` starts the timer. |
| `on_pending_command()` | Takes one line from the front when the GUI queue has room for the [maximum of ten messages per command](../../../../appdemo2/src/message.h). Otherwise it checks again on the next tick. After running the last line, the callback asks the Main Watch to resume reading. |
| `run_cmdline()` → `cmdline_app()` | `page 2` posts `WM_COMMAND` with `CMD_PAGE_SHOW` and page number 2. `capture` takes the rest of the line as one path, preserving embedded spaces. |
| [`queueCapture()` → `onHandler()`](../../../../appdemo2/src/view/wndmain.cpp) | Stores the request ID and a copy of the path in `capturePaths`. The handler uses `wParam` from `WM_APP_CAPTURE` to retrieve the path and erase the entry. |

The command string goes out of scope before the timer callback returns. Copying each path into a [`std::map<uint32, std::string>`](../../../../appdemo2/src/view/wndmain.h) lets the window select the correct file later. If posting fails, the code removes only the entry it added.

## Distinguish the PNG from the display

[`LcdOut::capturePng()`](../../../../appdemo2/src/lcdout.cpp) creates a file only if the path is unused. It calls `flush()` to apply pending changes and writes the window canvas as a PNG if `frameFailed()` returns `false`. The PNG shows the image before any rotation for the fb0 panel. If rendering, writing, or closing the file fails, the function tries to remove the new file.

In automated tests, check both the process exit status and the path reported by `capture: saved`. The app can exit successfully even if a file with that name already exists. A test that checks only for file existence could mistake an old image for a new capture.

## Wrapping up

The app finishes the initial layout before it processes commands sent early from the shell. Later commands still run if a capture fails. In automated tests, check the `capture: saved` log for each requested path.

The next article covers pointer input and button repeat. Thank you for reading.

[App index](README.md) · [App contents](appdemo2.md) · [Next · 02](appdemo2-02.md)
