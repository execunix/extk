# extkbldr 01 · From XML to the first editor frame

[extkbldr](extkbldr.md) · [App index](README.md) · [한국어](../../ko/app/extkbldr-01.md)

## Overview

Select **적용** (Apply) on the [demo screen](../../../../extkbldr/ui/demo.xml). The tree highlights the `Button btnApply` row in blue, and eight resize handles appear on the canvas. The **콜백** (Callbacks) tab on the right shows `applyClicked` beside `onClick`. Follow how all three views locate the same button.

**Key points**

- The tree row, the canvas resize handles, and the callback tab are all drawn from the same selection path.
- `UiPath` is an index array that counts only widget children from the root, so use the ID to select the same widget after reopening.
- `frame()` rebuilds only what the `needDesign`, `needPanels`, and `needOverlay` flags request.

## Capture the screen and the editor

[Build the editor](extkbldr.md#examples) and run these commands from `extk-1.2/` on Linux x86-64. They work without an X server. Open the output directory and compare both PNGs.

```sh
bin=./out/dbg/extkbldr_x11_x64_a.bin
xml=extkbldr/ui/demo.xml
work=$(mktemp -d)
"$bin" check "$xml"
"$bin" render "$xml" -o "$work/screen.png"
"$bin" edit "$xml" --select btnApply --tab callbacks --snapshot "$work/editor.png"
echo "$work"
```

`check` validates the document. `screen.png` contains the 800 × 480 screen. `editor.png` also captures the selected row, inspector tab, and toolbar. On X11, omit `--snapshot` and its path from the edit command to interact with the editor.

![The editor highlights btnApply in the tree and shows applyClicked in the Callbacks tab](img/extkbldr-apply.png)

## Three representations of the button

After [`runEdit()`](../../../../extkbldr/src/main.cpp) parses the options, [cmdEdit()](../../../../extkbldr/src/editwin.cpp) chooses a document type. It loads an existing screen XML file with `UiEditor::load()`. For a project it resolves the startup module first. Opening the same XML with `--text` routes it to the source editor, so combining that option with `--select` is an error.

| Stage | Data | Locating the button |
| --- | --- | --- |
| [UiEditor](../../../../extkbldr/src/editor.h) | An `ExXmlNode` tree with string attributes | `selectById()` compares `id` values and selects a `UiPath`. |
| [UiEditor::model()](../../../../extkbldr/src/editor.cpp) | An `ExModel` parsed from the serialized XML | The model checks property types and events and resolves resources relative to the document directory. |
| [ExDoc::buildIsolated()](../../../../libex2/exux/exdoc.cpp) | Live widgets attached to the preview host | `rebuildItems()` pairs the path with a widget pointer and a rectangle on the screen. |

A `UiPath` is an array of indices from the root to the selected widget. At each level, skip `Resources` and count **only child widgets**, starting at zero. The `controls` panel has index 1, immediately after `header`. Within the panel, `btnApply` has index 7, immediately after the slider. Its path is `[1, 7]`. Inserting an earlier sibling changes the index. Use the ID to select the same button after reopening a file.

## The initial frame and the selection update

1. On the GUI thread started by [`ExHost::runGui()`](../api/ExHost.md#rungui), `cmdEdit()` creates an `ExHost` and an `EditorView` and calls `frame()`. With `--snapshot`, the same work runs on the main thread. When `needDesign` is set, `rebuildDesign()` reads the model and builds the preview root.
2. The editor applies `--select` and calls `setTab()` to show callbacks, then calls `frame()` again. `needPanels` triggers updates to the tree and inspector. `needOverlay` refreshes the selection marks.
3. Snapshot mode saves a PNG with `renderPng()` and exits. Interactive mode links receivers bound to the view's lifetime to gates including `onKey`, `onPointerDown`, and `onResize`. The host calls the same `frame()` from `onFrame` as events arrive.

At 75%, the preview measures 600 × 360. For each axis, the editor computes `(original size × percentage + 50) / 100` with integer division and clamps the result to at least 1. The XML dimensions stay intact.

## Diagnose a missing selection

Repeat the capture with `--select badID`. The editor prints `no widget with id` to standard error and can still exit with status 0 if it writes the PNG. An automated check should inspect diagnostics, the selected tree row, and the callback name as well as the exit status.

## Wrapping up

A single PNG saved with `--snapshot` shows the selected tree row, the resize handles on the canvas, and the callback name. The editor can save a PNG even for an invalid ID. Check standard error in automated tests too.

The next article covers hit testing and drag placement. Thank you for reading.

[App index](README.md) · [App contents](extkbldr.md) · [Next · 02](extkbldr-02.md)
