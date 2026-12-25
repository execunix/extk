/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "editor.h"
#include "builder.h"
#include "workfiles.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <set>

namespace {

constexpr size_t kUndoLimit = 200U;

std::unique_ptr<EtXmlNode> cloneNode(const EtXmlNode& n) {
    std::unique_ptr<EtXmlNode> c(new EtXmlNode());
    c->name = n.name;
    c->text = n.text;
    c->line = n.line;
    c->attrs = n.attrs;
    for (const auto& ch : n.children) {
        c->children.push_back(cloneNode(*ch));
    }
    return c;
}

bool isWidgetNode(const EtXmlNode* n) noexcept {
    return n->name != "Resources";
}

// Preserve the root's constness and skip <Resources> without allocating a
// temporary child vector at each step of the path.
template <typename Node>
Node* findWidget(Node* parent, const UiPath& path) noexcept {
    for (int index : path) {
        if (parent == nullptr || index < 0) {
            return nullptr;
        }
        Node* next = nullptr;
        for (const auto& child : parent->children) {
            if (!isWidgetNode(child.get())) {
                continue;
            }
            if (index == 0) {
                next = child.get();
                break;
            }
            --index;
        }
        parent = next;
    }
    return parent;
}

EtXmlAttr* findAttrMutable(EtXmlNode* n, const std::string& name) noexcept {
    for (EtXmlAttr& a : n->attrs) {
        if (a.name == name) {
            return &a;
        }
    }
    return nullptr;
}

void setRaw(EtXmlNode* n, const std::string& name, const std::string& value) {
    EtXmlAttr* a = findAttrMutable(n, name);
    if (a != nullptr) {
        a->value = value;
    } else {
        n->attrs.push_back({ name, value, 0 });
    }
}

void eraseRaw(EtXmlNode* n, const std::string& name) {
    n->attrs.erase(std::remove_if(n->attrs.begin(), n->attrs.end(),
                                  [&name](const EtXmlAttr& a) { return a.name == name; }),
                   n->attrs.end());
}

void setDefaultFontNode(EtXmlNode& root, const EtXmlNode* font) {
    for (const auto& block : root.children) {
        if (block->name != "Resources") continue;
        for (const auto& r : block->children) {
            if (r->name != "Font") continue;
            if (r.get() == font) setRaw(r.get(), "default", "true");
            else eraseRaw(r.get(), "default");
        }
    }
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
    { "TextField", 200, 40, { { "placeholder", "Text" }, { nullptr, nullptr } } },
    { "Gauge", 140, 140, { { "value", "50" }, { nullptr, nullptr } } },
    { "ListView", 240, 208, { { "items", "Item 1|Item 2|Item 3|Item 4|Item 5|Item 6|Item 7|Item 8" },
                              { "selected", "0" }, { nullptr, nullptr } } },
    { "Surface", 240, 144, { { "placeholder", "Surface" }, { "bg", "#15161A" }, { nullptr, nullptr } } },
    { "Dialog", 320, 200, { { "title", "Dialog" }, { "bg", "#303440" }, { "radius", "8" } } },
};

const Defaults* defaultsFor(const EtClass* k) noexcept {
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
    doc.reset(new EtXmlNode());
    doc->name = "Screen";
    doc->line = 1;
    doc->attrs.push_back({ "id", "mainScreen", 0 });
    doc->attrs.push_back({ "w", std::to_string(w), 0 });
    doc->attrs.push_back({ "h", std::to_string(h), 0 });
    doc->attrs.push_back({ "bg", "#1E1F24", 0 });
    path.clear();
    originalXml.clear();
    undoStack.clear();
    redoStack.clear();
    savedXml = toXml();
}

bool UiEditor::load(const std::string& file, std::string& err) {
    std::string raw;
    if (!readDesignFile(file, raw)) {
        err = "cannot read " + file;
        return false;
    }
    EtXmlError xerr;
    std::unique_ptr<EtXmlNode> x = EtXml::parse(raw, xerr);
    if (!x) {
        err = file + ":" + std::to_string(xerr.line) + ": " + xerr.message;
        return false;
    }
    EtModel m;
    if (!EtModel::parseString(raw, etDirName(file), m)) {
        err = m.report();
        return false;
    }
    doc = std::move(x);
    path = file;
    originalXml = std::move(raw);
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
    if (!originalXml.empty() && sameWorkFile(path, target)) {
        std::string disk;
        if (!readDesignFile(target, disk) || disk != originalXml) {
            err = "파일이 외부에서 변경되었습니다. 다른 이름으로 저장하세요.";
            return false;
        }
    }
    const std::string xml = toXml();
    if (!etWriteTextFile(target, xml, err)) return false;
    path = target;
    savedXml = originalXml = xml;
    return true;
}

std::string UiEditor::toXml() const {
    std::string out = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    EtXml::write(*doc, out);
    return out;
}

std::string UiEditor::baseDir() const {
    return etDirName(path);
}

// structure
//
EtXmlNode* UiEditor::node(const UiPath& p) noexcept {
    return findWidget(root(), p);
}

const EtXmlNode* UiEditor::node(const UiPath& p) const noexcept {
    return findWidget(root(), p);
}

std::vector<const EtXmlNode*> UiEditor::children(const EtXmlNode* n) const {
    std::vector<const EtXmlNode*> out;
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

const EtClass* UiEditor::classOf(const EtXmlNode* n) {
    return (n != nullptr) ? EtRegistry::find(n->name.c_str()) : nullptr;
}

std::string UiEditor::attr(const EtXmlNode* n, const std::string& name) {
    const EtXmlAttr* a = (n != nullptr) ? n->findAttr(name.c_str()) : nullptr;
    return (a != nullptr) ? a->value : std::string();
}

bool UiEditor::hasAttr(const EtXmlNode* n, const std::string& name) noexcept {
    return n != nullptr && n->findAttr(name.c_str()) != nullptr;
}

int32 UiEditor::intAttr(const EtXmlNode* n, const char* name, int32 def) noexcept {
    const EtXmlAttr* a = (n != nullptr) ? n->findAttr(name) : nullptr;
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

std::vector<UiResource> UiEditor::resources() const {
    std::vector<UiResource> out;
    for (const auto& c : doc->children) {
        if (c->name != "Resources") continue;
        for (const auto& r : c->children) {
            if (r->name != "Font" && r->name != "Image") continue;
            const bool font = r->name == "Font";
            out.push_back({ font, attr(r.get(), "id"), attr(r.get(), "file"),
                            font && attr(r.get(), "default") == "true" });
        }
    }
    // Later declarations override earlier ones. Keep the earlier fonts selectable
    // as the default even if their XML attributes are still set.
    bool defaultSeen = false;
    for (auto r = out.rbegin(); r != out.rend(); ++r) {
        if (r->isDefault) {
            r->isDefault = !defaultSeen;
            defaultSeen = true;
        }
    }
    return out;
}

bool UiEditor::addResource(bool font, const std::string& id, const std::string& file, bool isDefault,
                           std::string& err) {
    if (!etIsIdentifier(id) || file.empty()) {
        err = "resource id must be a C++ identifier and file must not be empty";
        return false;
    }
    const std::vector<std::string> ids = resourceIds(font);
    if (std::find(ids.begin(), ids.end(), id) != ids.end()) {
        err = "resource id '" + id + "' already exists";
        return false;
    }
    const std::string before = toXml();
    EtXmlNode* resourcesNode = nullptr;
    for (const auto& c : doc->children) {
        if (c->name == "Resources") {
            resourcesNode = c.get();
            break;
        }
    }
    if (resourcesNode == nullptr) {
        std::unique_ptr<EtXmlNode> created(new EtXmlNode());
        created->name = "Resources";
        created->line = 0;
        resourcesNode = created.get();
        doc->children.insert(doc->children.begin(), std::move(created));
    }
    std::unique_ptr<EtXmlNode> resource(new EtXmlNode());
    resource->name = font ? "Font" : "Image";
    resource->attrs.push_back({ "id", id, 0 });
    resource->attrs.push_back({ "file", file, 0 });
    EtXmlNode* added = resource.get();
    resourcesNode->children.push_back(std::move(resource));
    if (font && isDefault) setDefaultFontNode(*doc, added);
    return commitOrRevert(before, err);
}

bool UiEditor::setDefaultFont(const std::string& id, std::string& err) {
    const EtXmlNode* font = nullptr;
    bool hasResources = false;
    for (const auto& block : doc->children) {
        if (block->name != "Resources") continue;
        hasResources = true;
        const auto found = std::find_if(block->children.begin(), block->children.end(),
                                        [&id](const std::unique_ptr<EtXmlNode>& r) {
                                            return r->name == "Font" && UiEditor::attr(r.get(), "id") == id;
                                        });
        if (found != block->children.end()) {
            font = found->get();
            break;
        }
    }
    if (font == nullptr) {
        err = hasResources ? "font '" + id + "' not found" : "no font resources are registered";
        return false;
    }
    const std::string before = toXml();
    setDefaultFontNode(*doc, font);
    if (toXml() == before) return true;
    return commitOrRevert(before, err);
}

bool UiEditor::removeResource(bool font, const std::string& id, std::string& err) {
    const std::string type = font ? "Font" : "Image";
    bool referenced = false;
    walk([&](const UiPath&, const EtXmlNode* n, int) {
        const EtClass* k = classOf(n);
        if (k == nullptr) return;
        std::vector<const EtProp*> props;
        k->collectProps(props);
        for (const EtProp* p : props) {
            const bool matchingType = font ? p->type == EtType::Font : p->type == EtType::Image;
            if (matchingType && attr(n, p->name) == id) {
                referenced = true;
                return;
            }
        }
    });
    if (referenced) {
        err = "resource '" + id + "' is still referenced by a widget";
        return false;
    }
    const std::string before = toXml();
    for (auto it = doc->children.begin(); it != doc->children.end(); ++it) {
        if ((*it)->name != "Resources") continue;
        EtXmlNode* resourcesNode = it->get();
        auto found = std::find_if(resourcesNode->children.begin(), resourcesNode->children.end(),
                                  [&type, &id](const std::unique_ptr<EtXmlNode>& r) {
                                      return r->name == type && UiEditor::attr(r.get(), "id") == id;
                                  });
        if (found == resourcesNode->children.end()) continue;
        resourcesNode->children.erase(found);
        if (resourcesNode->children.empty()) doc->children.erase(it);
        return commitOrRevert(before, err);
    }
    err = "resource '" + id + "' not found";
    return false;
}

void UiEditor::walk(const std::function<void(const UiPath&, const EtXmlNode*, int)>& fn) const {
    std::function<void(const EtXmlNode*, UiPath&, int)> rec = [&](const EtXmlNode* n, UiPath& p, int depth) {
        fn(p, n, depth);
        const auto ch = children(n);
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
    EtXmlError xerr;
    std::unique_ptr<EtXmlNode> x = EtXml::parse(xml, xerr);
    if (!x) {
        return false;
    }
    doc = std::move(x);
    return true;
}

// After a structural change: keep it only if the document still parses without errors.
bool UiEditor::commitOrRevert(const std::string& before, std::string& err) {
    EtModel m;
    if (model(m)) {
        undoStack.push_back(before);
        if (undoStack.size() > kUndoLimit) {
            undoStack.erase(undoStack.begin());
        }
        redoStack.clear();
        return true;
    }
    for (const EtDiag& d : m.diags) {
        if (d.level == EtDiag::Error) {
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

void UiEditor::sortAttrs(EtXmlNode* n) const {
    const EtClass* k = classOf(n);
    std::vector<const EtProp*> props;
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
                const bool common = EtWidget::klass.findProp(props[i]->name) != nullptr;
                return (common ? 100 : 10) + static_cast<int>(i);
            }
        }
        EtEvent ev;
        if (etEventFromAttr(name.c_str(), ev)) {
            return 300 + static_cast<int>(ev);
        }
        return 400;
    };
    std::stable_sort(n->attrs.begin(), n->attrs.end(),
                     [&rank](const EtXmlAttr& a, const EtXmlAttr& b) { return rank(a.name) < rank(b.name); });
}

void UiEditor::collectIds(const EtXmlNode* n, std::vector<std::string>& out) const {
    const EtXmlAttr* a = n->findAttr("id");
    if (a != nullptr && !a->value.empty()) {
        out.push_back(a->value);
    }
    for (const EtXmlNode* c : children(n)) {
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

bool UiEditor::canPlace(const EtClass* k) noexcept {
    return k != nullptr && k->create != nullptr && k != &EtScreen::klass;
}

void UiEditor::defaultSize(const EtClass* k, int32& w, int32& h) noexcept {
    const Defaults* d = defaultsFor(k);
    w = (d != nullptr) ? d->w : 120;
    h = (d != nullptr) ? d->h : 40;
}

bool UiEditor::addWidget(const UiPath& parent, const EtClass* k, int32 x, int32 y, int32 w, int32 h,
                         UiPath& out, std::string& err) {
    EtXmlNode* pn = node(parent);
    const EtClass* pk = classOf(pn);
    if (pn == nullptr || pk == nullptr || !pk->container) {
        err = "the parent cannot contain widgets";
        return false;
    }
    if (!canPlace(k)) {
        err = "this class cannot be placed";
        return false;
    }
    const std::string before = toXml();
    std::string base(k->tag);
    base[0] = static_cast<char>(tolower(static_cast<unsigned char>(base[0])));
    std::unique_ptr<EtXmlNode> n(new EtXmlNode());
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
    EtXmlNode* n = node(p);
    const EtClass* k = classOf(n);
    if (n == nullptr || k == nullptr) {
        err = "no such widget";
        return false;
    }
    if (attr(n, name) == value && (hasAttr(n, name) || value.empty())) {
        return true; // no change
    }
    EtEvent ev;
    if (etEventFromAttr(name.c_str(), ev)) {
        if (!k->hasEvent(ev)) {
            err = std::string(k->tag) + " has no event " + name;
            return false;
        }
        if (!value.empty() && !etIsIdentifier(value)) {
            err = "handler '" + value + "' must be a C++ identifier";
            return false;
        }
    } else {
        const EtProp* prop = k->findProp(name.c_str());
        if (prop == nullptr) {
            err = std::string(k->tag) + " has no property '" + name + "'";
            return false;
        }
        if (p.empty() && value.empty() && (name == "w" || name == "h")) {
            err = "the screen needs a size";
            return false;
        }
        if (!value.empty()) {
            EtValue v;
            if (!etParseValue(*prop, value, v, err)) {
                err = name + ": " + err;
                return false;
            }
            if (name == "id") {
                if (!etIsIdentifier(value)) {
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

bool UiEditor::setAttrs(const std::vector<UiPath>& paths, const std::string& name, const std::string& value,
                        std::string& err) {
    if (paths.empty()) {
        return true;
    }
    const std::string before = toXml();
    std::set<UiPath> unique;
    for (const UiPath& p : paths) {
        if (!unique.insert(p).second) {
            continue;
        }
        EtXmlNode* n = node(p);
        const EtClass* k = classOf(n);
        if (n == nullptr || k == nullptr) {
            err = "no such widget";
            return false;
        }
        EtEvent ev;
        if (etEventFromAttr(name.c_str(), ev)) {
            if (!k->hasEvent(ev)) {
                err = std::string(k->tag) + " has no event " + name;
                return false;
            }
            if (!value.empty() && !etIsIdentifier(value)) {
                err = "handler '" + value + "' must be a C++ identifier";
                return false;
            }
        } else {
            const EtProp* prop = k->findProp(name.c_str());
            if (prop == nullptr) {
                err = std::string(k->tag) + " has no property '" + name + "'";
                return false;
            }
            if (p.empty() && value.empty() && (name == "w" || name == "h")) {
                err = "the screen needs a size";
                return false;
            }
            if (!value.empty()) {
                EtValue parsed;
                if (!etParseValue(*prop, value, parsed, err)) {
                    err = name + ": " + err;
                    return false;
                }
            }
        }
    }
    for (const UiPath& p : unique) {
        EtXmlNode* n = node(p);
        if (value.empty()) {
            eraseRaw(n, name);
        } else {
            setRaw(n, name, value);
            sortAttrs(n);
        }
    }
    if (toXml() == before) {
        return true;
    }
    return commitOrRevert(before, err);
}

bool UiEditor::setFlag(const std::vector<UiPath>& paths, const std::string& name, const std::string& flag,
                       bool enabled, std::string& err) {
    std::set<UiPath> unique;
    std::vector<std::pair<EtXmlNode*, std::string>> changes;
    for (const UiPath& path : paths) {
        if (!unique.insert(path).second) continue;
        EtXmlNode* n = node(path);
        const EtClass* klass = classOf(n);
        const EtProp* prop = (klass != nullptr) ? klass->findProp(name.c_str()) : nullptr;
        if (prop == nullptr || prop->type != EtType::Flags || prop->enumNames == nullptr) {
            err = "widget has no flags property '" + name + "'";
            return false;
        }
        uint32 bit = 0U;
        for (size_t i = 0; i < 32U && prop->enumNames[i] != nullptr; ++i) {
            if (flag == prop->enumNames[i]) {
                bit = 1U << i;
                break;
            }
        }
        if (bit == 0U) {
            err = "unknown flag '" + flag + "' for " + name;
            return false;
        }
        const std::string value = hasAttr(n, name) ? attr(n, name) : (prop->defval != nullptr ? prop->defval : "");
        EtValue parsed;
        if (!etParseValue(*prop, value, parsed, err)) return false;
        const uint32 bits = static_cast<uint32>(parsed.i);
        const uint32 next = enabled ? (bits | bit) : (bits & ~bit);
        if (next != bits) changes.emplace_back(n, etFormatValue(*prop, EtValue::ofInt(next)));
    }
    if (changes.empty()) return true;
    const std::string before = toXml();
    for (const auto& change : changes) {
        setRaw(change.first, name, change.second);
        sortAttrs(change.first);
    }
    return commitOrRevert(before, err);
}

bool UiEditor::setGeometry(const UiPath& p, int32 x, int32 y, int32 w, int32 h, std::string& err) {
    EtXmlNode* n = node(p);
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

bool UiEditor::setGeometries(const std::vector<UiGeometry>& geometries, std::string& err) {
    if (geometries.empty()) {
        return true;
    }
    const std::string before = toXml();
    std::set<UiPath> unique;
    for (const UiGeometry& g : geometries) {
        if (!unique.insert(g.path).second) {
            err = "a widget appears more than once in the geometry update";
            return false;
        }
        const int32 minSize = g.path.empty() ? 1 : 0;
        if (node(g.path) == nullptr || g.w < minSize || g.h < minSize) {
            err = "invalid widget geometry";
            return false;
        }
    }
    for (const UiGeometry& g : geometries) {
        EtXmlNode* n = node(g.path);
        if (!g.path.empty()) {
            setRaw(n, "x", std::to_string(std::max(-32768, std::min(32767, g.x))));
            setRaw(n, "y", std::to_string(std::max(-32768, std::min(32767, g.y))));
        }
        setRaw(n, "w", std::to_string(std::min(32767, g.w)));
        setRaw(n, "h", std::to_string(std::min(32767, g.h)));
        sortAttrs(n);
    }
    if (toXml() == before) {
        return true;
    }
    return commitOrRevert(before, err);
}

bool UiEditor::remove(const UiPath& p, std::string& err) {
    if (p.empty()) {
        err = "the screen cannot be deleted";
        return false;
    }
    UiPath pp(p.begin(), p.end() - 1);
    EtXmlNode* parent = node(pp);
    EtXmlNode* n = node(p);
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

bool UiEditor::removeMany(const std::vector<UiPath>& paths, std::string& err) {
    if (paths.empty()) {
        return true;
    }
    UiPath parentPath;
    bool first = true;
    std::set<UiPath> unique;
    std::vector<UiPath> ordered;
    for (const UiPath& p : paths) {
        if (p.empty()) {
            err = "the screen cannot be deleted";
            return false;
        }
        UiPath pp(p.begin(), p.end() - 1);
        if (first) {
            parentPath = pp;
            first = false;
        } else if (pp != parentPath) {
            err = "multi-delete requires siblings";
            return false;
        }
        if (node(p) == nullptr) {
            err = "no such widget";
            return false;
        }
        if (unique.insert(p).second) {
            ordered.push_back(p);
        }
    }
    std::sort(ordered.begin(), ordered.end(), std::greater<UiPath>());
    EtXmlNode* parent = node(parentPath);
    if (parent == nullptr) {
        err = "no such parent";
        return false;
    }
    const std::string before = toXml();
    for (const UiPath& p : ordered) {
        EtXmlNode* target = node(p);
        auto it = std::find_if(parent->children.begin(), parent->children.end(),
                               [target](const std::unique_ptr<EtXmlNode>& c) { return c.get() == target; });
        if (it != parent->children.end()) {
            parent->children.erase(it);
        }
    }
    return commitOrRevert(before, err);
}

bool UiEditor::moveMany(const std::vector<UiPath>& paths, const UiPath& newParentPath,
                        const std::vector<UiGeometry>& geometries, std::vector<UiPath>& out, std::string& err) {
    out.clear();
    if (paths.empty() || paths.size() != geometries.size()) {
        err = "invalid move selection";
        return false;
    }
    std::vector<UiPath> originals = paths;
    std::sort(originals.begin(), originals.end());
    if (std::adjacent_find(originals.begin(), originals.end()) != originals.end()) {
        err = "a widget appears more than once in the move selection";
        return false;
    }
    UiPath sourceParentPath;
    bool first = true;
    std::vector<EtXmlNode*> sourceNodes;
    std::vector<UiGeometry> orderedGeometries;
    for (const UiPath& p : originals) {
        if (p.empty()) {
            err = "the screen cannot be moved";
            return false;
        }
        UiPath pp(p.begin(), p.end() - 1);
        if (first) {
            sourceParentPath = pp;
            first = false;
        } else if (pp != sourceParentPath) {
            err = "multi-move requires siblings";
            return false;
        }
        EtXmlNode* n = node(p);
        if (n == nullptr) {
            err = "no such widget";
            return false;
        }
        sourceNodes.push_back(n);
        const auto gi = std::find_if(geometries.begin(), geometries.end(),
                                     [&p](const UiGeometry& g) { return g.path == p; });
        if (gi == geometries.end()) {
            err = "move geometry does not match the selected widgets";
            return false;
        }
        orderedGeometries.push_back(*gi);
        if (newParentPath.size() >= p.size() && std::equal(p.begin(), p.end(), newParentPath.begin())) {
            err = "a widget cannot be moved into itself or its descendants";
            return false;
        }
    }
    EtXmlNode* sourceParent = node(sourceParentPath);
    EtXmlNode* destination = node(newParentPath);
    const EtClass* destinationClass = classOf(destination);
    if (sourceParent == nullptr || destination == nullptr || destinationClass == nullptr || !destinationClass->container) {
        err = "the destination cannot contain widgets";
        return false;
    }
    if (sourceParent == destination) {
        if (!setGeometries(geometries, err)) return false;
        out = paths;
        return true;
    }
    for (const UiGeometry& g : geometries) {
        if (g.w < 0 || g.h < 0) {
            err = "invalid widget geometry";
            return false;
        }
    }

    UiPath destinationPath = newParentPath;
    // Only the destination's index directly under the source parent can shift.
    const size_t depth = sourceParentPath.size();
    if (destinationPath.size() > depth &&
        std::equal(sourceParentPath.begin(), sourceParentPath.end(), destinationPath.begin())) {
        const int originalIndex = destinationPath[depth];
        for (const UiPath& p : originals) {
            if (p.back() < originalIndex) --destinationPath[depth];
        }
    }

    const std::string before = toXml();
    std::vector<std::unique_ptr<EtXmlNode>> moved;
    moved.reserve(sourceNodes.size());
    for (EtXmlNode* source : sourceNodes) {
        auto it = std::find_if(sourceParent->children.begin(), sourceParent->children.end(),
                               [source](const std::unique_ptr<EtXmlNode>& c) { return c.get() == source; });
        if (it == sourceParent->children.end()) {
            err = "source widget disappeared during move";
            (void)restore(before);
            return false;
        }
        moved.push_back(std::move(*it));
        sourceParent->children.erase(it);
    }
    for (size_t i = 0; i < moved.size(); ++i) {
        const UiGeometry& g = orderedGeometries[i];
        EtXmlNode* n = moved[i].get();
        setRaw(n, "x", std::to_string(std::max(-32768, std::min(32767, g.x))));
        setRaw(n, "y", std::to_string(std::max(-32768, std::min(32767, g.y))));
        setRaw(n, "w", std::to_string(std::min(32767, g.w)));
        setRaw(n, "h", std::to_string(std::min(32767, g.h)));
        sortAttrs(n);
    }
    int childIndex = static_cast<int>(children(destination).size());
    for (std::unique_ptr<EtXmlNode>& n : moved) {
        destination->children.push_back(std::move(n));
        UiPath newPath = destinationPath;
        newPath.push_back(childIndex++);
        out.push_back(newPath);
    }
    if (!commitOrRevert(before, err)) {
        out.clear();
        return false;
    }
    return true;
}

bool UiEditor::duplicate(const UiPath& p, UiPath& out, std::string& err) {
    std::vector<UiPath> copies;
    if (!duplicateMany({ p }, copies, err) || copies.empty()) {
        return false;
    }
    out = copies.front();
    return true;
}

bool UiEditor::duplicateMany(const std::vector<UiPath>& paths, std::vector<UiPath>& out, std::string& err) {
    out.clear();
    if (paths.empty()) {
        return true;
    }
    UiPath parentPath;
    bool first = true;
    std::vector<UiPath> originals = paths;
    std::sort(originals.begin(), originals.end());
    originals.erase(std::unique(originals.begin(), originals.end()), originals.end());
    std::vector<EtXmlNode*> sources;
    for (const UiPath& p : originals) {
        if (p.empty()) {
            err = "the screen cannot be duplicated";
            return false;
        }
        UiPath pp(p.begin(), p.end() - 1);
        if (first) {
            parentPath = pp;
            first = false;
        } else if (pp != parentPath) {
            err = "multi-duplicate requires siblings";
            return false;
        }
        EtXmlNode* source = node(p);
        if (source == nullptr) {
            err = "no such widget";
            return false;
        }
        sources.push_back(source);
    }
    EtXmlNode* parent = node(parentPath);
    if (parent == nullptr) {
        err = "no such parent";
        return false;
    }

    const std::string before = toXml();
    size_t insertedCount = 0U;
    for (size_t sourceIndex = 0; sourceIndex < originals.size(); ++sourceIndex) {
        const UiPath& p = originals[sourceIndex];
        const int originalIndex = p.back();
        const int insertionIndex = originalIndex + static_cast<int>(insertedCount) + 1;
        EtXmlNode* source = sources[sourceIndex];
        std::unique_ptr<EtXmlNode> copy = cloneNode(*source);
        setRaw(copy.get(), "x", std::to_string(intAttr(source, "x") + 16));
        setRaw(copy.get(), "y", std::to_string(intAttr(source, "y") + 16));

        std::vector<EtXmlNode*> renames;
        std::function<void(EtXmlNode*)> collect = [&](EtXmlNode* c) {
            if (hasAttr(c, "id")) {
                renames.push_back(c);
            }
            for (const auto& ch : c->children) {
                if (isWidgetNode(ch.get())) {
                    collect(ch.get());
                }
            }
        };
        collect(copy.get());
        for (EtXmlNode* c : renames) {
            eraseRaw(c, "id");
        }
        const size_t rawIndex = [&]() {
            size_t widgetIndex = 0U;
            for (size_t i = 0; i < parent->children.size(); ++i) {
                if (isWidgetNode(parent->children[i].get())) {
                    if (widgetIndex == static_cast<size_t>(insertionIndex)) {
                        return i;
                    }
                    ++widgetIndex;
                }
            }
            return parent->children.size();
        }();
        EtXmlNode* inserted = copy.get();
        parent->children.insert(parent->children.begin() + static_cast<long>(rawIndex), std::move(copy));
        for (EtXmlNode* c : renames) {
            std::string base = stripDigits(c->name);
            base[0] = static_cast<char>(tolower(static_cast<unsigned char>(base[0])));
            setRaw(c, "id", uniqueId(base));
            sortAttrs(c);
        }
        sortAttrs(inserted);
        UiPath copyPath = parentPath;
        copyPath.push_back(insertionIndex);
        out.push_back(copyPath);
        ++insertedCount;
    }
    if (!commitOrRevert(before, err)) {
        out.clear();
        return false;
    }
    return true;
}

bool UiEditor::reorder(const UiPath& p, int delta, UiPath& out) {
    if (p.empty() || delta == 0) {
        return false;
    }
    UiPath pp(p.begin(), p.end() - 1);
    EtXmlNode* parent = node(pp);
    const auto sib = children(parent);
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
bool UiEditor::model(EtModel& out) const {
    const bool ok = EtModel::parseString(toXml(), baseDir(), out);
    out.path = path.empty() ? std::string("untitled.xml") : path;
    return ok;
}

std::string UiEditor::suggestHandler(const UiPath& p, EtEvent ev) const {
    const EtXmlNode* n = node(p);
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
    walk([&out](const UiPath&, const EtXmlNode* n, int) {
        for (int e = 0; e < static_cast<int>(EtEvent::Max); ++e) {
            const std::string h = attr(n, etEventAttr(static_cast<EtEvent>(e)));
            if (!h.empty() && std::find(out.begin(), out.end(), h) == out.end()) {
                out.push_back(h);
            }
        }
    });
    return out;
}

// code
//
bool UiEditor::generate(const EtCodegenOptions& opt, EtCodegenResult& res, std::string& err) const {
    if (path.empty()) {
        err = "save the document first";
        return false;
    }
    EtModel m;
    if (!model(m)) {
        err = m.report();
        return false;
    }
    return generateScreen(m, opt, res, err);
}
