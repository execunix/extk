# extkbldr 03 · Property validation and undo

[extkbldr](extkbldr.md) · [App index](README.md) · [한국어](../../ko/app/extkbldr-03.md)

## Overview

Change the caption of **적용** (Apply), then enter an ID already in use on the same screen. The new caption remains visible and the editor rejects the duplicate ID. Check which value a single undo restores.

**Key points**

- `applyAttr()` receives the property name and value as strings. `UiEditor::setAttr()` or `setAttrs()` validates the new value.
- The editor adds the previous XML to the undo stack only if the revised document loads as an `ExModel`. Rejected changes leave the stack intact.
- The editor uses `savedXml` to identify unsaved edits and compares `originalXml` with the file on disk to detect external changes.

## Compare an accepted edit with a rejected edit

Run this from `extk-1.2/` on X11. You can finish the exercise without saving the sample.

```sh
bin=./out/dbg/extkbldr_x11_x64_a.bin
"$bin" edit extkbldr/ui/demo.xml --select btnApply --tab props
```

1. Set `text` to `Apply` in the inspector and press `Enter`. The caption changes.
2. Enter `btnReset`, the neighboring button’s name, as the `id` and commit it. Check the duplicate diagnostic in the status bar. The original `btnApply` ID and the new `Apply` caption both remain.
3. Select the button again on the canvas and press `Ctrl+Z`. The caption returns to **적용**. Press `Ctrl+Y` to restore `Apply`. The rejected ID change consumes no undo step.

## Follow a property row into the XML

[EditorView::applyAttr()](../../../../extkbldr/src/editwin.cpp) receives a name and a string value from sources such as a field’s `onCommit` or a switch’s `Change`. It rejects edits in test mode. If a widget is the source of a project link, remove the link on the Callbacks tab before changing its ID or adding an `onClick` handler.

A single selection goes to [UiEditor::setAttr()](../../../../extkbldr/src/editor.cpp). A multiple selection goes to `setAttrs()`. Regardless of selection order, `rebuildInspector()` shows only properties with the same name and type on all selected widgets. Follow these checks for a single widget.

| Input | Check | What a failure means |
| --- | --- | --- |
| Node and class | `node()` and `classOf()` locate the target. An empty value returns immediately only if the attribute is absent. Other values return immediately if unchanged. | Select the widget again if its path is invalid. |
| Event | `exEventFromAttr()` classifies it, then `hasEvent()` and `exIsIdentifier()` check support and syntax. | A hyphen in a handler name such as `apply-clicked` is invalid. |
| Property | `findProp()` looks up its definition and `exParseValue()` checks the type. | The required root `w` and `h` cannot be cleared. |
| ID | Check identifier syntax and search the document’s list of IDs. | Even children of different parents need unique IDs in one document. |

In [demo.xml](../../../../extkbldr/ui/demo.xml), `<Image id="photo" …/>` inside `<Resources>` registers a resource. On the screen, `<Image id="preview" …/>` and `<Label id="title" …/>` both create `ExLabel` widgets. The `preview` widget displays `photo`. Set `src` to `photo` and `fit` to `contain` on `title` to display the title over the image. Clear `src` to show just the title. The [XML button](../api/ClassHierarchy.md#palette-and-xml-tags) `btnApply` is an `ExXmlButton`, which supports neither `src` nor `fit`.

An empty value removes an optional attribute so its default applies. For example, `anchor=""` leaves all edges free. Press × to remove the attribute and restore `left,top`. On failure the view sets `needPanels` to show the document value again on the next frame.

## Restore an entire document

The editor captures `before = toXml()` immediately before mutating an attribute. If `commitOrRevert()` can read the entire new document as an `ExModel`, it pushes `before` onto `undoStack` and clears `redoStack`. Above 200 entries it drops the oldest one. If validation fails, it reports the first error and calls `restore(before)` to recover the tree.

`undo()` puts the current XML on the redo stack and restores the previous XML. `redo()` reverses the roles of the stacks. For a project, `cmdUndo()` also checks project links against the restored screen. If the change would break a link, it reapplies the edit and reports why.

## Distinguish a save conflict from a validation error

[UiEditor::save()](../../../../extkbldr/src/editor.cpp) distinguishes edits in the editor from changes on disk. It compares the current document with `savedXml`, the serialized state at the last save. `originalXml` holds the exact bytes from the last load or save. When saving an existing standalone screen back to the same file, an external change or deletion stops the write. Use `Ctrl+Shift+S` to preserve the work under a different name.

If you specify a new path with `edit new.xml`, `hasDiskCopy()` remains false until the first save. Even before any edits, pressing `Ctrl+G` saves the XML before generating code. If a file appears at that path in the meantime, the editor asks before overwriting it. Saving to another folder reloads resources with relative paths from the new folder in the design view.

This [duplicate ID fixture](../../../../extkbldr/test/bad/duplicate_id.xml) fails even without external changes. The checker reports the second `a` at line 4 and exits with status 1.

```sh
./out/dbg/extkbldr_x11_x64_a.bin check extkbldr/test/bad/duplicate_id.xml
```

## Wrapping up

If the editor rejects a duplicate ID, press `Ctrl+Z` to restore the button caption you just changed. If the editor detects an external change when you save, use `Ctrl+Shift+S` to save under another name and keep both versions.

The next article covers text editing and Korean search. Thank you for reading.

[Previous · 02](extkbldr-02.md) · [App contents](extkbldr.md) · [Next · 04](extkbldr-04.md)
