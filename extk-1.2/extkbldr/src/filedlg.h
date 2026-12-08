//
// Copyright (C) 2026 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//

#ifndef _filedlg_h_
#define _filedlg_h_

#include <exui.h>

#include <functional>
#include <string>

// FileDialog - the desktop's open/save file dialog.
//
//   filedlg_posix.cpp   Linux: zenity or kdialog in a child process; the result is read from
//                       the event loop, so the builder keeps drawing while the dialog is open
//   filedlg_w32.cpp     Windows: GetOpenFileNameW / GetSaveFileNameW (modal)
//
class FileDialog {
public:
    // chosen: false when cancelled. path: UTF-8.
    typedef std::function<void(bool chosen, const std::string& path)> Done;

    explicit FileDialog(ExUiHost& host);
    ~FileDialog();

    bool available() const;
    bool isOpen() const;
    // Shows the dialog; done runs when it closes (Windows: before start() returns).
    // Returns false if no dialog could be shown (done is not called).
    bool start(bool save, const std::string& initial, Done done);
    void cancel(); // closes an open dialog without calling done

    struct Impl;

private:
    ExUiHost& host;
    Impl* impl;
};

#endif // _filedlg_h_
