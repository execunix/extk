/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exproject_h__
#define __exproject_h__

#include "exdoc.h"

#include <functional>
#include <set>

// Stage one file before replacing it. Existing symlinks keep their target.
bool exWriteTextFile(const std::string& file, const std::string& text, std::string& err);

struct ExProjectModule {
    enum Kind { Window, Dialog };
    Kind kind;
    std::string id;
    std::string file;
    std::string path;
    std::string xml;
    ExModel model;
};

struct ExProjectLink {
    enum Action { Open, Close };
    Action action;
    std::string module;
    std::string widget;
    std::string target;
};

// A collection of Screen XML documents and declarative links between them.
class ExProject {
public:
    std::string path;
    std::string title;
    std::string startup;
    std::vector<ExProjectModule> modules;
    std::vector<ExProjectLink> links;

    const ExProjectModule* module(const std::string& id) const noexcept;
    const ExProjectLink* link(const std::string& module, const std::string& widget) const noexcept;

    // A custom reader can supply unsaved text for the file names from the manifest.
    using ReadModule = std::function<bool(const std::string& authoredFile, std::string& xml)>;
    static bool load(const std::string& file, ExProject& out, std::string& err);
    static bool parse(const std::string& manifest, const std::string& projectFile, ExProject& out,
                      std::string& err, const ReadModule& read = {});
    std::string toXml() const;

    // Validate and queue this screen text for the next save, including text supplied by ReadModule.
    bool replaceScreen(const std::string& module, const std::string& xml, std::string& err);
    // An empty action removes the link from the specified widget.
    bool setLink(const std::string& module, const std::string& widget, const std::string& action,
                 const std::string& target, std::string& err);
    bool save(std::string& err) const;

private:
    mutable std::set<std::string> dirtyScreens;
};

#endif//__exproject_h__
