/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __editor_h__
#define __editor_h__

#include <exbuilder.h>

#include <functional>
#include <memory>
#include <string>
#include <vector>

// A widget in the document, addressed by child indices from <Screen> (<Resources> is not
// counted). The empty path is the screen itself. Paths survive undo/redo, pointers do not.
using UiPath = std::vector<int>;

struct UiGeometry {
    UiPath path;
    int32 x;
    int32 y;
    int32 w;
    int32 h;
};

struct UiResource {
    bool font;
    std::string id;
    std::string file;
    bool isDefault;
};

// UiEditor - the editable UI document behind the GUI builder (no display needed).
//
// The document is kept as an XML tree so that it saves back in the same form it was read.
// Every edit is validated (property types, ranges, ids, handler names) and the result must
// still parse as a UI document; a rejected edit leaves the document unchanged. Each edit is
// one undo step.
//
class UiEditor {
public:
    UiEditor();

    // document
    void newDocument(int32 w = 800, int32 h = 480);
    bool load(const std::string& file, std::string& err);
    bool save(const std::string& file, std::string& err, bool overwrite = false); // "" keeps the current path
    std::string toXml() const;
    const std::string& getPath() const noexcept { return path; }
    void setPath(const std::string& p) { path = p; originalXml.clear(); }
    // A valid Screen always has nonempty XML, even before the first edit.
    bool hasDiskCopy() const noexcept { return !originalXml.empty(); }
    std::string baseDir() const;
    bool isModified() const { return toXml() != savedXml; }
    void markSaved() { savedXml = originalXml = toXml(); } // project save persisted this screen

    // structure
    ExXmlNode* root() noexcept { return doc.get(); }
    const ExXmlNode* root() const noexcept { return doc.get(); }
    ExXmlNode* node(const UiPath& p) noexcept;
    const ExXmlNode* node(const UiPath& p) const noexcept;
    std::vector<const ExXmlNode*> children(const ExXmlNode* n) const; // widget elements only
    static const ExClass* classOf(const ExXmlNode* n);
    static std::string attr(const ExXmlNode* n, const std::string& name);
    static bool hasAttr(const ExXmlNode* n, const std::string& name) noexcept;
    static int32 intAttr(const ExXmlNode* n, const char* name, int32 def = 0) noexcept;
    std::vector<std::string> resourceIds(bool fonts) const;
    std::vector<UiResource> resources() const;
    void walk(const std::function<void(const UiPath&, const ExXmlNode*, int depth)>& fn) const; // pre-order

    // edits
    bool addWidget(const UiPath& parent, const ExClass* k, int32 x, int32 y, int32 w, int32 h,
                   UiPath& out, std::string& err);
    bool setAttr(const UiPath& p, const std::string& name, const std::string& value, std::string& err); // "" removes
    bool setAttrs(const std::vector<UiPath>& paths, const std::string& name, const std::string& value,
                  std::string& err); // atomic multi-widget attribute edit
    bool setFlag(const std::vector<UiPath>& paths, const std::string& name, const std::string& flag, bool enabled,
                 std::string& err); // change just one named flag in each widget, atomically
    bool setGeometry(const UiPath& p, int32 x, int32 y, int32 w, int32 h, std::string& err);
    bool setGeometries(const std::vector<UiGeometry>& geometries, std::string& err);
    bool remove(const UiPath& p, std::string& err);
    bool removeMany(const std::vector<UiPath>& paths, std::string& err);
    bool addResource(bool font, const std::string& id, const std::string& file, bool isDefault, std::string& err);
    bool setDefaultFont(const std::string& id, std::string& err);
    bool removeResource(bool font, const std::string& id, std::string& err);
    bool moveMany(const std::vector<UiPath>& paths, const UiPath& newParent,
                  const std::vector<UiGeometry>& geometries, std::vector<UiPath>& out, std::string& err);
    bool duplicate(const UiPath& p, UiPath& out, std::string& err);
    bool duplicateMany(const std::vector<UiPath>& paths, std::vector<UiPath>& out, std::string& err);
    bool reorder(const UiPath& p, int delta, UiPath& out); // +1 front, -1 back (z-order)
    bool undo();
    bool redo();
    bool canUndo() const noexcept { return !undoStack.empty(); }
    bool canRedo() const noexcept { return !redoStack.empty(); }

    // derived
    bool model(ExModel& out) const; // parse the current document (diagnostics in out.diags)
    std::string uniqueId(const std::string& base) const;
    std::string suggestHandler(const UiPath& p, ExEvent ev) const;
    std::vector<std::string> handlerNames() const;
    static bool canPlace(const ExClass* k) noexcept;
    static void defaultSize(const ExClass* k, int32& w, int32& h) noexcept;

    // code
    bool generate(const ExCodegenOptions& opt, ExCodegenResult& res, std::string& err) const;

private:
    void pushUndo();
    bool restore(const std::string& xml);
    bool commitOrRevert(const std::string& before, std::string& err);
    void sortAttrs(ExXmlNode* n) const;
    void collectIds(const ExXmlNode* n, std::vector<std::string>& out) const;

    std::unique_ptr<ExXmlNode> doc;
    std::string path;
    std::string savedXml;    // normalized for undo and dirty checks
    std::string originalXml; // exact bytes loaded from or saved to disk
    std::vector<std::string> undoStack;
    std::vector<std::string> redoStack;
};

#endif//__editor_h__
