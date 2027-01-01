/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exdoc_p.h"
#include "exbasic_p.h"
#include "explat.h"

#include <cstring>
#include <set>

// ExModelNode
//
const ExValue* ExModelNode::findProp(const char* name) const noexcept {
    for (const auto& p : props) {
        if (strcmp(p.first->name, name) == 0) {
            return &p.second;
        }
    }
    return nullptr;
}

int32 ExModelNode::intProp(const char* name, int32 def) const noexcept {
    const ExValue* v = findProp(name);
    return (v != nullptr) ? static_cast<int32>(v->i) : def;
}

// ExModel
//
bool ExModel::ok() const noexcept {
    return root && (count(ExDiag::Error) == 0U);
}

size_t ExModel::count(ExDiag::Level level) const noexcept {
    size_t n = 0U;
    for (const ExDiag& d : diags) {
        if (d.level == level) {
            ++n;
        }
    }
    return n;
}

static std::string formatDiags(const std::string& file, const std::vector<ExDiag>& diags) {
    std::string out;
    for (const ExDiag& d : diags) {
        out += (file.empty() ? std::string("<string>") : file) + ":" + std::to_string(d.line) + ": " +
               ((d.level == ExDiag::Error) ? "error: " : "warning: ") + d.message + "\n";
    }
    return out;
}

std::string ExModel::report() const {
    return formatDiags(path, diags);
}

std::string ExModel::resolve(const std::string& baseDir, const std::string& file) {
    if (file.empty()) {
        return file;
    }
    return ExPath::join(baseDir, file);
}

namespace {

class ModelReader {
public:
    explicit ModelReader(ExModel& m) : model(m) {}

    void error(int line, const std::string& msg) { model.diags.push_back({ ExDiag::Error, line, msg }); }
    void warn(int line, const std::string& msg) { model.diags.push_back({ ExDiag::Warning, line, msg }); }

    void read(const ExXmlNode& xroot) {
        const ExClass* klass = ExRegistry::find(xroot.name.c_str());
        if (klass != &ExScreen::klass) {
            error(xroot.line, "the root element must be <Screen>, not <" + xroot.name + ">");
            return;
        }
        // resources first, so property checks can see every resource id
        for (const auto& c : xroot.children) {
            if (c->name == "Resources") {
                readResources(*c);
            }
        }
        model.root = readWidget(xroot, klass, nullptr);
        if (!model.root) {
            return;
        }
        assignAutoIds(*model.root);
        checkResourceRefs(*model.root);
        if (model.root->intProp("w", 0) <= 0 || model.root->intProp("h", 0) <= 0) {
            error(model.root->line, "<Screen> needs a positive w and h");
        }
    }

private:
    void readResources(const ExXmlNode& node) {
        for (const ExXmlAttr& a : node.attrs) {
            warn(a.line, "<Resources> has no attribute '" + a.name + "'");
        }
        for (const auto& c : node.children) {
            ExResDecl decl;
            decl.line = c->line;
            decl.isDefault = false;
            if (c->name == "Font") {
                decl.kind = ExResDecl::Font;
            } else if (c->name == "Image") {
                decl.kind = ExResDecl::Image;
            } else {
                error(c->line, "<Resources> may only contain <Font> and <Image>, not <" + c->name + ">");
                continue;
            }
            for (const ExXmlAttr& a : c->attrs) {
                if (a.name == "id") {
                    decl.id = a.value;
                } else if (a.name == "file") {
                    decl.file = a.value;
                } else if (a.name == "default" && decl.kind == ExResDecl::Font) {
                    if (a.value != "true" && a.value != "false") {
                        error(a.line, "default must be true or false");
                    }
                    decl.isDefault = (a.value == "true");
                } else {
                    warn(a.line, "<" + c->name + "> has no attribute '" + a.name + "'");
                }
            }
            if (decl.id.empty() || decl.file.empty()) {
                error(c->line, "<" + c->name + "> needs both id and file");
                continue;
            }
            std::set<std::string>& ids = (decl.kind == ExResDecl::Font) ? fontIds : imageIds;
            if (!ids.insert(decl.id).second) {
                error(c->line, "duplicate " + c->name + " id '" + decl.id + "'");
                continue;
            }
            const std::string full = ExModel::resolve(model.baseDir, decl.file);
            if (!exFileExists(full)) {
                warn(c->line, "file not found: " + full);
            }
            model.resources.push_back(decl);
        }
    }

    std::unique_ptr<ExModelNode> readWidget(const ExXmlNode& x, const ExClass* klass,
                                              const ExModelNode* parent) {
        std::unique_ptr<ExModelNode> node(new ExModelNode());
        node->klass = klass;
        node->line = x.line;
        for (const ExXmlAttr& a : x.attrs) {
            ExEvent ev;
            if (exEventFromAttr(a.name.c_str(), ev)) {
                if (!klass->hasEvent(ev)) {
                    error(a.line, std::string("<") + klass->tag + "> has no event " + a.name);
                } else if (!exIsIdentifier(a.value)) {
                    error(a.line, a.name + " handler '" + a.value + "' must be a C++ identifier");
                } else {
                    node->events.emplace_back(ev, a.value);
                }
                continue;
            }
            const ExProp* prop = klass->findProp(a.name.c_str());
            if (prop == nullptr) {
                error(a.line, std::string("<") + klass->tag + "> has no property '" + a.name + "'");
                continue;
            }
            ExValue v;
            std::string err;
            if (!exParseValue(*prop, a.value, v, err)) {
                error(a.line, a.name + ": " + err);
                continue;
            }
            if (strcmp(prop->name, "id") == 0) {
                if (!exIsIdentifier(v.s)) {
                    error(a.line, "id '" + v.s + "' must be a C++ identifier");
                } else if (!ids.insert(v.s).second) {
                    error(a.line, "duplicate id '" + v.s + "'");
                } else {
                    node->id = v.s;
                }
                continue;
            }
            // Setting checked may clear a sibling. Both runtime and generated code
            // must assign the radio group first, regardless of XML attribute order.
            if (klass == &ExRadioButton::klass && a.name == "group") {
                node->props.emplace(node->props.begin(), prop, v);
            } else {
                node->props.emplace_back(prop, v);
            }
        }
        if (!x.text.empty()) {
            warn(x.line, std::string("text content of <") + klass->tag + "> is ignored; use the text attribute");
        }
        checkBounds(*node, parent);
        for (const auto& c : x.children) {
            if (c->name == "Resources") {
                if (klass != &ExScreen::klass) {
                    error(c->line, "<Resources> is only allowed directly under <Screen>");
                }
                continue;
            }
            const ExClass* ck = ExRegistry::find(c->name.c_str());
            if (ck == nullptr || ck->create == nullptr) {
                std::string known;
                for (const ExClass* k : ExRegistry::all()) {
                    if (k->create != nullptr && k != &ExScreen::klass) {
                        known += (known.empty() ? "" : ", ") + std::string(k->tag);
                    }
                }
                error(c->line, "unknown element <" + c->name + "> (known: " + known + ")");
                continue;
            }
            if (ck == &ExScreen::klass) {
                error(c->line, "<Screen> can only be the root element");
                continue;
            }
            if (!klass->container) {
                error(c->line, std::string("<") + klass->tag + "> cannot contain child widgets");
                continue;
            }
            std::unique_ptr<ExModelNode> child = readWidget(*c, ck, node.get());
            if (child) {
                node->children.push_back(std::move(child));
            }
        }
        return node;
    }

    void checkBounds(const ExModelNode& n, const ExModelNode* parent) {
        if (parent == nullptr) {
            return;
        }
        const int32 x = n.intProp("x", 0), y = n.intProp("y", 0);
        const int32 w = n.intProp("w", 0), h = n.intProp("h", 0);
        const int32 pw = parent->intProp("w", 0), ph = parent->intProp("h", 0);
        const std::string what = std::string("<") + n.klass->tag + (n.id.empty() ? "" : " id=" + n.id) + ">";
        if (w <= 0 || h <= 0) {
            warn(n.line, what + " has zero size and will not be visible");
        } else if (pw > 0 && ph > 0 && (x < 0 || y < 0 || x + w > pw || y + h > ph)) {
            warn(n.line, what + " extends outside its parent (" + std::to_string(pw) + "x" +
                 std::to_string(ph) + ") and will be clipped");
        }
    }

    void assignAutoIds(ExModelNode& n) {
        if (n.id.empty()) {
            std::string base(n.klass->tag);
            base[0] = static_cast<char>(tolower(static_cast<unsigned char>(base[0])));
            std::string cand;
            do {
                cand = base + std::to_string(++autoSeq[base]);
            } while (ids.count(cand) != 0U);
            ids.insert(cand);
            n.id = cand;
            n.autoId = true;
        }
        for (auto& c : n.children) {
            assignAutoIds(*c);
        }
    }

    void checkResourceRefs(const ExModelNode& n) {
        for (const auto& p : n.props) {
            if (p.first->type == ExType::Font && !p.second.s.empty() && fontIds.count(p.second.s) == 0U) {
                warn(n.line, "font '" + p.second.s + "' is not declared in <Resources>");
            }
            if (p.first->type == ExType::Image && !p.second.s.empty() && imageIds.count(p.second.s) == 0U) {
                warn(n.line, "image '" + p.second.s + "' is not declared in <Resources>");
            }
        }
        for (const auto& c : n.children) {
            checkResourceRefs(*c);
        }
    }

    ExModel& model;
    std::set<std::string> ids;
    std::set<std::string> fontIds;
    std::set<std::string> imageIds;
    std::map<std::string, int> autoSeq;
};

} // namespace

bool ExModel::parseString(const std::string& xml, const std::string& baseDir, ExModel& out) {
    out.baseDir = baseDir;
    out.resources.clear();
    out.root.reset();
    out.diags.clear();
    ExXmlError xerr;
    std::unique_ptr<ExXmlNode> xroot = ExXml::parse(xml, xerr);
    if (!xroot) {
        out.diags.push_back({ ExDiag::Error, xerr.line, xerr.message });
        return false;
    }
    ModelReader reader(out);
    reader.read(*xroot);
    return out.ok();
}

bool ExModel::parseFile(const std::string& path, ExModel& out) {
    out.path = path;
    out.baseDir = ExPath::dirName(path);
    out.resources.clear();
    out.root.reset();
    out.diags.clear();
    ExXmlError xerr;
    std::unique_ptr<ExXmlNode> xroot = ExXml::parseFile(path, xerr);
    if (!xroot) {
        out.diags.push_back({ ExDiag::Error, xerr.line, xerr.message });
        return false;
    }
    ModelReader reader(out);
    reader.read(*xroot);
    return out.ok();
}

// ExDoc
//
bool ExDoc::load(const std::string& file, ExWidget* parent) {
    ExModel model;
    (void)ExModel::parseFile(file, model);
    return buildWithResources(model, parent, false, true);
}

bool ExDoc::build(const ExModel& model, ExWidget* parent) {
    return buildWithResources(model, parent, false, false);
}

bool ExDoc::buildIsolated(const ExModel& model, ExWidget* parent) {
    return buildWithResources(model, parent, true, false);
}

bool ExDoc::buildWithResources(const ExModel& model, ExWidget* parent, bool isolated, bool includeWarnings) {
    if (closing) return false;
    revision.invalidate();
    path = model.path;
    diags.clear();
    const bool valid = model.ok();
    if (!valid || includeWarnings) diags = model.diags;
    if (!valid) return false;
    if (model.root->klass != &ExScreen::klass) {
        diags.push_back({ ExDiag::Error, model.root->line, "expected a Screen root" });
        return false;
    }
    if (!parent || parent->getFlags(Ex_Destroyed) || (isolated && !parent->getWindow())) {
        diags.push_back({ ExDiag::Error, 0, isolated ? "expected a parent in a live window"
                                                    : "expected a live parent widget" });
        return false;
    }
    const auto* old = screen();
    for (auto* p = parent; p; p = p->getParent()) {
        if (p == old) {
            diags.push_back({ ExDiag::Error, 0, "parent belongs to the screen being replaced" });
            return false;
        }
    }

    // The candidate owns the partial tree on all failure paths. Keep the
    // existing screen and the shared registry intact until every child exists.
    const auto current = revision.weak();
    const auto parentLife = parent->lifetime();
    const auto resources = ExRes::makeIsolated();
    ExDoc candidate;
    candidate.diags.swap(diags);
    candidate.loadResources(model, *resources);
    const bool built = candidate.create(*model.root, parent, isolated ? resources : nullptr, current);
    if (current.expired()) return false; // a factory or setter replaced or unloaded this document
    diags.swap(candidate.diags);
    if (!built) return false;
    if (parentLife.expired() || (isolated && !parent->getWindow())) {
        diags.push_back({ ExDiag::Error, 0, "parent unavailable after construction" });
        return false;
    }

    if (!isolated) ExRes::get().swap(*resources);
    std::swap(root, candidate.root);
    std::swap(rootLife, candidate.rootLife);
    // Destruction callbacks may unload, replace or delete this document.
    candidate.unload();
    return !current.expired() && screen() != nullptr;
}

void ExDoc::loadResources(const ExModel& model, ExRes& res) {
    std::string err;
    for (const ExResDecl& r : model.resources) {
        const std::string file = ExModel::resolve(model.baseDir, r.file);
        const bool ok = (r.kind == ExResDecl::Font) ? res.loadFont(r.id, file, err)
                                                      : res.loadImage(r.id, file, err);
        if (!ok) {
            diags.push_back({ ExDiag::Warning, r.line, err });
        } else if (r.kind == ExResDecl::Font && r.isDefault) {
            res.setDefaultFont(r.id);
        }
    }
    std::string fallback;
    if (!res.ensureDefaultFont(model.baseDir, &fallback)) {
        diags.push_back({ ExDiag::Warning, 0, "no usable font: text will not be drawn (set EX_FONT)" });
    } else if (!fallback.empty()) {
        diags.push_back({ ExDiag::Warning, 0, "no <Font> resource; using " + fallback });
    }
}

bool ExDoc::create(const ExModelNode& node, ExWidget* parent, const std::shared_ptr<ExRes>& scope,
                   const ExWeakLife& operation) {
    const auto failed = [&] {
        diags.push_back({ ExDiag::Error, node.line, "cannot create widget '" + node.id + "'" });
        return false;
    };
    if (!node.klass || !node.klass->create) return failed();
    ExBasic* const w = node.klass->create(parent);
    if (!w) return failed();
    const auto alive = w->lifetime();
    if (!root) {
        root = static_cast<ExScreen*>(w);
        rootLife = alive;
    }
    const auto attached = [&] {
        return !operation.expired() && !alive.expired() && w->getParent() == parent;
    };
    if (!attached()) return failed();
    w->resourceScope = scope;
    if (!w->setId(node.id)) return failed();
    const bool ready = exApplyWidgetProps(node, [&](const ExProp& prop, const ExValue& value) {
        prop.set(w, value);
        return attached();
    }, [&](const ExValue* x, const ExValue* y, const ExValue* width, const ExValue* height) {
        w->setGeometry(x ? static_cast<int32>(x->i) : w->getX(), y ? static_cast<int32>(y->i) : w->getY(),
                       width ? static_cast<int32>(width->i) : w->getW(),
                       height ? static_cast<int32>(height->i) : w->getH());
        return attached();
    });
    if (!ready) return failed();
    for (const auto& e : node.events) {
        w->setHandlerName(e.first, e.second);
    }
    for (const auto& c : node.children) {
        if (!c) return failed();
        if (!create(*c, w, scope, operation)) return false;
        if (!attached()) return failed();
    }
    return true;
}

void ExDoc::unload() {
    revision.invalidate();
    auto* const old = screen();
    root = nullptr;
    rootLife = {};
    if (old) (void)old->destroy(); // Detached trees also need ExApp::collect().
}

ExBasic* ExDoc::find(const std::string& id) const {
    auto* const current = screen();
    return current && !id.empty() ? current->findById(id) : nullptr;
}

void ExDoc::collect(ExBasic* w, std::vector<ExBasic*>& out) const {
    out.push_back(w);
    for (ExWidget* c = w->getChildHead(); c != nullptr; c = c->getBroNext()) {
        if (auto* child = exDocumentChild(c)) {
            collect(child, out);
        }
    }
}

int ExDoc::bind(const std::string& name, ExBasic::Handler fn) {
    if (!screen()) {
        return 0;
    }
    std::vector<ExBasic*> all;
    collect(root, all);
    int n = 0;
    for (ExBasic* w : all) {
        for (int e = 0; e < static_cast<int>(ExEvent::Max); ++e) {
            const ExEvent ev = static_cast<ExEvent>(e);
            if (w->getHandlerName(ev) == name) {
                w->on(ev, fn);
                ++n;
            }
        }
    }
    return n;
}

std::vector<std::string> ExDoc::handlerNames() const {
    std::vector<std::string> out;
    if (!screen()) {
        return out;
    }
    std::vector<ExBasic*> all;
    collect(root, all);
    std::set<std::string> seen;
    for (ExBasic* w : all) {
        for (int e = 0; e < static_cast<int>(ExEvent::Max); ++e) {
            const std::string& h = w->getHandlerName(static_cast<ExEvent>(e));
            if (!h.empty() && seen.insert(h).second) {
                out.push_back(h);
            }
        }
    }
    return out;
}

std::string ExDoc::report() const {
    return formatDiags(path, diags);
}
