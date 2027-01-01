# appdemo2 05 · Editing Korean names and handling save conflicts

[appdemo2](appdemo2.md) · [App index](README.md) · [한국어](../../ko/app/appdemo2-05.md)

## Overview

**The second save can cause a conflict even if you edit different users in the two windows.** Enter a Korean name to add a user, then check when the app writes the edited list to disk.

**Key points**

- `ExHangulInput` composes the jamo from the on-screen keyboard. The name field stores committed text separately from preedit text.
- In the editor, **Save** updates only the row you edited in the draft. Press **Save** in the user list view as well to write the changes to the settings file.
- When saving a modified user list, `saveEnv()` acquires the file lock and rereads the latest list. If that list differs from both the original and the edited list, `saveEnv()` returns `UserConflict`.

## Open two windows with the same settings

Prepare a debug build in a Linux x86-64 X11 session using the [launch instructions](appdemo2.md#examples) in `extk-1.2/`. Open two terminals and label them A and B. Both instances must use the same `appdemo2.ini`.

1. In terminal A, change to `extk-1.2/` and run `realpath out/dbg/appdemo2_x11_x64_a.bin` to get the absolute executable path. Run `mktemp -d` once to create an empty directory.
2. In both terminals, use `cd` to enter **the same new directory**, then run the executable by its absolute path. Enter `user` in each terminal. Both lists should contain only `Demo User`.
3. In A, click **Add**. In B, select `Demo User`, click **Edit**, and press the role button once to change `Operator` to `Observer`. Leave B's editor open and return to A.

## Delete a syllable in two different ways

With focus in A's name field, press F6 once to select **Dubeolsik**. Press ㅎ, ㅏ, ㄴ, ㄱ, ㅡ, ㄹ on the on-screen keyboard, corresponding to `gksrmf` on an English keyboard. Press Backspace once while the last syllable is underlined. You should see `한그`. Enter ㄹ again, press End to commit the composition, then press Backspace. Only `한` remains. Enter ㄱ, ㅡ, ㄹ again.

English and Dubeolsik share a keyboard layout, so switching between them updates the key labels and mode indicator without moving the keys. When you switch to or from Cheonjiin, [`WgtUserEdit::setMode()`](../../../../appdemo2/src/view/wgtuseredit.cpp) calls `layoutKeys()` to reposition only the character keys.

[`WgtUserEdit::inputCharacter()`](../../../../appdemo2/src/view/wgtuseredit.cpp) passes one jamo to [`ExHangulInput::inputJamo()`](../../../../libex2/exux/exhangulinput.cpp). The composer's `dispatch()` sends finalized text as `Commit` and pending text as `Preedit`. `NameField::textInput()` inserts committed text into the UTF-8 string `draft_name` and keeps the composition in `preview` for display at the caret.

If an initial consonant in the preview joins a following vowel to form one syllable, the underline spans the whole syllable. The caret at the end of the preview stays after the syllable when the input method commits it.

`backspace()` first checks whether the composer can undo one step. After composition ends, [`exPrevGrapheme()`](../../../../libex2/exux/extextlayout.cpp) finds the preceding grapheme boundary so the editor can erase the intervening bytes. [Name validation](../../../../appdemo2/src/env.cpp) allows up to 32 code points drawn from printable ASCII, supported Hangul jamo, and precomposed syllables. A name containing only spaces cannot be saved.

## Save in the editor and then in the user list view

Click **Save** in A's editor. `save()` commits the remaining composition, and the editor stores the trimmed name and role in a [`UserProfile`](../../../../appdemo2/src/env.h). [`editProfile()`](../../../../appdemo2/src/view/wgtuserlistpopup.cpp) appends a record to `draft` and `refreshRows()` selects the new item. Clicking **Cancel** in the list view at this point would discard the addition.

Click **Save** in A's user list view as well. `askModal()` returns the list via `profiles.swap(draft)`, and [`WndMain::showUserList()`](../../../../appdemo2/src/view/wndmain.cpp) swaps the edited list with `env.users`. Check that the status bar reports two saved users, then click **Save** in B's editor and again in B's list view.

## Predict the result of the second save

[`saveEnv()`](../../../../appdemo2/src/env.cpp) locks `appdemo2.ini.lock` and rereads the latest settings. In B, `sameProfiles()` compares the three lists by user order, name, and role.

| List as seen by B | First user | Second user |
| --- | --- | --- |
| Initial `saved_local.users` | Demo User · Operator | None |
| B's `current.users` | Demo User · Observer | None |
| A's saved `latest.users` | Demo User · Operator | 한글 · Operator |

B also edited the list. The latest version on disk differs from both B’s original list and its edited copy, so the save returns `UserConflict`. B loads the latest list. Reopen the user list view in B, check for `한글`, then reapply the role change and save. For a file `Error`, B restores the previous list retained during the swap. Check whether the working directory allows creation of both the lock file and the temporary file.

## Wrapping up

The app compares the entire list even when you edit only one user. If the list on disk already matches your edited copy, the save proceeds without a conflict. After a conflict, reopen the list view and reapply your changes to the latest list.

The next article covers input recording and replay verification. Thank you for reading.

[Previous · 04](appdemo2-04.md) · [App contents](appdemo2.md) · [Next · 06](appdemo2-06.md)
