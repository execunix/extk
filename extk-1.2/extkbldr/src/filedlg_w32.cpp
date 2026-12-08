//
// Copyright (C) 2026 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//
// FileDialog for Windows: the common file dialog (comdlg32).
//

#include "filedlg.h"

#ifdef WIN32

#include <windows.h>
#include <commdlg.h>

#pragma comment(lib, "comdlg32.lib")

struct FileDialog::Impl {
    bool open = false;
};

namespace {

std::wstring widen(const std::string& s) {
    if (s.empty()) {
        return std::wstring();
    }
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(static_cast<size_t>(n), L'\0');
    (void)MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), &w[0], n);
    return w;
}

std::string narrow(const std::wstring& w) {
    if (w.empty()) {
        return std::string();
    }
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string s(static_cast<size_t>(n), '\0');
    (void)WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), &s[0], n, nullptr, nullptr);
    return s;
}

std::wstring backslashes(std::wstring p) {
    for (wchar_t& c : p) {
        if (c == L'/') {
            c = L'\\';
        }
    }
    return p;
}

} // namespace

FileDialog::FileDialog(ExUiHost& h) : host(h), impl(new Impl()) {
}

FileDialog::~FileDialog() {
    delete impl;
}

bool FileDialog::available() const {
    return host.hasDisplay();
}

bool FileDialog::isOpen() const {
    return impl->open;
}

void FileDialog::cancel() {
    // the dialog is modal: it is never open when the caller can run
}

bool FileDialog::start(bool save, const std::string& initial, Done done) {
    if (!available() || impl->open) {
        return false;
    }
    // "dir/" opens in dir; "dir/name.xml" also proposes the name
    std::wstring dir = backslashes(widen(initial));
    std::wstring name;
    const size_t sep = dir.find_last_of(L'\\');
    if (sep != std::wstring::npos) {
        name = dir.substr(sep + 1);
        dir = dir.substr(0, sep);
    } else {
        name = dir;
        dir.clear();
    }
    wchar_t file[MAX_PATH * 4] = { 0 };
    if (name.size() < sizeof(file) / sizeof(file[0])) {
        (void)wcscpy_s(file, name.c_str());
    }
    static const wchar_t kFilter[] = L"UI 문서 (*.xml)\0*.xml\0모든 파일 (*.*)\0*.*\0";
    const std::wstring title = save ? L"UI 문서 저장" : L"UI 문서 열기";
    OPENFILENAMEW ofn;
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = (host.window() != nullptr) ? host.window()->getHwnd() : nullptr;
    ofn.lpstrFilter = kFilter;
    ofn.lpstrFile = file;
    ofn.nMaxFile = static_cast<DWORD>(sizeof(file) / sizeof(file[0]));
    ofn.lpstrInitialDir = dir.empty() ? nullptr : dir.c_str();
    ofn.lpstrTitle = title.c_str();
    ofn.lpstrDefExt = L"xml";
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_EXPLORER;
    ofn.Flags |= save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST;
    impl->open = true;
    const BOOL ok = save ? GetSaveFileNameW(&ofn) : GetOpenFileNameW(&ofn);
    impl->open = false;
    if (done) {
        done(ok != FALSE, ok ? narrow(file) : std::string());
    }
    return true;
}

#endif // WIN32
