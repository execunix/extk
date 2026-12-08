/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __exuidoc_h__
#define __exuidoc_h__

#include "exuiwidget.h"
#include "exuixml.h"

// Diagnostics produced while reading a UI document.
//
struct ExUiDiag {
    enum Level { Error, Warning } level;
    int         line;
    std::string message;
};

// Validated, instantiation-free form of a UI document. Shared by the runtime
// loader (ExUiDoc), the code generator and the "check" command.
//
struct ExUiModelNode {
    const ExUiClass* klass = nullptr;
    std::string      id;
    bool             autoId = false;   // no id in the document: generated name
    int              line = 0;
    std::vector<std::pair<const ExUiProp*, ExUiValue>> props;     // document order, without "id"
    std::vector<std::pair<ExUiEvent, std::string>>     events;    // event -> handler name
    std::vector<std::unique_ptr<ExUiModelNode>>        children;

    const ExUiValue* findProp(const char* name) const;
    int32 intProp(const char* name, int32 def) const;
};

struct ExUiResDecl {
    enum Kind { Font, Image } kind;
    std::string id;
    std::string file;      // as written in the document (relative to the document)
    bool        isDefault; // Font only
    int         line;
};

struct ExUiModel {
    std::string path;      // document file ("" when parsed from a string)
    std::string baseDir;   // directory used to resolve resource files
    std::vector<ExUiResDecl> resources;
    std::unique_ptr<ExUiModelNode> root;
    std::vector<ExUiDiag> diags;

    bool ok() const;
    size_t count(ExUiDiag::Level level) const;
    std::string report() const; // "file:line: error: message" lines

    static bool parseFile(const std::string& path, ExUiModel& out);
    static bool parseString(const std::string& xml, const std::string& baseDir, ExUiModel& out);
    static std::string resolve(const std::string& baseDir, const std::string& file);
};

// Runtime document: builds live widgets from a model and binds event handlers by name.
//
class ExUiDoc {
public:
    ExUiDoc() noexcept : root(nullptr) {}
    ~ExUiDoc() { unload(); }

    bool load(const std::string& path, ExWidget* parent);     // parse + build
    bool build(const ExUiModel& model, ExWidget* parent);     // build from a parsed model
    void unload();                                            // destroy the widget tree

    ExUiScreen* screen() const { return root; }
    ExUiWidget* find(const std::string& id) const;
    template <typename T> T* get(const std::string& id) const {
        ExUiWidget* w = find(id);
        return ((w != nullptr) && ExIsBase<T>(w)) ? static_cast<T*>(w) : nullptr;
    }

    // Bind handler to every widget event whose document handler name is 'name'.
    // Returns the number of bindings made.
    int bind(const std::string& name, ExUiWidget::Handler fn);
    std::vector<std::string> handlerNames() const;

    const std::vector<ExUiDiag>& diagnostics() const { return diags; }
    std::string report() const;

private:
    ExUiWidget* create(const ExUiModelNode& node, ExWidget* parent);
    void collect(ExUiWidget* w, std::vector<ExUiWidget*>& out) const;

    ExUiScreen* root;
    std::string path;
    std::map<std::string, ExUiWidget*> byId;
    std::vector<ExUiDiag> diags;
};

#endif//__exuidoc_h__
