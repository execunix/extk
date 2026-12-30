/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __filedlg_h__
#define __filedlg_h__

#include <exbuilder.h>

#include <functional>
#include <memory>
#include <string>

// Linux uses an in-window ExDialog. Windows uses the system common dialog.
class FileDialog {
public:
    // Selecting a new path does not grant permission to overwrite it later.
    enum class Result { Cancel, Select, Overwrite };
    using Done = std::function<void(Result result, const std::string& path)>;

    explicit FileDialog(ExHost& host);
    ~FileDialog();

    bool available() const;
    bool isOpen() const noexcept;
    // Shows the dialog; done runs when it closes (Windows: before start() returns).
    // Returns false if no dialog could be shown (done is not called).
    // For plain text files pass an empty defaultExtension to preserve extensionless names.
    bool start(bool save, const std::string& initial, Done done, const std::string& defaultExtension = "xml");
    // Forward editor events while open. Unhandled keys go to ExHost for normal focus and input.
    bool key(const ExKey& k);
    bool button(int b, int32 x, int32 y);
    void resize(int32 w, int32 h);
    void setFontOffset(int32 offset);
    void cancel(); // closes an open dialog without calling done

private:
    struct Impl;
    ExHost& host;
    std::unique_ptr<Impl> impl;
};

#endif//__filedlg_h__
