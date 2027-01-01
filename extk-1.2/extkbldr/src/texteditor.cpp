/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "texteditor.h"
#include "workfiles.h"
#include "editorstyle.h"

TextEditor* TextEditor::create(ExWidget* parent) {
    auto* editor = new TextEditor();
    editor->attach(parent);
    editor->document()->setByteLimit(textFileLimit);
    editor->setBg(EditorStyle::cDesign);
    editor->setFg(EditorStyle::cText);
    editor->setHighlight(true);
    if (ExRes::get().hasFont("__editorCode")) editor->setFont("__editorCode");
    return editor;
}
