/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __etproject_h__
#define __etproject_h__

#include "etdoc.h"

#include <functional>
#include <set>

struct EtProjectModule {
    enum Kind { Window, Dialog };
    Kind kind;
    std::string id;
    std::string file;
    std::string path;
    std::string xml;
    EtModel model;
};

struct EtProjectLink {
    enum Action { Open, Close };
    Action action;
    std::string module;
    std::string widget;
    std::string target;
};

// A collection of Screen XML documents and declarative links between them.
class EtProject {
public:
    std::string path;
    std::string title;
    std::string startup;
    std::vector<EtProjectModule> modules;
    std::vector<EtProjectLink> links;

    const EtProjectModule* module(const std::string& id) const noexcept;
    const EtProjectLink* link(const std::string& module, const std::string& widget) const noexcept;

    // A custom reader can supply unsaved text for the file names from the manifest.
    using ReadModule = std::function<bool(const std::string& authoredFile, std::string& xml)>;
    static bool load(const std::string& file, EtProject& out, std::string& err);
    static bool parse(const std::string& manifest, const std::string& projectFile, EtProject& out,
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

#endif//__etproject_h__
