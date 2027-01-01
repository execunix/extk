/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __textsession_h__
#define __textsession_h__

#include <extexteditor.h>
#include <utility>
#include <vector>

// checkpoint() receives every open tab. Destruction alone retains the last
// checkpoint. Call close() only after the user has confirmed closing the tabs.
class TextSession {
public:
    struct Tab {
        std::shared_ptr<ExTextDocument> doc;
        ExTextEditor::View view;
    };
    TextSession();
    ~TextSession();
    bool checkpoint(const std::vector<Tab>& tabs, std::string& err);
    bool restore(std::vector<Tab>& tabs, std::string& err);
    void remember(const std::string& path, const std::string& encoding);
    std::vector<std::pair<std::string, std::string>> recent() const;
    void close();

private:
    struct Data;
    std::unique_ptr<Data> data;
};

#endif//__textsession_h__
