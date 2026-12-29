/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exdoc_h__
#define __exdoc_h__

#include "exbasic.h"
#include "exxml.h"

// Diagnostics produced while reading a UI document.
//
struct ExDiag {
    enum Level { Error, Warning } level;
    int         line;
    std::string message;
};

// Validated, instantiation-free form of a UI document. Shared by the runtime
// loader (ExDoc), the code generator and the "check" command.
//
struct ExModelNode {
    const ExClass*   klass = nullptr;
    std::string      id;
    bool             autoId = false;   // no id in the document: generated name
    int              line = 0;
    std::vector<std::pair<const ExProp*, ExValue>> props;     // setter order, without "id"
    std::vector<std::pair<ExEvent, std::string>>   events;    // event -> handler name
    std::vector<std::unique_ptr<ExModelNode>>      children;

    const ExValue* findProp(const char* name) const noexcept;
    int32 intProp(const char* name, int32 def) const noexcept;
};

struct ExResDecl {
    enum Kind { Font, Image } kind;
    std::string id;
    std::string file;      // as written in the document (relative to the document)
    bool        isDefault; // Font only
    int         line;
};

struct ExModel {
    std::string path;      // document file ("" when parsed from a string)
    std::string baseDir;   // directory used to resolve resource files
    std::vector<ExResDecl> resources;
    std::unique_ptr<ExModelNode> root;
    std::vector<ExDiag> diags;

    bool ok() const noexcept;
    size_t count(ExDiag::Level level) const noexcept;
    std::string report() const; // "file:line: error: message" lines

    static bool parseFile(const std::string& path, ExModel& out);
    static bool parseString(const std::string& xml, const std::string& baseDir, ExModel& out);
    static std::string resolve(const std::string& baseDir, const std::string& file);
};

// Runtime document: builds live widgets from a model and binds event handlers by name.
//
class ExDoc {
public:
    ExDoc() noexcept = default;
    ~ExDoc() { closing = true; unload(); }
    ExDoc(const ExDoc&) = delete;
    ExDoc& operator=(const ExDoc&) = delete;

    // Build a replacement before releasing the current tree. A later build or
    // unload from a widget callback supersedes the interrupted operation.
    bool load(const std::string& path, ExWidget* parent);     // parse + build
    bool build(const ExModel& model, ExWidget* parent);     // build from a parsed model
    // Load into a resource scope owned by this widget tree, not the shared legacy registry.
    // The parent must belong to a live window.
    bool buildIsolated(const ExModel& model, ExWidget* parent);
    void unload();                                            // destroy the widget tree

    ExScreen* screen() const noexcept { return rootLife.expired() ? nullptr : root; }
    // First live match in document tree order, including dynamically added widgets.
    ExBasic* find(const std::string& id) const;
    template <typename T> T* get(const std::string& id) const {
        ExBasic* w = find(id);
        return ((w != nullptr) && ExIsBase<T>(w)) ? static_cast<T*>(w) : nullptr;
    }

    // Bind handler to every widget event whose document handler name is 'name'.
    // Returns the number of bindings made.
    int bind(const std::string& name, ExBasic::Handler fn);
    std::vector<std::string> handlerNames() const;

    const std::vector<ExDiag>& diagnostics() const noexcept { return diags; }
    std::string report() const;

private:
    bool buildWithResources(const ExModel& model, ExWidget* parent, bool isolated, bool includeWarnings);
    void loadResources(const ExModel& model, ExRes& res);
    bool create(const ExModelNode& node, ExWidget* parent, const std::shared_ptr<ExRes>& scope,
                const ExWeakLife& operation);
    void collect(ExBasic* w, std::vector<ExBasic*>& out) const;

    ExLife revision;
    ExWeakLife rootLife;
    ExScreen* root = nullptr;
    bool closing = false;
    std::string path;
    std::vector<ExDiag> diags;
};

#endif//__exdoc_h__
