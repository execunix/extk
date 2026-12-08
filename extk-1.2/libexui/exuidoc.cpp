/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "exuidoc.h"
#include "exuiplat.h"

#include <cstdlib>
#include <cstring>
#include <set>

// ExUiModelNode
//
const ExUiValue* ExUiModelNode::findProp(const char* name) const {
    for (const auto& p : props) {
        if (strcmp(p.first->name, name) == 0) {
            return &p.second;
        }
    }
    return nullptr;
}

int32 ExUiModelNode::intProp(const char* name, int32 def) const {
    const ExUiValue* v = findProp(name);
    return (v != nullptr) ? static_cast<int32>(v->i) : def;
}

// ExUiModel
//
bool ExUiModel::ok() const {
    return root && (count(ExUiDiag::Error) == 0U);
}

size_t ExUiModel::count(ExUiDiag::Level level) const {
    size_t n = 0U;
    for (const ExUiDiag& d : diags) {
        if (d.level == level) {
            ++n;
        }
    }
    return n;
}

static std::string formatDiags(const std::string& file, const std::vector<ExUiDiag>& diags) {
    std::string out;
    for (const ExUiDiag& d : diags) {
        out += (file.empty() ? std::string("<string>") : file) + ":" + std::to_string(d.line) + ": " +
               ((d.level == ExUiDiag::Error) ? "error: " : "warning: ") + d.message + "\n";
    }
    return out;
}

std::string ExUiModel::report() const {
    return formatDiags(path, diags);
}

std::string ExUiModel::resolve(const std::string& baseDir, const std::string& file) {
    if (file.empty() || exuiIsAbsolutePath(file) || baseDir.empty()) {
        return file;
    }
    return exuiJoinPath(baseDir, file);
}

namespace {

class ModelReader {
public:
    explicit ModelReader(ExUiModel& m) : model(m) {}

    void error(int line, const std::string& msg) { model.diags.push_back({ ExUiDiag::Error, line, msg }); }
    void warn(int line, const std::string& msg) { model.diags.push_back({ ExUiDiag::Warning, line, msg }); }

    void read(const ExUiXmlNode& xroot) {
        const ExUiClass* klass = ExUiRegistry::find(xroot.name.c_str());
        if (klass != &ExUiScreen::klass) {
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
    void readResources(const ExUiXmlNode& node) {
        for (const ExUiXmlAttr& a : node.attrs) {
            warn(a.line, "<Resources> has no attribute '" + a.name + "'");
        }
        for (const auto& c : node.children) {
            ExUiResDecl decl;
            decl.line = c->line;
            decl.isDefault = false;
            if (c->name == "Font") {
                decl.kind = ExUiResDecl::Font;
            } else if (c->name == "Image") {
                decl.kind = ExUiResDecl::Image;
            } else {
                error(c->line, "<Resources> may only contain <Font> and <Image>, not <" + c->name + ">");
                continue;
            }
            for (const ExUiXmlAttr& a : c->attrs) {
                if (a.name == "id") {
                    decl.id = a.value;
                } else if (a.name == "file") {
                    decl.file = a.value;
                } else if (a.name == "default" && decl.kind == ExUiResDecl::Font) {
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
            std::set<std::string>& ids = (decl.kind == ExUiResDecl::Font) ? fontIds : imageIds;
            if (!ids.insert(decl.id).second) {
                error(c->line, "duplicate " + c->name + " id '" + decl.id + "'");
                continue;
            }
            const std::string full = ExUiModel::resolve(model.baseDir, decl.file);
            if (!exuiFileExists(full)) {
                warn(c->line, "file not found: " + full);
            }
            model.resources.push_back(decl);
        }
    }

    std::unique_ptr<ExUiModelNode> readWidget(const ExUiXmlNode& x, const ExUiClass* klass,
                                              const ExUiModelNode* parent) {
        std::unique_ptr<ExUiModelNode> node(new ExUiModelNode());
        node->klass = klass;
        node->line = x.line;
        for (const ExUiXmlAttr& a : x.attrs) {
            ExUiEvent ev;
            if (exuiEventFromAttr(a.name.c_str(), ev)) {
                if (!klass->hasEvent(ev)) {
                    error(a.line, std::string("<") + klass->tag + "> has no event " + a.name);
                } else if (!exuiIsIdentifier(a.value)) {
                    error(a.line, a.name + " handler '" + a.value + "' must be a C++ identifier");
                } else {
                    node->events.emplace_back(ev, a.value);
                }
                continue;
            }
            const ExUiProp* prop = klass->findProp(a.name.c_str());
            if (prop == nullptr) {
                error(a.line, std::string("<") + klass->tag + "> has no property '" + a.name + "'");
                continue;
            }
            ExUiValue v;
            std::string err;
            if (!exuiParseValue(*prop, a.value, v, err)) {
                error(a.line, a.name + ": " + err);
                continue;
            }
            if (strcmp(prop->name, "id") == 0) {
                if (!exuiIsIdentifier(v.s)) {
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
                if (klass != &ExUiScreen::klass) {
                    error(c->line, "<Resources> is only allowed directly under <Screen>");
                }
                continue;
            }
            const ExUiClass* ck = ExUiRegistry::find(c->name.c_str());
            if (ck == nullptr || ck->create == nullptr) {
                std::string known;
                for (const ExUiClass* k : ExUiRegistry::all()) {
                    if (k->create != nullptr && k != &ExUiScreen::klass) {
                        known += (known.empty() ? "" : ", ") + std::string(k->tag);
                    }
                }
                error(c->line, "unknown element <" + c->name + "> (known: " + known + ")");
                continue;
            }
            if (ck == &ExUiScreen::klass) {
                error(c->line, "<Screen> can only be the root element");
                continue;
            }
            if (!klass->container) {
                error(c->line, std::string("<") + klass->tag + "> cannot contain child widgets");
                continue;
            }
            std::unique_ptr<ExUiModelNode> child = readWidget(*c, ck, node.get());
            if (child) {
                node->children.push_back(std::move(child));
            }
        }
        return node;
    }

    void checkBounds(const ExUiModelNode& n, const ExUiModelNode* parent) {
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

    void assignAutoIds(ExUiModelNode& n) {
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

    void checkResourceRefs(const ExUiModelNode& n) {
        for (const auto& p : n.props) {
            if (p.first->type == ExUiType::Font && !p.second.s.empty() && fontIds.count(p.second.s) == 0U) {
                warn(n.line, "font '" + p.second.s + "' is not declared in <Resources>");
            }
            if (p.first->type == ExUiType::Image && !p.second.s.empty() && imageIds.count(p.second.s) == 0U) {
                warn(n.line, "image '" + p.second.s + "' is not declared in <Resources>");
            }
        }
        for (const auto& c : n.children) {
            checkResourceRefs(*c);
        }
    }

    ExUiModel& model;
    std::set<std::string> ids;
    std::set<std::string> fontIds;
    std::set<std::string> imageIds;
    std::map<std::string, int> autoSeq;
};

} // namespace

bool ExUiModel::parseString(const std::string& xml, const std::string& baseDir, ExUiModel& out) {
    out.baseDir = baseDir;
    out.resources.clear();
    out.root.reset();
    out.diags.clear();
    ExUiXmlError xerr;
    std::unique_ptr<ExUiXmlNode> xroot = ExUiXml::parse(xml, xerr);
    if (!xroot) {
        out.diags.push_back({ ExUiDiag::Error, xerr.line, xerr.message });
        return false;
    }
    ModelReader reader(out);
    reader.read(*xroot);
    return out.ok();
}

bool ExUiModel::parseFile(const std::string& path, ExUiModel& out) {
    out.path = path;
    out.baseDir = exuiDirName(path);
    out.resources.clear();
    out.root.reset();
    out.diags.clear();
    ExUiXmlError xerr;
    std::unique_ptr<ExUiXmlNode> xroot = ExUiXml::parseFile(path, xerr);
    if (!xroot) {
        out.diags.push_back({ ExUiDiag::Error, xerr.line, xerr.message });
        return false;
    }
    ModelReader reader(out);
    reader.read(*xroot);
    return out.ok();
}

// ExUiDoc
//
bool ExUiDoc::load(const std::string& file, ExWidget* parent) {
    ExUiModel model;
    (void)ExUiModel::parseFile(file, model);
    path = file;
    diags = model.diags;
    if (!model.ok()) {
        return false;
    }
    const std::vector<ExUiDiag> parseDiags = diags;
    const bool built = build(model, parent);
    diags.insert(diags.begin(), parseDiags.begin(), parseDiags.end());
    return built;
}

static bool fileExists(const std::string& f) {
    return exuiFileExists(f);
}

bool ExUiDoc::build(const ExUiModel& model, ExWidget* parent) {
    unload();
    diags.clear();
    if (path.empty()) {
        path = model.path;
    }
    if (!model.ok()) {
        diags = model.diags;
        return false;
    }
    if (parent == nullptr) {
        diags.push_back({ ExUiDiag::Error, 0, "ExUiDoc::build needs a parent widget (a window)" });
        return false;
    }
    ExUiRes& res = ExUiRes::get();
    res.clear();
    std::string err;
    for (const ExUiResDecl& r : model.resources) {
        const std::string file = ExUiModel::resolve(model.baseDir, r.file);
        const bool ok = (r.kind == ExUiResDecl::Font) ? res.loadFont(r.id, file, err)
                                                      : res.loadImage(r.id, file, err);
        if (!ok) {
            diags.push_back({ ExUiDiag::Warning, r.line, err });
        } else if (r.kind == ExUiResDecl::Font && r.isDefault) {
            res.setDefaultFont(r.id);
        }
    }
    if (res.font(std::string()) == nullptr) {
        // no usable font declared: try a few well known locations so text still renders
        std::vector<std::string> candidates;
        const char* env = getenv("EXUI_FONT");
        if (env != nullptr && *env != '\0') {
            candidates.push_back(env);
        }
        candidates.push_back(ExUiModel::resolve(model.baseDir, "font/NanumGothic.ttf"));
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
                diags.push_back({ ExUiDiag::Warning, 0, "no <Font> resource; using " + c });
                found = true;
                break;
            }
        }
        if (!found) {
            diags.push_back({ ExUiDiag::Warning, 0, "no usable font: text will not be drawn (set EXUI_FONT)" });
        }
    }
    ExUiWidget* w = create(*model.root, parent);
    root = static_cast<ExUiScreen*>(w);
    return root != nullptr;
}

ExUiWidget* ExUiDoc::create(const ExUiModelNode& node, ExWidget* parent) {
    ExUiWidget* w = node.klass->create(parent);
    if (w == nullptr) {
        return nullptr;
    }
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
        (void)create(*c, w);
    }
    return w;
}

void ExUiDoc::unload() {
    if (root != nullptr) {
        if (root->getWindow() != nullptr) {
            (void)root->destroy(); // freed by ExApp::collect()
        }
        root = nullptr;
    }
    byId.clear();
}

ExUiWidget* ExUiDoc::find(const std::string& id) const {
    auto it = byId.find(id);
    return (it != byId.end()) ? it->second : nullptr;
}

void ExUiDoc::collect(ExUiWidget* w, std::vector<ExUiWidget*>& out) const {
    out.push_back(w);
    for (ExWidget* c = w->getChildHead(); c != nullptr; c = c->getBroNext()) {
        if (ExIsBase<ExUiWidget>(c)) {
            collect(static_cast<ExUiWidget*>(c), out);
        }
    }
}

int ExUiDoc::bind(const std::string& name, ExUiWidget::Handler fn) {
    if (root == nullptr) {
        return 0;
    }
    std::vector<ExUiWidget*> all;
    collect(root, all);
    int n = 0;
    for (ExUiWidget* w : all) {
        for (int e = 0; e < static_cast<int>(ExUiEvent::Max); ++e) {
            const ExUiEvent ev = static_cast<ExUiEvent>(e);
            if (w->getHandlerName(ev) == name) {
                w->on(ev, fn);
                ++n;
            }
        }
    }
    return n;
}

std::vector<std::string> ExUiDoc::handlerNames() const {
    std::vector<std::string> out;
    if (root == nullptr) {
        return out;
    }
    std::vector<ExUiWidget*> all;
    collect(root, all);
    std::set<std::string> seen;
    for (ExUiWidget* w : all) {
        for (int e = 0; e < static_cast<int>(ExUiEvent::Max); ++e) {
            const std::string& h = w->getHandlerName(static_cast<ExUiEvent>(e));
            if (!h.empty() && seen.insert(h).second) {
                out.push_back(h);
            }
        }
    }
    return out;
}

std::string ExUiDoc::report() const {
    return formatDiags(path, diags);
}
