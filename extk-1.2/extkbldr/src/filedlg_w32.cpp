/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

// FileDialog for Windows: the common file dialog (comdlg32).
//

#include "filedlg.h"

#ifdef WIN32

#include <explat.h>
#include <windows.h>
#include <commdlg.h>

#ifdef _MSC_VER
#pragma comment(lib, "comdlg32.lib")
#endif

struct FileDialog::Impl {
    bool open = false;
};

FileDialog::FileDialog(ExHost& h) : host(h), impl(std::make_unique<Impl>()) {}

FileDialog::~FileDialog() = default;

bool FileDialog::available() const {
    return host.hasDisplay();
}

bool FileDialog::isOpen() const noexcept {
    return impl->open;
}

void FileDialog::cancel() {
    // the dialog is modal: it is never open when the caller can run
}

bool FileDialog::key(const ExKey&) { return false; }
bool FileDialog::button(int, int32, int32) { return false; }
void FileDialog::resize(int32, int32) {}
void FileDialog::setFontOffset(int32) {}

bool FileDialog::start(bool save, const std::string& initial, Done done, const std::string& defaultExtension) {
    if (!available() || impl->open) {
        return false;
    }
    // "dir/" opens in dir; "dir/name.xml" also proposes the name
    std::wstring dir, extension;
    if (initial.find('\0') != initial.npos || defaultExtension.find('\0') != defaultExtension.npos ||
        !exUtf8ToWide(initial, dir) || !exUtf8ToWide(defaultExtension, extension)) {
        return false;
    }
    ExPath::normalizeSeparators(dir);
    std::wstring name;
    const size_t sep = dir.rfind(static_cast<wchar_t>(ExPath::separator));
    if (sep != std::wstring::npos) {
        name = dir.substr(sep + 1);
        dir.resize(sep + 1);
    } else {
        name = dir;
        dir.clear();
    }
    std::wstring file(32768, L'\0');
    if (name.size() >= file.size()) return false;
    name.copy(file.data(), name.size());
    static const wchar_t kFilter[] = L"UI 문서 (*.xml)\0*.xml\0모든 파일 (*.*)\0*.*\0";
    const std::wstring title = save ? L"파일 저장" : L"파일 열기";
    OPENFILENAMEW ofn;
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = (host.window() != nullptr) ? host.window()->getHwnd() : nullptr;
    ofn.lpstrFilter = kFilter;
    ofn.lpstrFile = file.data();
    ofn.nMaxFile = static_cast<DWORD>(file.size());
    ofn.lpstrInitialDir = dir.empty() ? nullptr : dir.c_str();
    ofn.lpstrTitle = title.c_str();
    ofn.lpstrDefExt = save && !extension.empty() ? extension.c_str() : nullptr;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_EXPLORER;
    if (!save) ofn.Flags |= OFN_FILEMUSTEXIST;
    impl->open = true;
    Result result = Result::Cancel;
    std::string selected;
    while (save ? GetSaveFileNameW(&ofn) : GetOpenFileNameW(&ofn)) {
        if (!exWideToUtf8(file.c_str(), selected)) break;
        if (!save || GetFileAttributesW(file.c_str()) == INVALID_FILE_ATTRIBUTES) {
            result = Result::Select;
            break;
        }
        // OFN_OVERWRITEPROMPT does not tell us whether the user saw a prompt.
        // Only an explicit confirmation may bypass exclusive creation.
        const std::wstring prompt = std::wstring(file.c_str()) +
            L"\n\n\ub36e\uc5b4\uc4f0\uc2dc\uaca0\uc2b5\ub2c8\uae4c?";
        const int answer = MessageBoxW(ofn.hwndOwner, prompt.c_str(), title.c_str(),
                                       MB_YESNOCANCEL | MB_ICONWARNING | MB_DEFBUTTON2);
        if (answer == IDNO) continue;
        if (answer == IDYES) result = Result::Overwrite;
        break;
    }
    impl->open = false;
    if (result == Result::Cancel) selected.clear();
    if (done) done(result, selected);
    return true;
}

#endif // WIN32
