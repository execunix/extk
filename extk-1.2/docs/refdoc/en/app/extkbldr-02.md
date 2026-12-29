# extkbldr 02 · Hit testing and drag placement

[extkbldr](extkbldr.md) · [App index](README.md) · [한국어](../../ko/app/extkbldr-02.md)

## Overview

Open the [demo from chapter 01](extkbldr-01.md) interactively, enable **격자/스냅** (Grid/Snap), and set the preview to 100%. Drag the **적용** (Apply) button slightly to the right from its center. The selection follows the button. Release the mouse button and press `Ctrl+Z` once to restore the original position.

**Key points**

- To select a widget, `hitTest()` scans the parent-first array in reverse. It returns the index of the first widget whose `clip` contains the click.
- `canvasMove()` computes the offset from the start point every time, so rounding errors do not accumulate.
- `canvasRelease()` finds the new parent under the drop point but excludes the selection and its descendants to prevent cycles.

## Find the widget under the pointer

Use the top-left corner of the design screen as `(0, 0)`, excluding the toolbar and canvas margins. In [demo.xml](../../../../extkbldr/ui/demo.xml), `controls` starts at `(20, 76)` and `btnApply` starts at `(20, 312)` inside it. Adding these origins gives `(40, 388)` on the design screen. The button measures 160 × 48, so `(120, 412)` hits the center.

[EditorView::rebuildItems()](../../../../extkbldr/src/editwin.cpp) visits parents first. Each `EditorItem` stores the rectangle `rc` in absolute coordinates. The intersection of `rc` and the parent’s visible region defines `clip`. In `HitMode::Widget`, `hitTest()` scans the array in reverse and returns the index of the first item whose `clip` contains the click, or `-1` if none matches. A click inside both a child and its parent panel selects the child. The child receives no clicks outside the parent’s visible region.

## Distinguish a press from a drag

[canvasPress()](../../../../extkbldr/src/editwin.cpp) commits the active field and stores the starting point in `pressPt`. An armed palette item starts creation. A handle on the selection starts resizing. Pressing inside a selected widget prepares a move. Hold `Ctrl` or `Shift` while clicking siblings to change a multiple selection.

| Event | Calculation | Visible result |
| --- | --- | --- |
| Press the left button | Store the selection bounds in `origLocal` and the individual rectangles in `dragRects`. | Handles appear. |
| Move 1 right and 1 down | Wait while `abs(dx) + abs(dy)` is below 3. | The button stays in place. |
| Move 7 right and 5 down from the start | Add the displacement to get `(27, 317)` and round to the [nearest multiple of 4](../../../../extkbldr/src/editorstyle.h). | The status bar reports `28, 316` and `160 × 48`. |
| Release in the same panel | `setGeometries()` applies the final rectangles to the document. | Both `x` and `y` change in the inspector. |

`canvasMove()` measures every displacement from the initial press. Repeatedly adding rounded intermediate movements would accumulate errors or lose small movements. During the drag, the editor passes rectangles from `previewRects` to each live widget’s `setGeometry()`. A group move uses the same displacement for every item. A group resize scales offsets and sizes by the horizontal and vertical ratios of the selection bounds, keeping each dimension at least 1.

## Drop into another panel

`canvasRelease()` looks for a new parent at the release point. The `DropParent` test considers visible containers and excludes each selected path and every path beginning with it. The exclusion prevents a parent from becoming a child of its own descendant.

Move **Apply** into the `status` panel on the right. If the button’s top left reaches `(440, 388)` on the design screen, subtract the new panel origin `(410, 76)` to get `(30, 312)` in the XML. After [UiEditor::moveMany()](../../../../extkbldr/src/editor.cpp) succeeds, the selection receives the new paths. Check the new parent in the tree, then undo the move.

## When placement does not start

If the editor is in test mode, press `Ctrl+T` to return to design mode. When zoomed out, you can select widgets but cannot move or resize them. Set the zoom to 100%, choose `Button` in the palette, and click the canvas once. When both dimensions of the creation rectangle are below 6, `defaultSize()` supplies the initial size and `addWidget()` inserts the widget into the container at the press point.

## Wrapping up

When you drag a button to another panel, the editor converts the screen coordinates to coordinates relative to the new parent. Check the new parent in the tree and press `Ctrl+Z` once to restore the previous parent and position.

The next article covers property validation and undo. Thank you for reading.

[Previous · 01](extkbldr-01.md) · [App contents](extkbldr.md) · [Next · 03](extkbldr-03.md)
