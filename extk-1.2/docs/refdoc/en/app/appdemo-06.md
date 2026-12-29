# appdemo 06 · Console commands and shutdown

[appdemo](appdemo.md) · [App index](README.md) · [한국어](../../ko/app/appdemo-06.md)

## Overview

Read the widget list in the terminal where you started the app. Without interacting with the window, send the same command from a second terminal. Trace how commands from both terminals reach the same handler and how `halt` closes the window and saves settings.

**Key points**

- The Main Watch reads standard input and the FIFO. The GUI thread keeps a single command history for both input sources.
- Command callbacks with equal priority run from the most recently added, and returning `Ex_Break` ends the traversal.
- After `halt` stops the GUI loop, the GUI thread destroys the window and releases the display devices. Once the GUI thread exits, the main thread cleans up the FIFO, watchdog, and resources and saves settings to `ex2demo.ini`.

## Query state from two terminals

After [building the application](appdemo-01.md) on Linux with X11, start it in the first terminal from `extk-1.2/`. If `/tmp/appdemo.fifo` already exists, use standard input alone for this exercise.

This FIFO and standard input deliver commands to `appdemo`. [Run appcore](appdemo.md#run-appcore) and [Connect 4](appdemo.md#connect-4) send commands to `appcore` through private pipes for each child process.

```sh
(cd appdemo && ../out/dbg/appdemo_x11_x64_exgl_a.bin)
```

When the window opens, enter `enum` and `dp` on separate lines in the first terminal. The log prefixes commands from this source with `app:`. Run the following command in the second terminal only if this instance created the FIFO. The response appears in the first terminal with `cmd: enum`.

```sh
test -p /tmp/appdemo.fifo && printf 'enum\n' > /tmp/appdemo.fifo
```

Show the right panel with `Right Panel` along the bottom, then enter a blank line in the first terminal. The previous command runs again and `[*]` appears beside `pan2`. Both inputs share the same command history, so a blank line can repeat a command sent from the other terminal.

## Follow the input buffer into the callbacks

[WatchApp::startup()](../../../../appdemo/src/watch.cpp) calls `open_fifo()`, then registers standard input and the open FIFO with `startCommands()`. `WatchApp::on_cmdline()` forwards the buffer address to the GUI thread and returns `Ex_Remove` to suspend monitoring of that source. The main thread resumes monitoring when the GUI thread signals that it has finished using the buffer. In either direction, if the receiving queue is full, a 1 ms timer on the sender retries `post()` in order.

```text
Main  on_cmdline() → read() → deliveries.send(input) → post()
Gui   deliver() → onCommand() → dispatchCommand() → cmdline_callback_list.invoke()
Gui   acknowledgments.send(*input) → post() → Main  resume() → ioAdd()
```

Each source has a 512-byte buffer and reads up to 511 bytes at a time. On the GUI thread, `WatchGui::onCommand()` assembles lines from standard input and treats each FIFO read as one command. At EOF, the GUI thread processes the last command even if it lacks a trailing newline, then stops monitoring standard input. Wait for a log entry before sending the next FIFO command. `dispatchCommand()` trims whitespace and restores the previous command for a blank line. `strsplit()` stores up to 32 arguments in `argv`.

[WatchGui](../../../../appdemo/src/watch.h) stores four command callbacks in `ExCallback cbcmdline[4]`. The [command registration code](../../../../appdemo/src/appdemo.cpp) registers each callback directly at the same priority without using shared pool slots. [ExCallbackList](../api/ExCallback.md#excallbacklist) calls them in reverse registration order, starting with the fourth callback, `cmdline_coverage`, followed by `cmdline_window`, `cmdline_dprint`, and `cmdline_halt`. A handler returning `Ex_Break` ends traversal for that input.

| Command | Expected result |
| --- | --- |
| `dp` or `dprint` | Prints the current `dprint_verbose` value. Set it with `dp 3` and query it again. |
| `enum` | Prints the main window tree and total count. Check ancestor flags as in the [panel exercise](appdemo-02.md). |
| `scrcap` | Posts `CMD_SCREEN_CAPTURE`. This demo has no handler that saves an image. |
| `cov` | Checks invocation order, rebinding, early exit, and removal in a separate list. Prints `cov: PASS` when all five checks return 1. |
| `halt` | Requests loop termination with `gWatchGui.setHalt()`. |

## Verify shutdown and cleanup

Enter `halt` in the first terminal. After the [GUI loop](../../../../libex2/extk/exmodal.cpp) returns, the GUI thread calls `gWndMain->stopFrames()` to stop the animation, destroys any remaining window, removes command handlers, and stops touch recording. It then releases the output surface and calls `WatchGui::cleanup()` to close the display devices.

Once `ExApp::runGui()` joins the GUI thread and returns, the main thread calls `WatchApp::cleanup()` to stop monitoring standard input and clean up the FIFO and watchdog. It releases resources with `finiRes()` and, if display initialization succeeded, calls [saveEnv()](../../../../appdemo/src/env.cpp) to write the settings to `appdemo/ex2demo.ini`. Finally, it calls `gWatchApp.fini()` and `ExApp::fini()` in that order. Look for `WatchGui::cleanup` and `fini(0)` in the normal shutdown log.

The application keeps running if `mkfifo` fails because the path already exists. Leave the existing entry in place and send commands to standard input. During shutdown, `fini_fifo()` compares the device and inode numbers of the open file with those of the current path. It removes the entry only if both numbers match. Use `halt` for this exercise. Pressing `Ctrl+C` can exit immediately, skipping both the settings save and FIFO cleanup.

## Wrapping up

Standard input and the FIFO share the last command. Send `enum` to the FIFO from the second terminal, then enter a blank line in the first terminal to see the widget tree again. On `halt`, the app cleans up the FIFO it created and saves its settings.

This concludes the appdemo code walkthrough. The [appdemo2 walkthrough](appdemo2-01.md) explores an example that also uses libextk widgets. Thank you for reading to the end.

[Previous · 05](appdemo-05.md) · [App contents](appdemo.md) · [App index](README.md)
