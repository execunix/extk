/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <extk2.h>
#include <exiconv.h>
#include <explat.h>
#include <exwproc.h>
#include <exgdiobj.h>
#include <cassert>
#include <cstdio>
#include <string>

#ifdef NDEBUG
#error Unicode tests require assertions
#endif

static uint32 received[8];
static size_t count = 0;

static uint32 onChar(void*, ExWindow*, ExCbInfo* info)
{
    if (info->exmsg->message != WM_CHAR)
        return Ex_Continue;
    assert(count < 8);
    received[count++] = info->exmsg->wParam;
    return Ex_Break;
}

static void checkMessages(HINSTANCE instance, const std::string& text, const std::wstring& wide)
{
    ExWindow first, second;
    first.init("input", 16, 16);
    second.init("other", 16, 16);
    auto create = [instance](ExWindow& window) {
        window.addFilter(onChar, nullptr);
        const HWND handle = CreateWindowExW(0, L"ExWindow", L"", 0, 0, 0, 0, 0,
                                             HWND_MESSAGE, nullptr, instance, &window);
        assert(handle && IsWindowUnicode(handle));
        return handle;
    };
    const HWND a = create(first);
    const HWND b = create(second);
    assert(first.setTitle(text));
    wchar_t title[80];
    assert(GetWindowTextW(a, title, 80) > 0 && title == wide);
    assert(!first.setTitle("\xc0\x80"));
    SendMessageW(a, WM_CHAR, 0xd83d, 1);
    SendMessageW(b, WM_CHAR, 0xd55c, 1);
    SendMessageW(a, WM_CHAR, 0xde80, 1);
    SendMessageW(b, WM_CHAR, 0xdc00, 1);
    SendMessageW(a, WM_CHAR, 0xd83d, 1);
    SendMessageW(a, WM_KILLFOCUS, 0, 0);
    SendMessageW(a, WM_CHAR, 0xde80, 1);
    ExMsg posted(a, WM_CHAR, 0x1f680, 1);
    DefWndProc(posted);
    std::printf("WM_CHAR count=%zu U+%X U+%X U+%X U+%X U+%X\n", count,
                received[0], received[1], received[2], received[3], received[4]);
    std::fflush(stdout);
    assert(count == 5 && received[0] == 0xd55c && received[1] == 0x1f680);
    assert(received[2] == 0xfffd && received[3] == 0xfffd && received[4] == 0x1f680);
    assert(DestroyWindow(b) && DestroyWindow(a));
    ExApp::collect();
}

int main()
{
    _set_error_mode(_OUT_TO_STDERR);
    const std::string text = u8"\uD55C\uAE00 \U0001F680 e\u0301";
    std::wstring wide;
    std::string utf8;
    assert(exUtf8ToWide(text, wide) && exWideToUtf8(wide, utf8) && text == utf8);
    assert(!exUtf8ToWide("\xc0\x80", wide));
    assert(!exWideToUtf8(std::wstring(1, wchar_t(0xd800)), utf8));
    wchar_t small[2];
    assert(!mbs2wcs(small, 2, text.c_str(), -1, CP_UTF8) && small[0] == 0);
    std::wstring path;
    assert(ExPath::toWin32(text + ".tmp", path));
    const HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                                    FILE_FLAG_DELETE_ON_CLOSE, nullptr);
    assert(file != INVALID_HANDLE_VALUE && CloseHandle(file));
    ExWatch watch("test");
    const HINSTANCE instance = GetModuleHandleW(nullptr);
    char args[] = "";
    ExApp::init(&watch, instance, nullptr, args, SW_HIDE);
    assert(watch.init(8, 0) && watch.enter());
    const auto directory = ExModule::getPath();
    const auto name = ExModule::getName();
    assert(dprint_charset == CP_UTF8 && !directory.empty() && exValidUtf8(directory));
    assert(!name.empty() && exValidUtf8(name));
    ExGdiFont font;
    assert(font.CreateFont(16, FW_NORMAL, text.c_str()) == 0);
    LOGFONTW log {};
    assert(font.GetLogFont(&log) > 0 && log.lfFaceName == wide);
    assert(!ExShmemCreate(8, "\\xc0\\x80"));
    void* memory = ExShmemCreate(8, text.c_str());
    assert(memory && ExShmemDestroy(memory) == 0);
    memory = ExShmemCreate(8, nullptr);
    assert(memory && ExShmemDestroy(memory) == 0);
    checkMessages(instance, text, wide);
    assert(watch.leave() && watch.fini());
    ExModule::fini();
    std::printf("Win32 Unicode PASS (ACP %u)\n", GetACP());
}
