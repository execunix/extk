# appdemo 06 · Console commands and shutdown

[appdemo](appdemo.md) · [App index](README.md) · [한국어](../../ko/app/appdemo-06.md)

## Overview

Read the widget list in the launching terminal, then send the same command from a second terminal without touching the window. Trace how the two input sources reach the same handler and how `halt` closes the window and saves settings.

**Key points**

- Standard input and the FIFO both connect to `WatchApp::on_cmdline()` and share one command history.
- Command callbacks with equal priority run from the most recently added, and returning `Ex_Break` ends the traversal.
- `halt` destroys the window, shuts down the devices and watches in order, and saves settings to `ex2demo.ini`.

## Query state from two terminals

After [building the application](appdemo-01.md) on Linux with X11, start it in the first terminal from `extk-1.2/`. If `/tmp/appdemo.fifo` already exists, use standard input alone for this exercise.

```sh
(cd appdemo && ../out/dbg/appdemo_x11_x64_a.bin)
```

When the window opens, enter `enum` and `dp` on separate lines in the first terminal. The log prefixes commands from this source with `app:`. Run the following command in the second terminal only if this instance created the FIFO. The response appears in the first terminal with `cmd: enum`.

```sh
test -p /tmp/appdemo.fifo && printf 'enum\n' > /tmp/appdemo.fifo
```

Show the right panel with `btns0-1` along the bottom, then enter a blank line in the first terminal. The previous command runs again and `[*]` appears beside `pan2`. Both inputs share the same command history, so a blank line can repeat a command sent from the other terminal.

## Follow the input buffer into the callbacks

[WatchApp::startup()](../../../../appdemo/src/watch.cpp) registers standard input with `ioAdd()` and calls `open_fifo()`. It connects the FIFO to the same `WatchApp::on_cmdline()` handler.

```text
stdin → std::cin.getline() ┐
                           ├→ strtrim() → cmd_bk → strsplit()
FIFO  → read()             ┘    → cmdline_callback_list.invoke(&argc, argv)
```

`cmdline` holds 512 bytes and `argv` holds 32 pointers. Standard input reads one line at a time. A FIFO read takes up to 511 bytes and treats the entire result as a single command. Multiple commands in one write are not split at newlines. Wait for one log entry before sending the next command.

The [command registration code](../../../../appdemo/src/appdemo.cpp) adds three callbacks with the same priority. [ExCallbackList](../../../../libex2/excallback.cpp) runs the newest entry first among equal priorities. After `cmdline_coverage` returns `Ex_Continue`, the list tries `cmdline_dprint` followed by `cmdline_halt`. A handler returning `Ex_Break` ends traversal for that input.

| Command | Expected result |
| --- | --- |
| `dp` or `dprint` | Prints the current `dprint_verbose` value. Set it with `dp 3` and query it again. |
| `enum` | Prints the main window tree and total count. Check ancestor flags as in the [panel exercise](appdemo-02.md). |
| `scrcap` | Posts `CMD_SCREEN_CAPTURE`. This demo has no handler that saves an image. |
| `halt` | Requests loop termination with `gWatchApp.setHalt()`. |

## Verify shutdown and cleanup

Enter `halt` in the first terminal. When the [main loop](../../../../libex2/exwatch.cpp) returns, the app destroys and collects the remaining window, then stops touch recording and the watchdog. It releases the output surface and the Map, Dev, and Gui watches in order, then calls [saveEnv()](../../../../appdemo/src/env.cpp) to write `appdemo/ex2demo.ini`. Look for `WatchApp::cleanup` and `fini(0)` in the normal shutdown log.

The application keeps running if `mkfifo` fails because the path already exists. Leave the existing entry in place and use standard input. During shutdown, `fini_fifo()` compares the device and inode numbers of the open file with those of the current path. It removes the entry only if both numbers match. Use `halt` here because the immediate exit path taken by `Ctrl+C` can skip settings persistence and FIFO cleanup.

## Wrapping up

Console commands query widget state and control the application without touching the screen, which is especially useful on target boards where screen input is awkward. The regular shutdown sequence also saves settings and cleans up the FIFO safely.

This concludes the appdemo commentary. The example that adds libextk widgets continues in the [appdemo2 commentary](appdemo2-01.md). Thank you for reading to the end.

[Previous · 05](appdemo-05.md) · [App contents](appdemo.md) · [App index](README.md)
