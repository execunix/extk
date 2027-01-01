/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __textprint_h__
#define __textprint_h__

#include <string>

struct ExglFontFace;

// Print the in-memory UTF-8 document as grayscale A4 pages with EXGL.
bool printTextPdf(const std::string& text, ExglFontFace* gff, const std::string& path,
                  bool overwrite, std::string& err);

#endif//__textprint_h__
