# extkbldr 05 · Project links and modal dialogs

[extkbldr](extkbldr.md) · [App index](README.md) · [한국어](../../ko/app/extkbldr-05.md)

## Overview

In the [settings example](../../../../extkbldr/ui/settings-project/settings-demo.xml), click **설정 열기** (Open settings) at the top right. The background dims and focus moves into the centered dialog. Clear **알림 받기** (Notifications), click **일반 콜백 예제** (Callback example) in the background, press **닫기** (Close), then open the dialog again.

**Key points**

- `EtProject::load()` reads the modules, and `validLink()` checks the source widget and link direction.
- In its click callback `EtProjectView` checks the view and widget lifetimes and the active module, then opens a modal dialog with `openDialog()`.
- Each opening creates the dialog anew from its module, so the application must keep any values it wants to show again.

## Navigate from the startup screen to the dialog

Run from `extk-1.2/` on Linux X11. Check that the first command reports two modules and two links.

```sh
bin=./out/dbg/extkbldr_x11_x64_a.bin
project=extkbldr/ui/settings-project/settings-demo.xml
"$bin" check "$project"
"$bin" preview "$project"
```

![The settings dialog above a dimmed startup screen with focus on the first check box](img/extkbldr-settings-dialog.png)

Clicking the background leaves the startup button inactive. On reopening, Notifications is checked and **도움말 표시** (Show hints) is clear. Each opening builds a new screen from the module. To retain a user preference, store it in the application and reapply it when the module opens.

## Locate the file responsible for each action

| File | Contents | Behavior to observe |
| --- | --- | --- |
| [settings-demo.xml](../../../../extkbldr/ui/settings-project/settings-demo.xml) | Startup module `main` and two `Link` entries | `main.btnSettings` opens `settings` and `settings.btnClose` closes it. |
| [main.xml](../../../../extkbldr/ui/settings-project/main.xml) | The 800 × 480 startup screen | `btnSettings` uses a project link. `btnAction` names the handler `showMessage`. |
| [settings.xml](../../../../extkbldr/ui/settings-project/settings.xml) | A 440 × 264 screen with two check boxes | Only `chkNotifications` begins with `checked="true"`. |

[EtProject::load()](../../../../libextk/etproject.cpp) reads each module’s model. `validLink()` checks the source widget ID and support for clicks. An open link must lead from a `Window` to a `Dialog`. A close link belongs to a `Dialog` and takes no target. Validation rejects an ordinary `onClick` handler and a link on the same button.

## Follow the click and modal focus

1. [EtProjectView::build()](../../../../libextk/etprojectview.cpp) creates a `stage` under the parent and attaches the startup `EtDoc`. `State::bindLinks()` registers an `EtEvent::Click` callback on each link source in the module.
2. On a click, the callback checks that the view is still mounted, the widget is alive, and the link belongs to the active module. The startup links are eligible only when `activeDialog` is empty.
3. `openDialog()` dismisses combo popups and creates an `EtDialog` backdrop. It builds a new `EtDoc` underneath, binds its links, and starts modal input. If a callback changes the dialog during this sequence, the changed `dialogRevision` stops the older open operation.
4. When `closeDialog()` runs, `closeMountedDialog()` clears the active ID and destroys the backdrop. A local reference keeps the document alive through destruction notifications. Releasing modal input makes the startup screen interactive again.

## Check placement and event results

`resizeDialog()` caps each dimension at the parent’s size and divides the remaining space in half. At 800 × 480, the top left is `((800−440)/2, (480−264)/2) = (180, 108)`. Resizing the window recalculates the backdrop and dialog geometry.

Open the project in the editor and press `Ctrl+T`. [buildProjectTest()](../../../../extkbldr/src/editwin.cpp) wires ordinary handlers and links to different status messages. Look for `showMessage` after clicking Callback example, and `main.btnSettings` with target `settings` after clicking Open settings. The [project test](../../../../extkbldr/test/project_main.cpp) also shows which widgets can be looked up before and after opening the dialog.

## Wrapping up

Screen transitions are declared as XML links, so dialogs open and close without any code. Together, the lifetime and `dialogRevision` checks keep the dialog safe under repeated clicks and nested callbacks.

The next article covers generating, building, and running code from a project. Thank you for reading.

[Previous · 04](extkbldr-04.md) · [App contents](extkbldr.md) · [Next · 06](extkbldr-06.md)
