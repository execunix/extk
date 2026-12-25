/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __exiconv_h__
#define __exiconv_h__

#include "extypes.h"
#include <string>
#include <string_view>

#ifdef __linux__
#define CP_UTF8     65001
#define CP_ACP      0
#endif

// Strict Unicode conversion preserves embedded NULs and leaves output unchanged on error.
bool exValidUtf8(std::string_view src) noexcept;
bool exUtf8ToWide(std::string_view src, std::wstring& out);
bool exWideToUtf8(std::wstring_view src, std::string& out);
bool exUtf8ToU32(std::string_view src, std::u32string& out);
bool exU32ToUtf8(std::u32string_view src, std::string& out);

#ifdef WIN32
// Accept UTF-8 file names, expanding long paths for wide Win32 file APIs.
bool exWin32Path(std::string_view src, std::wstring& out);
#endif

// classes
//
class ExCPACP0 {
public:
    union {
        char* mbs;
        wchar* wcs;
    };
    ~ExCPACP0();
    ExCPACP0(const char* src);
    ExCPACP0(const wchar* src);
    operator char* () { return mbs; }
    operator wchar* () { return wcs; }
};

class ExCPUTF8 {
public:
    union {
        char* mbs;
        wchar* wcs;
    };
    ~ExCPUTF8();
    ExCPUTF8(const char* src);
    ExCPUTF8(const wchar* src);
    operator char* () { return mbs; }
    operator wchar* () { return wcs; }
};

// Destination capacities include the terminator. A source length of -1 means NUL-terminated.
int32 mbs2wcs(wchar* wcs, int wcslen, const char* src, int srclen, uint codepage);
int32 wcs2mbs(char* mbs, int mbslen, const wchar* src, int srclen, uint codepage);
// A borrowed result lasts until the next call of the same overload on this thread.
const char* wcs2utf8(const ucs2_t* wcs);
const char* wcs2utf8(const ucs4_t* wcs);

int32 strsplit(char** const toc, const int tno, char* src, const char del);
char* strltrim(char* src, const char* const tch);
char* strrtrim(char* src, const char* const tch);
char* strtrim(char* const src, const char* const tch);

#endif//__exiconv_h__
