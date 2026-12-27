/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __etdoc_h__
#define __etdoc_h__

#include "etwidget.h"
#include "etxml.h"

// Diagnostics produced while reading a UI document.
//
struct EtDiag {
    enum Level { Error, Warning } level;
    int         line;
    std::string message;
};

// Validated, instantiation-free form of a UI document. Shared by the runtime
// loader (EtDoc), the code generator and the "check" command.
//
struct EtModelNode {
    const EtClass*   klass = nullptr;
    std::string      id;
    bool             autoId = false;   // no id in the document: generated name
    int              line = 0;
    std::vector<std::pair<const EtProp*, EtValue>> props;     // document order, without "id"
    std::vector<std::pair<EtEvent, std::string>>   events;    // event -> handler name
    std::vector<std::unique_ptr<EtModelNode>>      children;

    const EtValue* findProp(const char* name) const noexcept;
    int32 intProp(const char* name, int32 def) const noexcept;
};

struct EtResDecl {
    enum Kind { Font, Image } kind;
    std::string id;
    std::string file;      // as written in the document (relative to the document)
    bool        isDefault; // Font only
    int         line;
};

struct EtModel {
    std::string path;      // document file ("" when parsed from a string)
    std::string baseDir;   // directory used to resolve resource files
    std::vector<EtResDecl> resources;
    std::unique_ptr<EtModelNode> root;
    std::vector<EtDiag> diags;

    bool ok() const noexcept;
    size_t count(EtDiag::Level level) const noexcept;
    std::string report() const; // "file:line: error: message" lines

    static bool parseFile(const std::string& path, EtModel& out);
    static bool parseString(const std::string& xml, const std::string& baseDir, EtModel& out);
    static std::string resolve(const std::string& baseDir, const std::string& file);
};

// Runtime document: builds live widgets from a model and binds event handlers by name.
//
class EtDoc {
public:
    EtDoc() noexcept : root(nullptr) {}
    ~EtDoc() { unload(); }
    EtDoc(const EtDoc&) = delete;
    EtDoc& operator=(const EtDoc&) = delete;

    bool load(const std::string& path, ExWidget* parent);     // parse + build
    bool build(const EtModel& model, ExWidget* parent);     // build from a parsed model
    // Load into a resource scope owned by this widget tree, not the shared legacy registry.
    // The parent must belong to a live window.
    bool buildIsolated(const EtModel& model, ExWidget* parent);
    void unload();                                            // destroy the widget tree

    EtScreen* screen() const noexcept { return root; }
    EtWidget* find(const std::string& id) const;
    template <typename T> T* get(const std::string& id) const {
        EtWidget* w = find(id);
        return ((w != nullptr) && ExIsBase<T>(w)) ? static_cast<T*>(w) : nullptr;
    }

    // Bind handler to every widget event whose document handler name is 'name'.
    // Returns the number of bindings made.
    int bind(const std::string& name, EtWidget::Handler fn);
    std::vector<std::string> handlerNames() const;

    const std::vector<EtDiag>& diagnostics() const noexcept { return diags; }
    std::string report() const;

private:
    bool buildWithResources(const EtModel& model, ExWidget* parent, bool isolated);
    EtWidget* create(const EtModelNode& node, ExWidget* parent, const std::shared_ptr<EtRes>& scope);
    uint32 onRootDestroyed(EtScreen* screen, ExCbInfo* cbinfo);
    void collect(EtWidget* w, std::vector<EtWidget*>& out) const;

    ExCallback rootDestroyed{this, &EtDoc::onRootDestroyed};
    EtScreen* root;
    std::string path;
    std::map<std::string, EtWidget*> byId;
    std::vector<EtDiag> diags;
};

#endif//__etdoc_h__
