/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exiconv.h"
#ifdef WIN32
#include "extools.h"
#endif
#ifdef __linux__
#include <iconv.h>
#endif

namespace {

bool isScalar(char32_t cp) noexcept
{
    return cp <= 0x10ffff && (cp < 0xd800 || cp > 0xdfff);
}

// Decode one shortest-form UTF-8 sequence. The caller guarantees nonempty input.
bool decode(std::string_view& src, char32_t& cp) noexcept
{
    const auto first = static_cast<unsigned char>(src.front());
    if (first < 0x80) {
        cp = first;
        src.remove_prefix(1);
        return true;
    }
    if (first < 0xc2 || first > 0xf4)
        return false;
    const size_t count = first < 0xe0 ? 2 : first < 0xf0 ? 3 : 4;
    if (src.size() < count)
        return false;
    cp = first & (0x7fU >> count);
    for (size_t i = 1; i < count; ++i) {
        const auto next = static_cast<unsigned char>(src[i]);
        if ((next & 0xc0) != 0x80)
            return false;
        cp = (cp << 6) | (next & 0x3f);
    }
    if ((count == 3 && cp < 0x800) || (count == 4 && cp < 0x10000) || !isScalar(cp))
        return false;
    src.remove_prefix(count);
    return true;
}

template<typename Output>
bool appendWide(std::string_view src, Output& result)
{
    using Char = typename Output::value_type;
    static_assert(sizeof(Char) == 4);
    while (!src.empty()) {
        char32_t cp;
        if (!decode(src, cp))
            return false;
        result.push_back(static_cast<Char>(cp));
    }
    return true;
}

template<typename Char>
bool decodeUtf8(std::string_view src, std::basic_string<Char>& out)
{
    std::basic_string<Char> result;
    if (!appendWide(src, result)) return false;
    out.swap(result);
    return true;
}

template<typename Char, typename Output>
bool appendUtf8(const Char* src, size_t count, Output& result)
{
    for (size_t i = 0; i < count; ++i) {
        char32_t cp = static_cast<char32_t>(src[i]);
        if constexpr (sizeof(Char) == 2) {
            if (cp >= 0xd800 && cp <= 0xdbff) {
                if (++i == count || src[i] < 0xdc00 || src[i] > 0xdfff)
                    return false;
                cp = 0x10000 + ((cp - 0xd800) << 10) + (src[i] - 0xdc00);
            }
        }
        if (!isScalar(cp))
            return false;
        if (cp < 0x80) {
            result.push_back(static_cast<char>(cp));
            continue;
        }
        if (cp < 0x800) {
            result.push_back(static_cast<char>(0xc0 | (cp >> 6)));
        } else {
            if (cp < 0x10000) {
                result.push_back(static_cast<char>(0xe0 | (cp >> 12)));
            } else {
                result.push_back(static_cast<char>(0xf0 | (cp >> 18)));
                result.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3f)));
            }
            result.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3f)));
        }
        result.push_back(static_cast<char>(0x80 | (cp & 0x3f)));
    }
    return true;
}

template<typename Char>
bool encodeUtf8(const Char* src, size_t count, std::string& out)
{
    std::string result;
    if (!appendUtf8(src, count, result)) return false;
    out.swap(result);
    return true;
}

} // namespace

bool exValidUtf8(std::string_view src) noexcept
{
    char32_t cp;
    while (!src.empty()) {
        if (!decode(src, cp))
            return false;
    }
    return true;
}

bool exUtf8ToU32(std::string_view src, std::u32string& out)
{
    return decodeUtf8(src, out);
}

bool exU32ToUtf8(std::u32string_view src, std::string& out)
{
    return encodeUtf8(src.data(), src.size(), out);
}

bool exUtf8ToWide(std::string_view src, std::wstring& out)
{
#ifdef WIN32
    if (src.empty()) {
        out.clear();
        return true;
    }
    if (src.size() > INT_MAX)
        return false;
    const int len = static_cast<int>(src.size());
    const int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, src.data(), len, nullptr, 0);
    if (n <= 0)
        return false;
    std::wstring result(n, L'\0');
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, src.data(), len, result.data(), n) != n)
        return false;
    out.swap(result);
    return true;
#else
    return decodeUtf8(src, out);
#endif
}

bool exWideToUtf8(std::wstring_view src, std::string& out)
{
#ifdef WIN32
    if (src.empty()) {
        out.clear();
        return true;
    }
    if (src.size() > INT_MAX)
        return false;
    const int len = static_cast<int>(src.size());
    const int n = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, src.data(), len,
                                      nullptr, 0, nullptr, nullptr);
    if (n <= 0)
        return false;
    std::string result(n, '\0');
    if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, src.data(), len,
                            result.data(), n, nullptr, nullptr) != n)
        return false;
    out.swap(result);
    return true;
#else
    return encodeUtf8(src.data(), src.size(), out);
#endif
}

#ifdef WIN32
bool exWin32Path(std::string_view src, std::wstring& out)
{
    std::wstring path;
    if (src.empty() || src.find('\0') != src.npos || !exUtf8ToWide(src, path))
        return false;
    ExPath::normalizeSeparators(path);
    if (path.compare(0, 4, L"\\\\?\\") != 0 && path.compare(0, 4, L"\\\\.\\") != 0) {
        const DWORD size = GetFullPathNameW(path.c_str(), 0, nullptr, nullptr);
        if (!size)
            return false;
        if (size > MAX_PATH) {
            // Extended paths must be absolute and cannot contain "." or ".." components.
            std::wstring full(size, L'\0');
            const DWORD n = GetFullPathNameW(path.c_str(), size, full.data(), nullptr);
            if (n == 0 || n >= size)
                return false;
            full.resize(n);
            path = full.compare(0, 2, L"\\\\") == 0
                 ? L"\\\\?\\UNC\\" + full.substr(2) : L"\\\\?\\" + full;
        }
    }
    out.swap(path);
    return true;
}
#endif

namespace {

#ifdef __linux__
// Validate the entire conversion before modifying a caller's buffer. This
// preserves the error path (only the terminator changes) without a string.
template<typename Char>
struct FixedOutput {
    using value_type = Char;
    Char* data;
    int capacity;
    int size = 0;
    void push_back(Char ch) noexcept {
        if (size >= capacity) return;
        if (data) data[size] = ch;
        ++size;
    }
};

template<typename Char, typename Convert>
int convertFixed(Char* dst, int capacity, Convert convert)
{
    FixedOutput<Char> count{nullptr, capacity};
    if (!convert(count) || count.size >= capacity) return 0;
    FixedOutput<Char> output{dst, capacity};
    return convert(output) && output.size == count.size ? output.size : 0;
}

// Only explicitly requested code pages use iconv. CP_ACP on Linux is UTF-8.
int convertCodepage(void* dst, size_t capacity, const void* src, size_t bytes,
                    uint codepage, bool toWide)
{
    char encoding[24];
    snprintf(encoding, sizeof(encoding), "CP%u", codepage);
    const iconv_t cd = toWide ? iconv_open("WCHAR_T", encoding) : iconv_open(encoding, "WCHAR_T");
    if (cd == (iconv_t)-1)
        return 0;
    char* in = const_cast<char*>(static_cast<const char*>(src));
    char* out = static_cast<char*>(dst);
    size_t left = capacity;
    const size_t result = iconv(cd, &in, &bytes, &out, &left);
    iconv_close(cd);
    if (result != 0 || bytes != 0)
        return 0;
    return static_cast<int>((capacity - left) / (toWide ? sizeof(wchar) : 1));
}
#endif

template<typename Char>
int sourceLength(const Char* src, int length) noexcept
{
    if (!src || length < -1)
        return 0;
    if (length != -1)
        return length;
    const size_t size = std::char_traits<Char>::length(src);
    return size <= INT_MAX ? static_cast<int>(size) : 0;
}

wchar* makeWide(const char* src, uint codepage)
{
    const int len = sourceLength(src, -1);
    if (len >= INT_MAX || static_cast<size_t>(len) >= SIZE_MAX / sizeof(wchar))
        return nullptr;
    wchar* out = static_cast<wchar*>(malloc((len + 1) * sizeof(wchar)));
    if (out)
        mbs2wcs(out, len + 1, src, len, codepage);
    return out;
}

char* makeNarrow(const wchar* src, uint codepage)
{
    const int len = sourceLength(src, -1);
    if (len > (INT_MAX - 1) / 4)
        return nullptr;
    const int capacity = len * 4 + 1;
    char* out = static_cast<char*>(malloc(capacity));
    if (out)
        wcs2mbs(out, capacity, src, len, codepage);
    return out;
}

template<typename Char>
const char* legacyUtf8(const Char* src)
{
    thread_local std::string result;
    size_t count = 0;
    if (src) {
        while (src[count] != 0)
            ++count;
    }
    if (!encodeUtf8(src, count, result))
        result.clear();
    return result.c_str();
}

} // namespace

ExCPACP0::~ExCPACP0() { free(wcs); }
ExCPACP0::ExCPACP0(const char* src) : wcs(makeWide(src, CP_ACP)) {}
ExCPACP0::ExCPACP0(const wchar* src) : mbs(makeNarrow(src, CP_ACP)) {}

ExCPUTF8::~ExCPUTF8() { free(wcs); }
ExCPUTF8::ExCPUTF8(const char* src) : wcs(makeWide(src, CP_UTF8)) {}
ExCPUTF8::ExCPUTF8(const wchar* src) : mbs(makeNarrow(src, CP_UTF8)) {}

int32 mbs2wcs(wchar* wcs, int wcslen, const char* src, int srclen, uint codepage)
{
    if (!wcs || wcslen <= 0)
        return 0;
    const int len = sourceLength(src, srclen);
    int n = 0;
    if (len && wcslen > 1) {
#ifdef WIN32
        const DWORD flags = codepage == CP_UTF8 ? MB_ERR_INVALID_CHARS : 0;
        n = MultiByteToWideChar(codepage, flags, src, len, wcs, wcslen - 1);
#else
        if (codepage == CP_UTF8 || codepage == CP_ACP) {
            n = convertFixed(wcs, wcslen, [&](auto& out) {
                return appendWide({src, static_cast<size_t>(len)}, out);
            });
        } else {
            n = convertCodepage(wcs, (wcslen - 1) * sizeof(wchar), src, len, codepage, true);
        }
#endif
    }
    wcs[n] = L'\0';
    return n;
}

int32 wcs2mbs(char* mbs, int mbslen, const wchar* src, int srclen, uint codepage)
{
    if (!mbs || mbslen <= 0)
        return 0;
    const int len = sourceLength(src, srclen);
    int n = 0;
    if (len && mbslen > 1) {
#ifdef WIN32
        const DWORD flags = codepage == CP_UTF8 ? WC_ERR_INVALID_CHARS : 0;
        n = WideCharToMultiByte(codepage, flags, src, len, mbs, mbslen - 1, nullptr, nullptr);
#else
        if (codepage == CP_UTF8 || codepage == CP_ACP) {
            n = convertFixed(mbs, mbslen, [&](auto& out) {
                return appendUtf8(src, static_cast<size_t>(len), out);
            });
        } else {
            n = convertCodepage(mbs, mbslen - 1, src, len * sizeof(wchar), codepage, false);
        }
#endif
    }
    mbs[n] = '\0';
    return n;
}

const char* wcs2utf8(const ucs2_t* wcs)
{
    return legacyUtf8(wcs);
}

const char* wcs2utf8(const ucs4_t* wcs)
{
    return legacyUtf8(wcs);
}

// split string
// [Parameters]
//  - toc: tocken pointer array
//  - tno: tocken pointer number
//  - src: source string (input)
//  - del: delimiter (input)
// [Return Values]
//  - return tocken count
//
int32 strsplit(char** const toc, const int tno, char* src, const char del)
{
    exassert(src != nullptr);
    int32 cnt = 0; // tocken counter
    while (cnt < tno) {
        toc[cnt++] = src; // store tocken pointer
        while ((*src != '\0') && (*src != del)) {
            src++; // found delimiter
        }
        if (*src == '\0') {
            break; // stop split
        }
        *src++ = '\0'; // cut string
    }
    return cnt;
}

// trim left side...
char* strltrim(char* src, const char* const tch)
{
    while ((*src != '\0') && (nullptr != strchr(tch, *src))) {
        src++; // skip trim char...
    }
    return src;
}

// trim right side...
char* strrtrim(char* src, const char* const tch)
{
    char* const begin = src;
    while (*src != '\0') {
        src++; // goto end char...
    }
    while ((src > begin) && (nullptr != strchr(tch, *(src - 1)))) {
        src--; // skip trim char...
    }
    *src = 0; // cut string
    return begin;
}

// trim left and right
char* strtrim(char* const src, const char* const tch)
{
    return strltrim(strrtrim(src, tch), tch);
}
