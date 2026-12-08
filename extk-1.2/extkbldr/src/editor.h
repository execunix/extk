//
// Copyright (C) 2026 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//

#ifndef _editor_h_
#define _editor_h_

#include <exui.h>

#include <functional>
#include <memory>
#include <string>
#include <vector>

// A widget in the document, addressed by child indices from <Screen> (<Resources> is not
// counted). The empty path is the screen itself. Paths survive undo/redo, pointers do not.
typedef std::vector<int> UiPath;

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
    bool save(const std::string& file, std::string& err); // "" keeps the current path
    std::string toXml() const;
    const std::string& getPath() const { return path; }
    void setPath(const std::string& p) { path = p; }
    std::string baseDir() const;
    bool isModified() const { return toXml() != savedXml; }

    // structure
    ExUiXmlNode* root() const { return doc.get(); }
    ExUiXmlNode* node(const UiPath& p) const;
    std::vector<ExUiXmlNode*> children(const ExUiXmlNode* n) const; // widget elements only
    static const ExUiClass* classOf(const ExUiXmlNode* n);
    static std::string attr(const ExUiXmlNode* n, const std::string& name);
    static bool hasAttr(const ExUiXmlNode* n, const std::string& name);
    static int32 intAttr(const ExUiXmlNode* n, const char* name, int32 def = 0);
    std::vector<std::string> resourceIds(bool fonts) const;
    void walk(const std::function<void(const UiPath&, ExUiXmlNode*, int depth)>& fn) const; // pre-order

    // edits
    bool addWidget(const UiPath& parent, const ExUiClass* k, int32 x, int32 y, int32 w, int32 h,
                   UiPath& out, std::string& err);
    bool setAttr(const UiPath& p, const std::string& name, const std::string& value, std::string& err); // "" removes
    bool setGeometry(const UiPath& p, int32 x, int32 y, int32 w, int32 h, std::string& err);
    bool remove(const UiPath& p, std::string& err);
    bool duplicate(const UiPath& p, UiPath& out, std::string& err);
    bool reorder(const UiPath& p, int delta, UiPath& out); // +1 front, -1 back (z-order)
    bool undo();
    bool redo();
    bool canUndo() const { return !undoStack.empty(); }
    bool canRedo() const { return !redoStack.empty(); }

    // derived
    bool model(ExUiModel& out) const; // parse the current document (diagnostics in out.diags)
    std::string uniqueId(const std::string& base) const;
    std::string suggestHandler(const UiPath& p, ExUiEvent ev) const;
    std::vector<std::string> handlerNames() const;
    static void defaultSize(const ExUiClass* k, int32& w, int32& h);

    // code
    bool generate(const ExUiCodegenOptions& opt, ExUiCodegenResult& res, std::string& err) const;

private:
    void pushUndo();
    bool restore(const std::string& xml);
    bool commitOrRevert(const std::string& before, std::string& err);
    void sortAttrs(ExUiXmlNode* n) const;
    void collectIds(const ExUiXmlNode* n, std::vector<std::string>& out) const;

    std::unique_ptr<ExUiXmlNode> doc;
    std::string path;
    std::string savedXml;
    std::vector<std::string> undoStack;
    std::vector<std::string> redoStack;
};

#endif // _editor_h_
