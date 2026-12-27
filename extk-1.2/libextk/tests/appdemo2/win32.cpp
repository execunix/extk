/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <array>
#include <cwchar>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>

namespace {

constexpr wchar_t recording[] = L"입력 기록.txt";
constexpr wchar_t capture[] = L"목록 화면.png";
constexpr int width = 736;
constexpr int height = 416;
constexpr DWORD timeout = 10000;
constexpr int tabCount = 73; // More than a watch inbox and two pipe reads.

void check(bool ok, const char* step)
{
    if (!ok) {
        throw step;
    }
}

struct Child {
    PROCESS_INFORMATION info{};

    ~Child()
    {
        if (info.hProcess != nullptr) {
            if (WaitForSingleObject(info.hProcess, 0) == WAIT_TIMEOUT) {
                (void)TerminateProcess(info.hProcess, EXIT_FAILURE);
                (void)WaitForSingleObject(info.hProcess, 2000);
            }
            CloseHandle(info.hThread);
            CloseHandle(info.hProcess);
        }
    }

    template <typename Predicate>
    void wait(const char* step, Predicate ready) const
    {
        const ULONGLONG deadline = GetTickCount64() + timeout;
        while (!ready()) {
            check(GetTickCount64() < deadline && WaitForSingleObject(info.hProcess, 20) == WAIT_TIMEOUT,
                  step);
        }
    }

    // Reopen for each batch. Never send commands to a running user instance.
    void commands(const char* text) const
    {
        HANDLE pipe;
        wait("connect command pipe", [&]() {
            pipe = CreateFileW(LR"(\\.\pipe\appdemo2)", GENERIC_WRITE, 0, nullptr,
                               OPEN_EXISTING, 0, nullptr);
            return pipe != INVALID_HANDLE_VALUE;
        });
        ULONG pid = 0;
        const bool own = GetNamedPipeServerProcessId(pipe, &pid) && pid == info.dwProcessId;
        const DWORD length = static_cast<DWORD>(std::strlen(text));
        DWORD written = 0;
        const bool sent = own && WriteFile(pipe, text, length, &written, nullptr);
        CloseHandle(pipe);
        check(own, "command pipe server PID");
        check(sent && written == length, "write command pipe");
    }
};

bool clientSize(HWND window, int w, int h)
{
    RECT client{};
    return GetClientRect(window, &client) && client.right == w && client.bottom == h;
}

bool captured()
{
    std::ifstream image(capture, std::ios::binary);
    unsigned char header[24];
    if (!image.read(reinterpret_cast<char*>(header), sizeof(header))) {
        return false;
    }
    const auto dimension = [](const unsigned char* p) {
        return (DWORD(p[0]) << 24) | (DWORD(p[1]) << 16) | (DWORD(p[2]) << 8) | p[3];
    };
    check(std::memcmp(header, "\x89PNG\r\n\x1a\n\x00\x00\x00\x0dIHDR", 16) == 0 &&
          dimension(header + 16) == width && dimension(header + 20) == height,
          "PNG signature and resized dimensions");
    image.seekg(-8, std::ios::end);
    char end[8];
    return image.read(end, sizeof(end)) && std::memcmp(end, "IEND\xae\x42\x60\x82", 8) == 0;
}

bool recorded()
{
    std::ifstream input(recording);
    std::string name;
    std::getline(input, name);
    long long time, parameter;
    unsigned key, flags;
    int x, y;
    int wheels = 0;
    bool unicodeChar = false;
    int shiftTabs = 0;
    bool pressed = false, cancelled = false;
    while (input >> time >> name >> key >> parameter >> x >> y >> flags) {
        if (name == "key_down" && key == VK_TAB && parameter == 1) {
            ++shiftTabs;
        } else if (name == "char" && key == L'한') {
            unicodeChar = true;
        } else if (name == "wheel") {
            ++wheels;
            check(parameter == 3 && x == width / 2 && y == height / 2, "wheel rows and client position");
        } else if (name == "down" && x == width / 2 && y == height / 2) {
            pressed = true;
        } else if (name == "up" && pressed && flags == 1) {
            cancelled = true;
        }
    }
    return shiftTabs == tabCount && unicodeChar && wheels == 1 && cancelled;
}

// The last two digits of the clock are inside this part of the title bar.
// Read client pixels directly: the app's capture command needs the outer
// EXTK loop, which cannot execute while DefWindowProc is moving the window.
using Seconds = std::array<DWORD, 40 * 36>;

Seconds clockPixels(HWND window)
{
    RECT area{};
    check(GetClientRect(window, &area) && area.right >= 200, "clock area");
    HDC client = GetDC(window);
    check(client != nullptr, "clock client DC");
    HDC memory = CreateCompatibleDC(client);
    BITMAPINFO bitmap{};
    bitmap.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bitmap.bmiHeader.biWidth = 40;
    bitmap.bmiHeader.biHeight = -36;
    bitmap.bmiHeader.biPlanes = 1;
    bitmap.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    HBITMAP image = CreateDIBSection(client, &bitmap, DIB_RGB_COLORS, &bits, nullptr, 0);
    HGDIOBJ old = image && memory ? SelectObject(memory, image) : nullptr;
    const bool ok = old && old != HGDI_ERROR &&
        BitBlt(memory, 0, 0, 40, 36, client, area.right - 56, 4, SRCCOPY) && GdiFlush();
    Seconds result{};
    if (ok) std::memcpy(result.data(), bits, sizeof(result));
    if (old && old != HGDI_ERROR) SelectObject(memory, old);
    if (image) DeleteObject(image);
    if (memory) DeleteDC(memory);
    ReleaseDC(window, client);
    check(ok, "read clock pixels");
    return result;
}

void checkMoveSize(const Child& child, HWND window, DWORD thread, WPARAM command)
{
    const auto inside = [window, thread]() {
        GUITHREADINFO info{};
        info.cbSize = sizeof(info);
        check(GetGUIThreadInfo(thread, &info) != FALSE, "GUI thread state");
        return (info.flags & GUI_INMOVESIZE) && info.hwndMoveSize == window;
    };
    check(PostMessageW(window, WM_SYSCOMMAND, command, 0), "start move/size");
    child.wait("enter move/size", inside);
    Seconds previous = clockPixels(window);
    // Require two changes so an outstanding initial WM_PAINT cannot pass.
    for (int i = 0; i < 2; ++i) {
        child.wait("clock frozen during move/size", [&]() {
            const Seconds next = clockPixels(window);
            check(inside(), "left move/size before clock update");
            if (next == previous) return false;
            previous = next;
            return true;
        });
    }
    check(PostMessageW(window, WM_KEYDOWN, VK_ESCAPE, 1), "cancel move/size");
    child.wait("leave move/size", [&]() { return !inside(); });
}

void run(const wchar_t* app, bool moveSize)
{
    Child child;
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    std::wstring args = std::wstring(L"\"") + app + L"\" --record \"" + recording + L"\"";
    check(CreateProcessW(app, args.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr,
                         &startup, &child.info), "launch appdemo2");

    child.wait("recording header", []() {
        std::ifstream input(recording);
        std::string line;
        return std::getline(input, line) && line == "appdemo2-input-v1";
    });
    const HWND window = FindWindowW(L"ExWindow", nullptr);
    DWORD pid = 0;
    const DWORD guiThread = GetWindowThreadProcessId(window, &pid);
    check(guiThread && pid == child.info.dwProcessId, "appdemo2 window PID");
    check(guiThread != child.info.dwThreadId, "GUI thread owns the window");
    check(IsWindowUnicode(window) && clientSize(window, 800, 480), "initial Unicode window size");

    if (moveSize) {
        checkMoveSize(child, window, guiThread, SC_MOVE);
        checkMoveSize(child, window, guiThread, SC_SIZE | WMSZ_BOTTOMRIGHT);
    }

    RECT frame{};
    check(GetWindowRect(window, &frame) &&
          SetWindowPos(window, nullptr, 0, 0, frame.right - frame.left + width - 800,
                       frame.bottom - frame.top + height - 480,
                       SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_ASYNCWINDOWPOS), "resize");
    child.wait("resized client", [&]() { return clientSize(window, width, height); });

    // The last command has no newline. Disconnect must deliver it once all
    // preceding batches have run, before accepting the next client.
    std::string commands = "list\r\n";
    for (int i = 0; i < tabCount; ++i) commands += "key shift+tab\r\n";
    commands += u8"capture 목록 화면.png";
    child.commands(commands.c_str());
    child.wait("capture in list dialog", captured);
    check(PostMessageW(window, WM_CHAR, L'한', 0), "Unicode character");
    POINT point{width / 2, height / 2};
    check(ClientToScreen(window, &point), "convert wheel position");
    for (int i = 0; i < 2; ++i) {
        check(PostMessageW(window, WM_MOUSEWHEEL, MAKEWPARAM(0, static_cast<WORD>(-WHEEL_DELTA / 2)),
                           MAKELPARAM(point.x, point.y)), "half wheel detent");
    }
    // ReleaseCapture must generate the cancelled release. Do not inject an up.
    check(PostMessageW(window, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(width / 2, height / 2)) &&
          PostMessageW(window, WM_CANCELMODE, 0, 0), "cancel pointer capture");
    child.wait("record Shift+Tab, Unicode, wheel and cancelled release", recorded);
    child.commands("key esc\nquit\n");
    DWORD code = 0;
    check(WaitForSingleObject(child.info.hProcess, timeout) == WAIT_OBJECT_0 &&
          GetExitCodeProcess(child.info.hProcess, &code) && code == EXIT_SUCCESS, "normal quit");
    check(recorded() && captured(), "final recording and capture");
}

} // namespace

int wmain(int argc, wchar_t** argv)
{
    try {
        const bool moveSize = argc == 3 && std::wcscmp(argv[2], L"--move-size") == 0;
        check(argc == 2 || moveSize, "expected the appdemo2 executable path and optional --move-size");
        check(GetFileAttributesW(recording) == INVALID_FILE_ATTRIBUTES &&
              GetFileAttributesW(capture) == INVALID_FILE_ATTRIBUTES &&
              GetFileAttributesW(L"appdemo2.ini") == INVALID_FILE_ATTRIBUTES, "clean test directory");
        run(argv[1], moveSize);
    } catch (const char* step) {
        std::fprintf(stderr, "appdemo2 win32 test failed: %s\n", step);
        return EXIT_FAILURE;
    }
    std::puts("appdemo2 win32 test passed");
    return EXIT_SUCCESS;
}
