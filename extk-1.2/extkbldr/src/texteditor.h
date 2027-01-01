/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __texteditor_h__
#define __texteditor_h__

#include <extexteditor.h>

// Builder-specific defaults and workspace limits.
class TextEditor final : public ExTextEditor {
public:
    static TextEditor* create(ExWidget* parent);
    Ex_DECLARE_TYPEINFO(TextEditor, ExTextEditor);
};

#endif//__texteditor_h__
