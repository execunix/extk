/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __filedlg_h__
#define __filedlg_h__

#include <etbuilder.h>

#include <functional>
#include <memory>
#include <string>

// Linux uses an in-window EtDialog. Windows uses the system common dialog.
class FileDialog {
public:
    // chosen: false when cancelled. path: UTF-8.
    using Done = std::function<void(bool chosen, const std::string& path)>;

    explicit FileDialog(EtHost& host);
    ~FileDialog();

    bool available() const;
    bool isOpen() const noexcept;
    // Shows the dialog; done runs when it closes (Windows: before start() returns).
    // Returns false if no dialog could be shown (done is not called).
    // For plain text files pass an empty defaultExtension to preserve extensionless names.
    bool start(bool save, const std::string& initial, Done done, const std::string& defaultExtension = "xml");
    // Forward editor events while open. Unhandled keys go to EtHost for normal focus and input.
    bool key(const EtKey& k);
    bool button(int b, int32 x, int32 y);
    void resize(int32 w, int32 h);
    void setFontOffset(int32 offset);
    void cancel(); // closes an open dialog without calling done

private:
    struct Impl;
    EtHost& host;
    std::unique_ptr<Impl> impl;
};

#endif//__filedlg_h__
