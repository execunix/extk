# extkbldr 04 · Text editing and Hangul search

[extkbldr](extkbldr.md) · [App index](README.md) · [한국어](../../ko/app/extkbldr-04.md)

## Overview

In `A한B`, the letter `B` is the third visible character, and its byte offset in the original UTF-8 buffer is 10. See how the editor distinguishes character positions from byte offsets when searching Korean text and moving the cursor to a match.

**Key points**

- The editor normalizes the query and file contents to NFC and converts uppercase ASCII letters to lowercase before comparing them. It records matches by character position.
- `TextEditor::goTo()` converts the same character position into a byte offset in the original text and moves the caret.
- Preedit text leaves the source unchanged. When you commit the text, `replace()` updates the buffer and edit history.

## Compare source text with search results

Run this in Bash from `extk-1.2/` on Linux x86-64 with X11. The first line spells a Korean syllable with separate leading, vowel, and trailing jamo. The second uses a precomposed syllable. The third uses compatibility jamo.

```sh
work=$(mktemp -d)
printf 'A\xe1\x84\x92\xe1\x85\xa1\xe1\x86\xabB\nA한B\nAㅎㅏㄴB\n' > "$work/words.txt"
./out/dbg/extkbldr_x11_x64_a.bin edit "$work/words.txt" --view search
```

1. Enter `한` in the search field and press `Enter`. The first two lines match at column 2. The compatibility jamo on the third line are excluded.
2. Change the query to `b`. Both of the first two lines match at column 3. ASCII case folding lets the lowercase query find uppercase `B`.
3. Select the first result and press `Enter`. The caret lands before `B`. The column is a one-based character position. It may differ from the number of fixed-width cells used to draw the text.

## Map a search match back to the source

[EditorView::search()](../../../../extkbldr/src/workbench.cpp) passes the current directory and query to [searchWorkFiles()](../../../../extkbldr/src/workfiles.cpp). The search function [normalizes the query and file contents to NFC](../api/ExTextLayout.md#exnormalizenfc) and converts uppercase ASCII letters to lowercase. `findLines()` locates the first match per line. A binary search over the offsets from `exGraphemeBoundaries()` determines which grapheme contains the match.

| Representation of line one | Byte offsets of boundaries | Location of `B` |
| --- | --- | --- |
| Original `A한B` | `0, 1, 10, 11` | Offset 10 |
| Search buffer `a한b` | `0, 1, 4, 5` | Offset 4 |
| `SearchHit` | File path, original excerpt, line, and column | Line 1, column 3 |

Using the same grapheme ordinal in the source recovers the position even when byte lengths differ. [TextEditor::goTo()](../../../../extkbldr/src/texteditor.cpp) gets the start of the line from `lines` and uses `Row::byte()` to translate the column into a source byte offset. Search reads files on disk, so unsaved edits are absent from the results.

## Preserve a selection during composition

Select `B` and compose a syllable with a Korean input method. On a [`Preedit` event](../api/ExTextInput.md), `textInput()` updates `preedit` and its cursor. Cancellation or loss of focus clears the temporary display and preserves the source. A commit replaces the range between the smaller and larger of `anchor` and `caret` in a single operation.

`replace()` records the old cursor, start offset, removed text, and inserted text in an [Edit record](../../../../extkbldr/src/texteditor.h). `apply()` updates the buffer and calls `indexLines()` to rebuild line starts. It adjusts the caret to a grapheme boundary because the edit may join neighboring clusters. `Ctrl+Z` restores the removed text and previous selection. `Ctrl+Y` applies the insertion again.

## Diagnose missing matches and rejected edits

- Search stops at 4,096 entries, 8 MiB, or 500 matching lines. Open a subdirectory, repeat the search, and check the status message.
- The Text tab opens files up to 2 MiB including the UTF-8 BOM. This limit does not apply to other modules’ XML files read to validate project links. History holds up to 512 edits. Once the removed and inserted strings exceed 8 MiB in total, the editor drops the oldest records.
- When you reopen the same file or save it on the Design tab with no unsaved edits on the Text tab, `loadFile()` compares the BOM and contents. It reloads changed data and preserves the selection and undo history when the bytes match.
- When saving to the same path, `saveFile()` compares the original buffer plus BOM with the disk contents. If the project XML has changed externally, `saveText()` stops before writing the module source. Save under another name if an external edit is detected. The normalized search string is never written back.

## Wrapping up

The byte offset of `B` differs between the two lines because the first uses separate jamo and the second uses a precomposed syllable. The editor records each match by character position and maps it back to the original text. The caret lands before the third character on both lines.

The next article covers project links and modal dialogs. Thank you for reading.

[Previous · 03](extkbldr-03.md) · [App contents](extkbldr.md) · [Next · 05](extkbldr-05.md)
