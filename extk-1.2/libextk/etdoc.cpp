/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "etdoc.h"
#include "etplat.h"

#include <cstdlib>
#include <cstring>
#include <set>

// EtModelNode
//
const EtValue* EtModelNode::findProp(const char* name) const {
    for (const auto& p : props) {
        if (strcmp(p.first->name, name) == 0) {
            return &p.second;
        }
    }
    return nullptr;
}

int32 EtModelNode::intProp(const char* name, int32 def) const {
    const EtValue* v = findProp(name);
    return (v != nullptr) ? static_cast<int32>(v->i) : def;
}

// EtModel
//
bool EtModel::ok() const {
    return root && (count(EtDiag::Error) == 0U);
}

size_t EtModel::count(EtDiag::Level level) const {
    size_t n = 0U;
    for (const EtDiag& d : diags) {
        if (d.level == level) {
            ++n;
        }
    }
    return n;
}

static std::string formatDiags(const std::string& file, const std::vector<EtDiag>& diags) {
    std::string out;
    for (const EtDiag& d : diags) {
        out += (file.empty() ? std::string("<string>") : file) + ":" + std::to_string(d.line) + ": " +
               ((d.level == EtDiag::Error) ? "error: " : "warning: ") + d.message + "\n";
    }
    return out;
}

std::string EtModel::report() const {
    return formatDiags(path, diags);
}

std::string EtModel::resolve(const std::string& baseDir, const std::string& file) {
    if (file.empty() || etIsAbsolutePath(file) || baseDir.empty()) {
        return file;
    }
    return etJoinPath(baseDir, file);
}

namespace {

class ModelReader {
public:
    explicit ModelReader(EtModel& m) : model(m) {}

    void error(int line, const std::string& msg) { model.diags.push_back({ EtDiag::Error, line, msg }); }
    void warn(int line, const std::string& msg) { model.diags.push_back({ EtDiag::Warning, line, msg }); }

    void read(const EtXmlNode& xroot) {
        const EtClass* klass = EtRegistry::find(xroot.name.c_str());
        if (klass != &EtScreen::klass) {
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
    void readResources(const EtXmlNode& node) {
        for (const EtXmlAttr& a : node.attrs) {
            warn(a.line, "<Resources> has no attribute '" + a.name + "'");
        }
        for (const auto& c : node.children) {
            EtResDecl decl;
            decl.line = c->line;
            decl.isDefault = false;
            if (c->name == "Font") {
                decl.kind = EtResDecl::Font;
            } else if (c->name == "Image") {
                decl.kind = EtResDecl::Image;
            } else {
                error(c->line, "<Resources> may only contain <Font> and <Image>, not <" + c->name + ">");
                continue;
            }
            for (const EtXmlAttr& a : c->attrs) {
                if (a.name == "id") {
                    decl.id = a.value;
                } else if (a.name == "file") {
                    decl.file = a.value;
                } else if (a.name == "default" && decl.kind == EtResDecl::Font) {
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
            std::set<std::string>& ids = (decl.kind == EtResDecl::Font) ? fontIds : imageIds;
            if (!ids.insert(decl.id).second) {
                error(c->line, "duplicate " + c->name + " id '" + decl.id + "'");
                continue;
            }
            const std::string full = EtModel::resolve(model.baseDir, decl.file);
            if (!etFileExists(full)) {
                warn(c->line, "file not found: " + full);
            }
            model.resources.push_back(decl);
        }
    }

    std::unique_ptr<EtModelNode> readWidget(const EtXmlNode& x, const EtClass* klass,
                                              const EtModelNode* parent) {
        std::unique_ptr<EtModelNode> node(new EtModelNode());
        node->klass = klass;
        node->line = x.line;
        for (const EtXmlAttr& a : x.attrs) {
            EtEvent ev;
            if (etEventFromAttr(a.name.c_str(), ev)) {
                if (!klass->hasEvent(ev)) {
                    error(a.line, std::string("<") + klass->tag + "> has no event " + a.name);
                } else if (!etIsIdentifier(a.value)) {
                    error(a.line, a.name + " handler '" + a.value + "' must be a C++ identifier");
                } else {
                    node->events.emplace_back(ev, a.value);
                }
                continue;
            }
            const EtProp* prop = klass->findProp(a.name.c_str());
            if (prop == nullptr) {
                error(a.line, std::string("<") + klass->tag + "> has no property '" + a.name + "'");
                continue;
            }
            EtValue v;
            std::string err;
            if (!etParseValue(*prop, a.value, v, err)) {
                error(a.line, a.name + ": " + err);
                continue;
            }
            if (strcmp(prop->name, "id") == 0) {
                if (!etIsIdentifier(v.s)) {
                    error(a.line, "id '" + v.s + "' must be a C++ identifier");
                } else if (!ids.insert(v.s).second) {
                    error(a.line, "duplicate id '" + v.s + "'");
                } else {
                    node->id = v.s;
                }
                continue;
            }
            node->props.emplace_back(prop, v);
        }
        if (!x.text.empty()) {
            warn(x.line, std::string("text content of <") + klass->tag + "> is ignored; use the text attribute");
        }
        checkBounds(*node, parent);
        for (const auto& c : x.children) {
            if (c->name == "Resources") {
                if (klass != &EtScreen::klass) {
                    error(c->line, "<Resources> is only allowed directly under <Screen>");
                }
                continue;
            }
            const EtClass* ck = EtRegistry::find(c->name.c_str());
            if (ck == nullptr || ck->create == nullptr) {
                std::string known;
                for (const EtClass* k : EtRegistry::all()) {
                    if (k->create != nullptr && k != &EtScreen::klass) {
                        known += (known.empty() ? "" : ", ") + std::string(k->tag);
                    }
                }
                error(c->line, "unknown element <" + c->name + "> (known: " + known + ")");
                continue;
            }
            if (ck == &EtScreen::klass) {
                error(c->line, "<Screen> can only be the root element");
                continue;
            }
            if (!klass->container) {
                error(c->line, std::string("<") + klass->tag + "> cannot contain child widgets");
                continue;
            }
            std::unique_ptr<EtModelNode> child = readWidget(*c, ck, node.get());
            if (child) {
                node->children.push_back(std::move(child));
            }
        }
        return node;
    }

    void checkBounds(const EtModelNode& n, const EtModelNode* parent) {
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

    void assignAutoIds(EtModelNode& n) {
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

    void checkResourceRefs(const EtModelNode& n) {
        for (const auto& p : n.props) {
            if (p.first->type == EtType::Font && !p.second.s.empty() && fontIds.count(p.second.s) == 0U) {
                warn(n.line, "font '" + p.second.s + "' is not declared in <Resources>");
            }
            if (p.first->type == EtType::Image && !p.second.s.empty() && imageIds.count(p.second.s) == 0U) {
                warn(n.line, "image '" + p.second.s + "' is not declared in <Resources>");
            }
        }
        for (const auto& c : n.children) {
            checkResourceRefs(*c);
        }
    }

    EtModel& model;
    std::set<std::string> ids;
    std::set<std::string> fontIds;
    std::set<std::string> imageIds;
    std::map<std::string, int> autoSeq;
};

} // namespace

bool EtModel::parseString(const std::string& xml, const std::string& baseDir, EtModel& out) {
    out.baseDir = baseDir;
    out.resources.clear();
    out.root.reset();
    out.diags.clear();
    EtXmlError xerr;
    std::unique_ptr<EtXmlNode> xroot = EtXml::parse(xml, xerr);
    if (!xroot) {
        out.diags.push_back({ EtDiag::Error, xerr.line, xerr.message });
        return false;
    }
    ModelReader reader(out);
    reader.read(*xroot);
    return out.ok();
}

bool EtModel::parseFile(const std::string& path, EtModel& out) {
    out.path = path;
    out.baseDir = etDirName(path);
    out.resources.clear();
    out.root.reset();
    out.diags.clear();
    EtXmlError xerr;
    std::unique_ptr<EtXmlNode> xroot = EtXml::parseFile(path, xerr);
    if (!xroot) {
        out.diags.push_back({ EtDiag::Error, xerr.line, xerr.message });
        return false;
    }
    ModelReader reader(out);
    reader.read(*xroot);
    return out.ok();
}

// EtDoc
//
bool EtDoc::load(const std::string& file, ExWidget* parent) {
    EtModel model;
    (void)EtModel::parseFile(file, model);
    path = file;
    diags = model.diags;
    if (!model.ok()) {
        return false;
    }
    const std::vector<EtDiag> parseDiags = diags;
    const bool built = build(model, parent);
    diags.insert(diags.begin(), parseDiags.begin(), parseDiags.end());
    return built;
}

static bool fileExists(const std::string& f) {
    return etFileExists(f);
}

bool EtDoc::build(const EtModel& model, ExWidget* parent) {
    return buildWithResources(model, parent, false);
}

bool EtDoc::buildIsolated(const EtModel& model, ExWidget* parent) {
    path = model.path;
    return buildWithResources(model, parent, true);
}

bool EtDoc::buildWithResources(const EtModel& model, ExWidget* parent, bool isolated) {
    unload();
    diags.clear();
    if (path.empty()) {
        path = model.path;
    }
    if (!model.ok()) {
        diags = model.diags;
        return false;
    }
    if (parent == nullptr || (isolated && (parent->getWindow() == nullptr ||
                                           parent->getFlags(Ex_Destroyed) != 0U))) {
        diags.push_back({ EtDiag::Error, 0, "EtDoc::build needs a parent widget (a window)" });
        return false;
    }
    const auto scope = isolated ? EtRes::makeIsolated() : std::shared_ptr<EtRes>();
    EtRes& res = scope ? *scope : EtRes::get();
    if (!scope) res.clear();
    std::string err;
    for (const EtResDecl& r : model.resources) {
        const std::string file = EtModel::resolve(model.baseDir, r.file);
        const bool ok = (r.kind == EtResDecl::Font) ? res.loadFont(r.id, file, err)
                                                      : res.loadImage(r.id, file, err);
        if (!ok) {
            diags.push_back({ EtDiag::Warning, r.line, err });
        } else if (r.kind == EtResDecl::Font && r.isDefault) {
            res.setDefaultFont(r.id);
        }
    }
    if (res.font(std::string()) == nullptr) {
        // no usable font declared: try a few well known locations so text still renders
        std::vector<std::string> candidates;
        const char* env = getenv("ET_FONT");
        if (env != nullptr && *env != '\0') {
            candidates.push_back(env);
        }
        candidates.push_back(EtModel::resolve(model.baseDir, "font/NanumGothic.ttf"));
#ifdef WIN32
        const char* windir = getenv("WINDIR");
        const std::string fonts = std::string((windir != nullptr) ? windir : "C:\\Windows") + "\\Fonts\\";
        candidates.push_back(fonts + "malgun.ttf"); // Malgun Gothic: Hangul
        candidates.push_back(fonts + "segoeui.ttf");
        candidates.push_back(fonts + "arial.ttf");
#endif
        candidates.push_back("/usr/share/fonts/truetype/nanum/NanumGothic.ttf");
        candidates.push_back("/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc"); // Hangul, CJK
        candidates.push_back("/usr/share/fonts/noto-cjk/NotoSansCJK-Regular.ttc");
        candidates.push_back("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");
        bool found = false;
        for (const std::string& c : candidates) {
            if (fileExists(c) && res.loadFont("__fallback", c, err)) {
                res.setDefaultFont("__fallback");
                diags.push_back({ EtDiag::Warning, 0, "no <Font> resource; using " + c });
                found = true;
                break;
            }
        }
        if (!found) {
            diags.push_back({ EtDiag::Warning, 0, "no usable font: text will not be drawn (set ET_FONT)" });
        }
    }
    EtWidget* w = create(*model.root, parent, scope);
    root = static_cast<EtScreen*>(w);
    if (root != nullptr && isolated) {
        root->addListener(this, &EtDoc::onRootDestroyed, Ex_CbDestroyed, 0U);
    }
    return root != nullptr;
}

EtWidget* EtDoc::create(const EtModelNode& node, ExWidget* parent, const std::shared_ptr<EtRes>& scope) {
    EtWidget* w = node.klass->create(parent);
    if (w == nullptr) {
        return nullptr;
    }
    w->resourceScope = scope;
    w->setId(node.id);
    byId[node.id] = w;
    int32 x = w->getX(), y = w->getY(), ww = w->getW(), hh = w->getH();
    for (const auto& p : node.props) { // geometry is applied once, below
        const char* n = p.first->name;
        if (strcmp(n, "x") == 0) x = static_cast<int32>(p.second.i);
        else if (strcmp(n, "y") == 0) y = static_cast<int32>(p.second.i);
        else if (strcmp(n, "w") == 0) ww = static_cast<int32>(p.second.i);
        else if (strcmp(n, "h") == 0) hh = static_cast<int32>(p.second.i);
        else p.first->set(w, p.second);
    }
    w->setGeometry(x, y, ww, hh);
    for (const auto& e : node.events) {
        w->setHandlerName(e.first, e.second);
    }
    for (const auto& c : node.children) {
        (void)create(*c, w, scope);
    }
    return w;
}

uint32 EtDoc::onRootDestroyed(EtScreen* screen, ExCbInfo*) {
    if (root == screen) {
        root = nullptr;
        byId.clear();
    }
    return Ex_Continue;
}

void EtDoc::unload() {
    if (root != nullptr) {
        if (root->getWindow() != nullptr) {
            (void)root->destroy(); // freed by ExApp::collect()
        }
        root = nullptr;
    }
    byId.clear();
}

EtWidget* EtDoc::find(const std::string& id) const {
    auto it = byId.find(id);
    return (it != byId.end()) ? it->second : nullptr;
}

void EtDoc::collect(EtWidget* w, std::vector<EtWidget*>& out) const {
    out.push_back(w);
    for (ExWidget* c = w->getChildHead(); c != nullptr; c = c->getBroNext()) {
        if (ExIsBase<EtWidget>(c)) {
            collect(static_cast<EtWidget*>(c), out);
        }
    }
}

int EtDoc::bind(const std::string& name, EtWidget::Handler fn) {
    if (root == nullptr) {
        return 0;
    }
    std::vector<EtWidget*> all;
    collect(root, all);
    int n = 0;
    for (EtWidget* w : all) {
        for (int e = 0; e < static_cast<int>(EtEvent::Max); ++e) {
            const EtEvent ev = static_cast<EtEvent>(e);
            if (w->getHandlerName(ev) == name) {
                w->on(ev, fn);
                ++n;
            }
        }
    }
    return n;
}

std::vector<std::string> EtDoc::handlerNames() const {
    std::vector<std::string> out;
    if (root == nullptr) {
        return out;
    }
    std::vector<EtWidget*> all;
    collect(root, all);
    std::set<std::string> seen;
    for (EtWidget* w : all) {
        for (int e = 0; e < static_cast<int>(EtEvent::Max); ++e) {
            const std::string& h = w->getHandlerName(static_cast<EtEvent>(e));
            if (!h.empty() && seen.insert(h).second) {
                out.push_back(h);
            }
        }
    }
    return out;
}

std::string EtDoc::report() const {
    return formatDiags(path, diags);
}
