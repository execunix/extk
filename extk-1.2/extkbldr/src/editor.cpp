//
// Copyright (C) 2026 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//

#include "editor.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <set>

namespace {

const size_t kUndoLimit = 200U;

std::unique_ptr<ExUiXmlNode> cloneNode(const ExUiXmlNode& n) {
    std::unique_ptr<ExUiXmlNode> c(new ExUiXmlNode());
    c->name = n.name;
    c->text = n.text;
    c->line = n.line;
    c->attrs = n.attrs;
    for (const auto& ch : n.children) {
        c->children.push_back(cloneNode(*ch));
    }
    return c;
}

bool isWidgetNode(const ExUiXmlNode* n) {
    return n->name != "Resources";
}

ExUiXmlAttr* findAttrMutable(ExUiXmlNode* n, const std::string& name) {
    for (ExUiXmlAttr& a : n->attrs) {
        if (a.name == name) {
            return &a;
        }
    }
    return nullptr;
}

void setRaw(ExUiXmlNode* n, const std::string& name, const std::string& value) {
    ExUiXmlAttr* a = findAttrMutable(n, name);
    if (a != nullptr) {
        a->value = value;
    } else {
        n->attrs.push_back({ name, value, 0 });
    }
}

void eraseRaw(ExUiXmlNode* n, const std::string& name) {
    n->attrs.erase(std::remove_if(n->attrs.begin(), n->attrs.end(),
                                  [&name](const ExUiXmlAttr& a) { return a.name == name; }),
                   n->attrs.end());
}

std::string stripDigits(const std::string& s) {
    size_t e = s.size();
    while (e > 0 && isdigit(static_cast<unsigned char>(s[e - 1]))) {
        --e;
    }
    return (e == 0) ? s : s.substr(0, e);
}

struct Defaults {
    const char* tag;
    int32 w;
    int32 h;
    const char* attrs[3][2];
};

const Defaults kDefaults[] = {
    { "Panel", 240, 160, { { "bg", "#272930" }, { "radius", "8" }, { nullptr, nullptr } } },
    { "Label", 120, 32, { { "text", "Label" }, { nullptr, nullptr } } },
    { "Button", 120, 44, { { "text", "Button" }, { nullptr, nullptr } } },
    { "Image", 160, 120, { { nullptr, nullptr } } },
    { "CheckBox", 160, 32, { { "text", "CheckBox" }, { nullptr, nullptr } } },
    { "RadioButton", 160, 32, { { "text", "RadioButton" }, { nullptr, nullptr } } },
    { "Switch", 56, 28, { { nullptr, nullptr } } },
    { "Slider", 200, 32, { { "value", "50" }, { nullptr, nullptr } } },
    { "ProgressBar", 200, 12, { { "value", "50" }, { nullptr, nullptr } } },
    { "SpinBox", 160, 40, { { nullptr, nullptr } } },
    { "ListBox", 200, 160, { { "items", "Item 1|Item 2|Item 3" }, { nullptr, nullptr } } },
    { "ComboBox", 200, 40, { { "items", "Item 1|Item 2|Item 3" }, { "selected", "0" }, { nullptr, nullptr } } },
    { "TabBar", 300, 36, { { "items", "Tab 1|Tab 2|Tab 3" }, { nullptr, nullptr } } },
    { "Gauge", 140, 140, { { "value", "50" }, { nullptr, nullptr } } },
};

const Defaults* defaultsFor(const ExUiClass* k) {
    for (const Defaults& d : kDefaults) {
        if (strcmp(d.tag, k->tag) == 0) {
            return &d;
        }
    }
    return nullptr;
}

} // namespace

UiEditor::UiEditor() {
    newDocument();
}

void UiEditor::newDocument(int32 w, int32 h) {
    doc.reset(new ExUiXmlNode());
    doc->name = "Screen";
    doc->line = 1;
    doc->attrs.push_back({ "id", "mainScreen", 0 });
    doc->attrs.push_back({ "w", std::to_string(w), 0 });
    doc->attrs.push_back({ "h", std::to_string(h), 0 });
    doc->attrs.push_back({ "bg", "#1E1F24", 0 });
    path.clear();
    undoStack.clear();
    redoStack.clear();
    savedXml = toXml();
}

bool UiEditor::load(const std::string& file, std::string& err) {
    ExUiXmlError xerr;
    std::unique_ptr<ExUiXmlNode> x = ExUiXml::parseFile(file, xerr);
    if (!x) {
        err = file + ":" + std::to_string(xerr.line) + ": " + xerr.message;
        return false;
    }
    ExUiModel m;
    (void)ExUiModel::parseFile(file, m);
    if (!m.ok()) {
        err = m.report();
        return false;
    }
    doc = std::move(x);
    path = file;
    undoStack.clear();
    redoStack.clear();
    savedXml = toXml();
    return true;
}

bool UiEditor::save(const std::string& file, std::string& err) {
    const std::string target = file.empty() ? path : file;
    if (target.empty()) {
        err = "no file name";
        return false;
    }
    const std::string xml = toXml();
    std::ofstream out(target, std::ios::out | std::ios::binary | std::ios::trunc);
    if (!out) {
        err = "cannot write " + target;
        return false;
    }
    out << xml;
    if (!out) {
        err = "write failed: " + target;
        return false;
    }
    path = target;
    savedXml = xml;
    return true;
}

std::string UiEditor::toXml() const {
    std::string out = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    ExUiXml::write(*doc, out);
    return out;
}

std::string UiEditor::baseDir() const {
    const size_t slash = path.find_last_of('/');
    if (path.empty()) {
        return ".";
    }
    return (slash == std::string::npos) ? "." : (slash == 0U ? "/" : path.substr(0, slash));
}

// structure
//
ExUiXmlNode* UiEditor::node(const UiPath& p) const {
    ExUiXmlNode* n = doc.get();
    for (int idx : p) {
        std::vector<ExUiXmlNode*> ch = children(n);
        if (idx < 0 || idx >= static_cast<int>(ch.size())) {
            return nullptr;
        }
        n = ch[static_cast<size_t>(idx)];
    }
    return n;
}

std::vector<ExUiXmlNode*> UiEditor::children(const ExUiXmlNode* n) const {
    std::vector<ExUiXmlNode*> out;
    if (n == nullptr) {
        return out;
    }
    for (const auto& c : n->children) {
        if (isWidgetNode(c.get())) {
            out.push_back(c.get());
        }
    }
    return out;
}

const ExUiClass* UiEditor::classOf(const ExUiXmlNode* n) {
    return (n != nullptr) ? ExUiRegistry::find(n->name.c_str()) : nullptr;
}

std::string UiEditor::attr(const ExUiXmlNode* n, const std::string& name) {
    const ExUiXmlAttr* a = (n != nullptr) ? n->findAttr(name.c_str()) : nullptr;
    return (a != nullptr) ? a->value : std::string();
}

bool UiEditor::hasAttr(const ExUiXmlNode* n, const std::string& name) {
    return n != nullptr && n->findAttr(name.c_str()) != nullptr;
}

int32 UiEditor::intAttr(const ExUiXmlNode* n, const char* name, int32 def) {
    const ExUiXmlAttr* a = (n != nullptr) ? n->findAttr(name) : nullptr;
    return (a != nullptr) ? static_cast<int32>(strtol(a->value.c_str(), nullptr, 10)) : def;
}

std::vector<std::string> UiEditor::resourceIds(bool fonts) const {
    std::vector<std::string> out;
    for (const auto& c : doc->children) {
        if (c->name != "Resources") {
            continue;
        }
        for (const auto& r : c->children) {
            if (r->name == (fonts ? "Font" : "Image")) {
                const char* id = r->attr("id");
                if (id != nullptr && *id != '\0') {
                    out.push_back(id);
                }
            }
        }
    }
    return out;
}

void UiEditor::walk(const std::function<void(const UiPath&, ExUiXmlNode*, int)>& fn) const {
    std::function<void(ExUiXmlNode*, UiPath&, int)> rec = [&](ExUiXmlNode* n, UiPath& p, int depth) {
        fn(p, n, depth);
        std::vector<ExUiXmlNode*> ch = children(n);
        for (size_t i = 0; i < ch.size(); ++i) {
            p.push_back(static_cast<int>(i));
            rec(ch[i], p, depth + 1);
            p.pop_back();
        }
    };
    UiPath p;
    rec(doc.get(), p, 0);
}

// edits
//
void UiEditor::pushUndo() {
    undoStack.push_back(toXml());
    if (undoStack.size() > kUndoLimit) {
        undoStack.erase(undoStack.begin());
    }
    redoStack.clear();
}

bool UiEditor::restore(const std::string& xml) {
    ExUiXmlError xerr;
    std::unique_ptr<ExUiXmlNode> x = ExUiXml::parse(xml, xerr);
    if (!x) {
        return false;
    }
    doc = std::move(x);
    return true;
}

// After a structural change: keep it only if the document still parses without errors.
bool UiEditor::commitOrRevert(const std::string& before, std::string& err) {
    ExUiModel m;
    if (model(m)) {
        undoStack.push_back(before);
        if (undoStack.size() > kUndoLimit) {
            undoStack.erase(undoStack.begin());
        }
        redoStack.clear();
        return true;
    }
    for (const ExUiDiag& d : m.diags) {
        if (d.level == ExUiDiag::Error) {
            err = d.message;
            break;
        }
    }
    if (err.empty()) {
        err = "the document would not be valid";
    }
    (void)restore(before);
    return false;
}

void UiEditor::sortAttrs(ExUiXmlNode* n) const {
    const ExUiClass* k = classOf(n);
    std::vector<const ExUiProp*> props;
    if (k != nullptr) {
        k->collectProps(props);
    }
    auto rank = [&props](const std::string& name) -> int {
        static const char* const kFirst[] = { "id", "x", "y", "w", "h" };
        for (int i = 0; i < 5; ++i) {
            if (name == kFirst[i]) {
                return i;
            }
        }
        // class properties first (in table order), then the common ones, then events
        for (size_t i = 0; i < props.size(); ++i) {
            if (name == props[i]->name) {
                const bool common = ExUiWidget::klass.findProp(props[i]->name) != nullptr;
                return (common ? 100 : 10) + static_cast<int>(i);
            }
        }
        ExUiEvent ev;
        if (exuiEventFromAttr(name.c_str(), ev)) {
            return 300 + static_cast<int>(ev);
        }
        return 400;
    };
    std::stable_sort(n->attrs.begin(), n->attrs.end(),
                     [&rank](const ExUiXmlAttr& a, const ExUiXmlAttr& b) { return rank(a.name) < rank(b.name); });
}

void UiEditor::collectIds(const ExUiXmlNode* n, std::vector<std::string>& out) const {
    const ExUiXmlAttr* a = n->findAttr("id");
    if (a != nullptr && !a->value.empty()) {
        out.push_back(a->value);
    }
    for (const ExUiXmlNode* c : children(n)) {
        collectIds(c, out);
    }
}

std::string UiEditor::uniqueId(const std::string& base) const {
    std::vector<std::string> ids;
    collectIds(doc.get(), ids);
    std::set<std::string> used(ids.begin(), ids.end());
    // id-less widgets get "<tag>N" names from the model, which always avoids explicit ids
    for (int i = 1;; ++i) {
        const std::string cand = base + std::to_string(i);
        if (used.count(cand) == 0U) {
            return cand;
        }
    }
}

void UiEditor::defaultSize(const ExUiClass* k, int32& w, int32& h) {
    const Defaults* d = defaultsFor(k);
    w = (d != nullptr) ? d->w : 120;
    h = (d != nullptr) ? d->h : 40;
}

bool UiEditor::addWidget(const UiPath& parent, const ExUiClass* k, int32 x, int32 y, int32 w, int32 h,
                         UiPath& out, std::string& err) {
    ExUiXmlNode* pn = node(parent);
    const ExUiClass* pk = classOf(pn);
    if (pn == nullptr || pk == nullptr || !pk->container) {
        err = "the parent cannot contain widgets";
        return false;
    }
    if (k == nullptr || k->create == nullptr || k == &ExUiScreen::klass) {
        err = "this class cannot be placed";
        return false;
    }
    const std::string before = toXml();
    std::string base(k->tag);
    base[0] = static_cast<char>(tolower(static_cast<unsigned char>(base[0])));
    std::unique_ptr<ExUiXmlNode> n(new ExUiXmlNode());
    n->name = k->tag;
    n->line = 0;
    n->attrs.push_back({ "id", uniqueId(base), 0 });
    n->attrs.push_back({ "x", std::to_string(x), 0 });
    n->attrs.push_back({ "y", std::to_string(y), 0 });
    n->attrs.push_back({ "w", std::to_string(std::max(1, w)), 0 });
    n->attrs.push_back({ "h", std::to_string(std::max(1, h)), 0 });
    const Defaults* d = defaultsFor(k);
    if (d != nullptr) {
        for (const auto& a : d->attrs) {
            if (a[0] == nullptr) {
                break;
            }
            n->attrs.push_back({ a[0], a[1], 0 });
        }
    }
    sortAttrs(n.get());
    pn = node(parent); // still valid: nothing changed yet
    pn->children.push_back(std::move(n));
    if (!commitOrRevert(before, err)) {
        return false;
    }
    out = parent;
    out.push_back(static_cast<int>(children(node(parent)).size()) - 1);
    return true;
}

bool UiEditor::setAttr(const UiPath& p, const std::string& name, const std::string& value, std::string& err) {
    ExUiXmlNode* n = node(p);
    const ExUiClass* k = classOf(n);
    if (n == nullptr || k == nullptr) {
        err = "no such widget";
        return false;
    }
    if (attr(n, name) == value && (hasAttr(n, name) || value.empty())) {
        return true; // no change
    }
    ExUiEvent ev;
    if (exuiEventFromAttr(name.c_str(), ev)) {
        if (!k->hasEvent(ev)) {
            err = std::string(k->tag) + " has no event " + name;
            return false;
        }
        if (!value.empty() && !exuiIsIdentifier(value)) {
            err = "handler '" + value + "' must be a C++ identifier";
            return false;
        }
    } else {
        const ExUiProp* prop = k->findProp(name.c_str());
        if (prop == nullptr) {
            err = std::string(k->tag) + " has no property '" + name + "'";
            return false;
        }
        if (p.empty() && value.empty() && (name == "w" || name == "h")) {
            err = "the screen needs a size";
            return false;
        }
        if (!value.empty()) {
            ExUiValue v;
            if (!exuiParseValue(*prop, value, v, err)) {
                err = name + ": " + err;
                return false;
            }
            if (name == "id") {
                if (!exuiIsIdentifier(value)) {
                    err = "id '" + value + "' must be a C++ identifier";
                    return false;
                }
                std::vector<std::string> ids;
                collectIds(doc.get(), ids);
                if (std::count(ids.begin(), ids.end(), value) > 0) {
                    err = "id '" + value + "' is already used";
                    return false;
                }
            }
        }
    }
    const std::string before = toXml();
    if (value.empty()) {
        eraseRaw(n, name);
    } else {
        setRaw(n, name, value);
        sortAttrs(n);
    }
    return commitOrRevert(before, err);
}

bool UiEditor::setGeometry(const UiPath& p, int32 x, int32 y, int32 w, int32 h, std::string& err) {
    ExUiXmlNode* n = node(p);
    if (n == nullptr) {
        err = "no such widget";
        return false;
    }
    if (intAttr(n, "x") == x && intAttr(n, "y") == y && intAttr(n, "w") == w && intAttr(n, "h") == h &&
        hasAttr(n, "w") && hasAttr(n, "h")) {
        return true;
    }
    const std::string before = toXml();
    if (!p.empty()) {
        setRaw(n, "x", std::to_string(std::max(-32768, std::min(32767, x))));
        setRaw(n, "y", std::to_string(std::max(-32768, std::min(32767, y))));
    }
    setRaw(n, "w", std::to_string(std::max(1, std::min(32767, w))));
    setRaw(n, "h", std::to_string(std::max(1, std::min(32767, h))));
    sortAttrs(n);
    return commitOrRevert(before, err);
}

bool UiEditor::remove(const UiPath& p, std::string& err) {
    if (p.empty()) {
        err = "the screen cannot be deleted";
        return false;
    }
    UiPath pp(p.begin(), p.end() - 1);
    ExUiXmlNode* parent = node(pp);
    ExUiXmlNode* n = node(p);
    if (parent == nullptr || n == nullptr) {
        err = "no such widget";
        return false;
    }
    const std::string before = toXml();
    for (auto it = parent->children.begin(); it != parent->children.end(); ++it) {
        if (it->get() == n) {
            parent->children.erase(it);
            break;
        }
    }
    return commitOrRevert(before, err);
}

bool UiEditor::duplicate(const UiPath& p, UiPath& out, std::string& err) {
    if (p.empty()) {
        err = "the screen cannot be duplicated";
        return false;
    }
    UiPath pp(p.begin(), p.end() - 1);
    ExUiXmlNode* parent = node(pp);
    ExUiXmlNode* n = node(p);
    if (parent == nullptr || n == nullptr) {
        err = "no such widget";
        return false;
    }
    const std::string before = toXml();
    std::unique_ptr<ExUiXmlNode> copy = cloneNode(*n);
    setRaw(copy.get(), "x", std::to_string(intAttr(n, "x") + 16));
    setRaw(copy.get(), "y", std::to_string(intAttr(n, "y") + 16));
    // fresh ids for the copy and its children (assigned one by one, so they stay unique)
    std::vector<ExUiXmlNode*> renames;
    std::function<void(ExUiXmlNode*)> rec = [&](ExUiXmlNode* c) {
        if (hasAttr(c, "id")) {
            renames.push_back(c);
        }
        for (const auto& ch : c->children) {
            if (isWidgetNode(ch.get())) {
                rec(ch.get());
            }
        }
    };
    rec(copy.get());
    size_t at = 0;
    for (; at < parent->children.size(); ++at) {
        if (parent->children[at].get() == n) {
            break;
        }
    }
    ExUiXmlNode* inserted = copy.get();
    for (ExUiXmlNode* c : renames) {
        eraseRaw(c, "id"); // not visible to uniqueId() while detached
    }
    parent->children.insert(parent->children.begin() + static_cast<long>(at + 1), std::move(copy));
    for (ExUiXmlNode* c : renames) {
        std::string base = stripDigits(c->name);
        base[0] = static_cast<char>(tolower(static_cast<unsigned char>(base[0])));
        setRaw(c, "id", uniqueId(base));
        sortAttrs(c);
    }
    sortAttrs(inserted);
    if (!commitOrRevert(before, err)) {
        return false;
    }
    out = p;
    out.back() += 1;
    return true;
}

bool UiEditor::reorder(const UiPath& p, int delta, UiPath& out) {
    if (p.empty() || delta == 0) {
        return false;
    }
    UiPath pp(p.begin(), p.end() - 1);
    ExUiXmlNode* parent = node(pp);
    std::vector<ExUiXmlNode*> sib = children(parent);
    const int i = p.back();
    const int j = i + (delta > 0 ? 1 : -1);
    if (parent == nullptr || i < 0 || j < 0 || j >= static_cast<int>(sib.size())) {
        return false;
    }
    // swap the two siblings inside parent->children (which may also hold <Resources>)
    size_t ai = parent->children.size(), aj = parent->children.size();
    for (size_t k = 0; k < parent->children.size(); ++k) {
        if (parent->children[k].get() == sib[static_cast<size_t>(i)]) ai = k;
        if (parent->children[k].get() == sib[static_cast<size_t>(j)]) aj = k;
    }
    pushUndo();
    std::swap(parent->children[ai], parent->children[aj]);
    out = p;
    out.back() = j;
    return true;
}

bool UiEditor::undo() {
    if (undoStack.empty()) {
        return false;
    }
    redoStack.push_back(toXml());
    const std::string xml = undoStack.back();
    undoStack.pop_back();
    return restore(xml);
}

bool UiEditor::redo() {
    if (redoStack.empty()) {
        return false;
    }
    undoStack.push_back(toXml());
    const std::string xml = redoStack.back();
    redoStack.pop_back();
    return restore(xml);
}

// derived
//
bool UiEditor::model(ExUiModel& out) const {
    const bool ok = ExUiModel::parseString(toXml(), baseDir(), out);
    out.path = path.empty() ? std::string("untitled.xml") : path;
    return ok;
}

std::string UiEditor::suggestHandler(const UiPath& p, ExUiEvent ev) const {
    ExUiXmlNode* n = node(p);
    std::string base = attr(n, "id");
    if (base.empty() && n != nullptr) {
        base = n->name;
        base[0] = static_cast<char>(tolower(static_cast<unsigned char>(base[0])));
    }
    static const char* const kSuffix[] = { "Clicked", "Changed", "Pressed", "Released" };
    std::string name = base + kSuffix[static_cast<int>(ev)];
    std::vector<std::string> ids;
    collectIds(doc.get(), ids);
    if (std::count(ids.begin(), ids.end(), name) > 0) {
        name += "Cb";
    }
    return name;
}

std::vector<std::string> UiEditor::handlerNames() const {
    std::vector<std::string> out;
    walk([&out](const UiPath&, ExUiXmlNode* n, int) {
        for (int e = 0; e < static_cast<int>(ExUiEvent::Max); ++e) {
            const std::string h = attr(n, exuiEventAttr(static_cast<ExUiEvent>(e)));
            if (!h.empty() && std::find(out.begin(), out.end(), h) == out.end()) {
                out.push_back(h);
            }
        }
    });
    return out;
}

// code
//
bool UiEditor::generate(const ExUiCodegenOptions& opt, ExUiCodegenResult& res, std::string& err) const {
    if (path.empty()) {
        err = "save the document first";
        return false;
    }
    ExUiModel m;
    if (!model(m)) {
        err = m.report();
        return false;
    }
    std::vector<ExUiCodegenFile> files;
    if (!ExUiCodegen::generate(m, opt, files, err)) {
        return false;
    }
    return ExUiCodegen::write(files, opt, res, err);
}
