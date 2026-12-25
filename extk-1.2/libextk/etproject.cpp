/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "etproject.h"
#include "etplat.h"

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <set>

namespace {

namespace fs = std::filesystem;

bool fail(std::string& err, const std::string& file, int line, const std::string& message) {
    err = (file.empty() ? "<project>" : file) + ":" + std::to_string(std::max(1, line)) + ": error: " + message;
    return false;
}

bool validFileName(const std::string& file) noexcept {
    return !file.empty() && file.find('\0') == std::string::npos && exValidUtf8(file);
}

bool readFile(const std::string& file, std::string& xml) {
    if (!validFileName(file)) return false;
    const fs::path path = fs::u8path(file);
    std::error_code ec;
    if (!fs::is_regular_file(path, ec)) return false;
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    try {
        xml.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    } catch (const std::ios_base::failure&) {
        return false;
    }
    return !in.bad();
}

bool saveDestination(const std::string& file, fs::path& dest, std::string& err) {
    if (!validFileName(file)) return fail(err, file, 1, "invalid file name");
    std::error_code ec;
    const auto path = fs::u8path(file);
    // A dangling link must not be silently replaced by a regular file.
    dest = fs::is_symlink(path, ec) ? fs::canonical(path, ec) : fs::weakly_canonical(path, ec);
    return !ec || fail(err, file, 1, "cannot resolve save destination: " + ec.message());
}

bool attrsAre(const EtXmlNode& node, std::initializer_list<const char*> names,
              const std::string& file, std::string& err) {
    for (const EtXmlAttr& attr : node.attrs) {
        if (std::none_of(names.begin(), names.end(),
                         [&attr](const char* name) { return attr.name == name; })) {
            return fail(err, file, attr.line, "unknown attribute '" + attr.name + "' on <" + node.name + ">");
        }
    }
    if (!node.text.empty()) {
        return fail(err, file, node.line, "unexpected text in <" + node.name + ">");
    }
    return true;
}

bool isRelativeFile(const std::string& file) {
    return !file.empty() && file.find('\0') == std::string::npos && !etIsAbsolutePath(file) &&
           file[0] != '\\' && (file.size() < 2U || file[1] != ':');
}

bool sameFile(const std::string& a, const std::string& b) {
    if (!validFileName(a) || !validFileName(b)) return false;
    const fs::path pa = fs::u8path(a), pb = fs::u8path(b);
    std::error_code ec;
    const bool equivalent = fs::equivalent(pa, pb, ec);
    return ec ? pa.lexically_normal() == pb.lexically_normal() : equivalent;
}

bool parseScreen(const std::string& xml, const std::string& path, EtModel& model, std::string& err) {
    model.path = path;
    if (EtModel::parseString(xml, etDirName(path), model)) return true;
    err = model.report();
    return false;
}

const EtModelNode* explicitWidget(const EtModelNode* node, const std::string& id) {
    if (node == nullptr) return nullptr;
    if (!node->autoId && node->id == id) return node;
    for (const auto& child : node->children) {
        if (const EtModelNode* found = explicitWidget(child.get(), id)) return found;
    }
    return nullptr;
}

bool validLink(const EtProject& project, const EtProjectLink& link, int line, std::string& err,
               const EtProjectModule* changing = nullptr, const EtModel* replacement = nullptr) {
    const EtProjectModule* source = project.module(link.module);
    if (source == nullptr) {
        return fail(err, project.path, line, "unknown link source module '" + link.module + "'");
    }
    const EtModel& model = source == changing ? *replacement : source->model;
    const EtModelNode* widget = explicitWidget(model.root.get(), link.widget);
    if (widget == nullptr) {
        return fail(err, project.path, line, "link source '" + link.module + "." + link.widget +
                    "' needs an explicit widget id in " + source->path);
    }
    const std::string widgetLocation = source->path + ":" + std::to_string(widget->line);
    if (!widget->klass->hasEvent(EtEvent::Click)) {
        return fail(err, project.path, line, "link source '" + link.module + "." + link.widget +
                    "' does not support onClick (" + widgetLocation + ")");
    }
    const auto click = std::find_if(widget->events.begin(), widget->events.end(),
                                    [](const auto& event) { return event.first == EtEvent::Click; });
    if (click != widget->events.end()) {
        return fail(err, project.path, line, "link source '" + link.module + "." + link.widget +
                    "' already has an onClick handler (" + widgetLocation + ")");
    }
    if (link.action == EtProjectLink::Open) {
        const EtProjectModule* target = project.module(link.target);
        if (target == nullptr) {
            return fail(err, project.path, line, "unknown open link target module '" + link.target + "'");
        }
        if (source->kind != EtProjectModule::Window || target->kind != EtProjectModule::Dialog) {
            return fail(err, project.path, line, "open links must connect the Window to a Dialog");
        }
    } else if (source->kind != EtProjectModule::Dialog || !link.target.empty()) {
        return fail(err, project.path, line, "close links are only valid in a Dialog and cannot have a target");
    }
    return true;
}

struct StagedWrite {
    fs::path dest;
    fs::path dir;
    fs::path temp;
    fs::path backup;
    std::string replacement;
    bool keepBackup = false;

    explicit StagedWrite(const fs::path& destination) : dest(destination) {}
    StagedWrite(const StagedWrite&) = delete;
    StagedWrite& operator=(const StagedWrite&) = delete;

    ~StagedWrite() {
        std::error_code ec;
        if (!temp.empty()) fs::remove(temp, ec);
        if (!keepBackup) {
            if (!backup.empty()) fs::remove(backup, ec);
            if (!dir.empty()) fs::remove(dir, ec);
        }
    }

    bool write(const std::string& text, std::string& err, bool allowRollback = true) {
        const std::string file = dest.u8string();
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        const fs::path parent = dest.has_parent_path() ? dest.parent_path() : fs::path(".");
        std::error_code ec;
        for (int attempt = 0; attempt < 32; ++attempt) {
            fs::path candidate = parent / (".extk-save-" + std::to_string(stamp) + "-" + std::to_string(attempt));
            if (fs::create_directory(candidate, ec)) {
                dir = std::move(candidate);
                break;
            }
            if (ec && ec != std::errc::file_exists) {
                return fail(err, file, 1, "cannot stage save: " + ec.message());
            }
        }
        if (dir.empty()) return fail(err, file, 1, "cannot create a temporary save directory");
        temp = dir / "data";
        std::ofstream out(temp, std::ios::binary | std::ios::trunc);
        if (!out) return fail(err, file, 1, "cannot open temporary file for writing");
        out.write(text.data(), static_cast<std::streamsize>(text.size()));
        out.close();
        if (!out) return fail(err, file, 1, "write failed; the original file was not replaced");

        const fs::file_status original = fs::status(dest, ec);
        if (ec && ec != std::errc::no_such_file_or_directory) {
            return fail(err, file, 1, "cannot inspect save destination: " + ec.message());
        }
        if (fs::exists(original)) {
            if (!fs::is_regular_file(original)) return fail(err, file, 1, "save destination is not a file");
            fs::permissions(temp, original.permissions(), ec);
            if (ec) return fail(err, file, 1, "cannot preserve file permissions: " + ec.message());
            if (allowRollback) {
                backup = dir / "original";
                fs::copy_file(dest, backup, ec);
                if (ec) return fail(err, file, 1, "cannot back up original: " + ec.message());
            }
        }
        if (allowRollback) replacement = text;
        return true;
    }

    bool commit(std::string& err) const {
        std::error_code ec;
        fs::rename(temp, dest, ec);
        return !ec || fail(err, dest.u8string(), 1, "cannot replace file: " + ec.message());
    }

    bool rollback(std::string& err) {
        const std::string file = dest.u8string();
        std::error_code ec;
        // A destination not present before the save should not be left behind.
        // In either case, do not replace a further edit by a different writer.
        std::string disk;
        if (readFile(file, disk) && disk == replacement) {
            if (backup.empty()) {
                fs::remove(dest, ec);
            } else {
                fs::rename(backup, dest, ec);
            }
            if (!ec) return true;
        } else {
            if (backup.empty() && !fs::exists(dest, ec) && !ec) return true;
            if (!ec) ec = std::make_error_code(std::errc::state_not_recoverable);
        }
        keepBackup = !backup.empty();
        err = "could not restore '" + file + "': " + ec.message();
        if (keepBackup) err += "; original retained at '" + backup.u8string() + "'";
        return false;
    }
};

} // namespace

bool etWriteTextFile(const std::string& file, const std::string& text, std::string& err) {
    err.clear();
    fs::path dest;
    if (!saveDestination(file, dest, err)) return false;
    StagedWrite write(dest);
    return write.write(text, err, false) && write.commit(err);
}

const EtProjectModule* EtProject::module(const std::string& id) const noexcept {
    const auto found = std::find_if(modules.begin(), modules.end(),
                                    [&id](const EtProjectModule& m) { return m.id == id; });
    return found == modules.end() ? nullptr : &*found;
}

const EtProjectLink* EtProject::link(const std::string& module, const std::string& widget) const noexcept {
    const auto found = std::find_if(links.begin(), links.end(), [&](const EtProjectLink& l) {
        return l.module == module && l.widget == widget;
    });
    return found == links.end() ? nullptr : &*found;
}

bool EtProject::load(const std::string& file, EtProject& out, std::string& err) {
    std::string xml;
    if (!readFile(file, xml)) return fail(err, file, 1, "cannot read project file");
    return parse(xml, file, out, err);
}

bool EtProject::parse(const std::string& manifest, const std::string& projectFile, EtProject& out,
                      std::string& err, const ReadModule& read) {
    err.clear();
    if (!projectFile.empty() && !validFileName(projectFile)) return fail(err, projectFile, 1, "invalid file name");
    EtXmlError xmlError;
    const auto root = EtXml::parse(manifest, xmlError);
    if (!root) return fail(err, projectFile, xmlError.line, xmlError.message);
    if (root->name != "Project") {
        return fail(err, projectFile, root->line, "expected a <Project> root, found <" + root->name + ">");
    }
    if (!attrsAre(*root, { "startup", "title" }, projectFile, err)) return false;

    EtProject result;
    result.path = projectFile;
    result.startup = root->attr("startup", "");
    result.title = root->attr("title", "");
    if (!etIsIdentifier(result.startup)) {
        const EtXmlAttr* a = root->findAttr("startup");
        return fail(err, projectFile, a ? a->line : root->line, "<Project> needs a valid startup module id");
    }

    int windows = 0;
    std::vector<const EtXmlNode*> pendingLinks;
    for (const auto& child : root->children) {
        const EtXmlNode& entry = *child;
        if (entry.name != "Window" && entry.name != "Dialog" && entry.name != "Link") {
            return fail(err, projectFile, entry.line, "unknown project element <" + entry.name + ">");
        }
        if (!entry.children.empty()) {
            return fail(err, projectFile, entry.children.front()->line, "<" + entry.name + "> cannot contain elements");
        }
        if (entry.name == "Link") {
            if (!attrsAre(entry, { "module", "widget", "event", "action", "target" }, projectFile, err)) return false;
            pendingLinks.push_back(&entry);
            continue;
        }
        if (!attrsAre(entry, { "id", "file" }, projectFile, err)) return false;

        EtProjectModule m;
        m.kind = entry.name == "Window" ? EtProjectModule::Window : EtProjectModule::Dialog;
        m.id = entry.attr("id", "");
        m.file = entry.attr("file", "");
        if (!etIsIdentifier(m.id)) return fail(err, projectFile, entry.line, "invalid <" + entry.name + "> module id");
        if (result.module(m.id)) return fail(err, projectFile, entry.line, "duplicate module id '" + m.id + "'");
        if (!isRelativeFile(m.file)) {
            return fail(err, projectFile, entry.line, "module '" + m.id + "' needs a relative file path");
        }
        if (m.kind == EtProjectModule::Window && ++windows > 1) {
            return fail(err, projectFile, entry.line, "the project must contain exactly one <Window>");
        }
        m.path = EtModel::resolve(etDirName(projectFile), m.file);
        if (sameFile(m.path, projectFile) ||
            std::any_of(result.modules.begin(), result.modules.end(), [&](const EtProjectModule& existing) {
                return sameFile(existing.path, m.path);
            })) {
            return fail(err, projectFile, entry.line, "duplicate module file '" + m.file + "'");
        }
        if (!(read ? read(m.file, m.xml) : readFile(m.path, m.xml))) {
            return fail(err, projectFile, entry.line, "cannot read Screen XML for module '" + m.id + "': " + m.path);
        }
        if (!parseScreen(m.xml, m.path, m.model, err)) return false;
        result.modules.push_back(std::move(m));
    }

    const auto* startup = result.module(result.startup);
    if (windows != 1 || startup == nullptr || startup->kind != EtProjectModule::Window) {
        return fail(err, projectFile, root->line, "startup must name the project's only <Window>");
    }
    if (result.modules.size() < 2U) {
        return fail(err, projectFile, root->line, "the project needs at least one <Dialog>");
    }

    for (const EtXmlNode* entry : pendingLinks) {
        EtProjectLink l;
        l.module = entry->attr("module", "");
        l.widget = entry->attr("widget", "");
        l.target = entry->attr("target", "");
        if (!etIsIdentifier(l.module) || !etIsIdentifier(l.widget)) {
            return fail(err, projectFile, entry->line, "<Link> needs valid module and widget ids");
        }
        if (std::string(entry->attr("event", "")) != "onClick") {
            return fail(err, projectFile, entry->line, "<Link> event must be onClick");
        }
        const std::string action = entry->attr("action", "");
        if (action == "open") {
            l.action = EtProjectLink::Open;
            if (!etIsIdentifier(l.target)) return fail(err, projectFile, entry->line, "open link needs a Dialog target id");
        } else if (action == "close") {
            l.action = EtProjectLink::Close;
            if (entry->findAttr("target")) return fail(err, projectFile, entry->line, "close link cannot have a target");
        } else {
            return fail(err, projectFile, entry->line, "<Link> action must be open or close");
        }
        if (result.link(l.module, l.widget)) {
            return fail(err, projectFile, entry->line, "duplicate onClick link for '" + l.module + "." + l.widget + "'");
        }
        if (!validLink(result, l, entry->line, err)) return false;
        result.links.push_back(std::move(l));
    }
    out = std::move(result);
    return true;
}

std::string EtProject::toXml() const {
    auto attr = [](const char* name, const std::string& value) {
        return " " + std::string(name) + "=\"" + EtXml::escape(value) + "\"";
    };
    std::string xml = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<Project" + attr("startup", startup);
    if (!title.empty()) xml += attr("title", title);
    xml += ">\n";
    for (const EtProjectModule& m : modules) {
        xml += m.kind == EtProjectModule::Window ? "  <Window" : "  <Dialog";
        xml += attr("id", m.id) + attr("file", m.file) + "/>\n";
    }
    for (const EtProjectLink& l : links) {
        xml += "  <Link" + attr("module", l.module) + attr("widget", l.widget) + " event=\"onClick\"";
        if (l.action == EtProjectLink::Open) xml += " action=\"open\"" + attr("target", l.target);
        else xml += " action=\"close\"";
        xml += "/>\n";
    }
    return xml + "</Project>\n";
}

bool EtProject::replaceScreen(const std::string& id, const std::string& xml, std::string& err) {
    err.clear();
    const auto change = std::find_if(modules.begin(), modules.end(),
                                     [&id](const EtProjectModule& m) { return m.id == id; });
    if (change == modules.end()) return fail(err, path, 1, "unknown module '" + id + "'");
    if (change->xml != xml) {
        EtModel model;
        if (!parseScreen(xml, change->path, model, err)) return false;
        for (const EtProjectLink& l : links) {
            if (!validLink(*this, l, 1, err, &*change, &model)) return false;
        }
        change->xml = xml;
        change->model = std::move(model);
    }
    dirtyScreens.insert(id);
    return true;
}

bool EtProject::setLink(const std::string& source, const std::string& widget, const std::string& action,
                        const std::string& target, std::string& err) {
    err.clear();
    if (!etIsIdentifier(source) || !etIsIdentifier(widget)) {
        return fail(err, path, 1, "link needs valid module and widget ids");
    }
    const auto found = std::find_if(links.begin(), links.end(), [&](const EtProjectLink& l) {
        return l.module == source && l.widget == widget;
    });
    if (action.empty()) {
        if (!target.empty()) return fail(err, path, 1, "removing a link cannot specify a target");
        if (module(source) == nullptr) return fail(err, path, 1, "unknown link source module '" + source + "'");
        if (found != links.end()) links.erase(found);
        return true;
    }
    EtProjectLink l;
    l.module = source;
    l.widget = widget;
    l.target = target;
    if (action == "open") {
        l.action = EtProjectLink::Open;
        if (!etIsIdentifier(target)) return fail(err, path, 1, "open link needs a Dialog target id");
    } else if (action == "close") {
        l.action = EtProjectLink::Close;
    } else {
        return fail(err, path, 1, "link action must be open or close");
    }
    if (!validLink(*this, l, 1, err)) return false;
    if (found == links.end()) links.push_back(std::move(l));
    else *found = std::move(l);
    return true;
}

bool EtProject::save(std::string& err) const {
    err.clear();
    if (path.empty()) return fail(err, path, 1, "no project file name");
    std::vector<std::unique_ptr<StagedWrite>> writes;
    auto stage = [&](const std::string& file, const std::string& xml) {
        std::string disk;
        if (readFile(file, disk) && disk == xml) return true;
        fs::path dest;
        if (!saveDestination(file, dest, err)) return false;
        std::unique_ptr<StagedWrite> write(new StagedWrite(dest));
        if (!write->write(xml, err)) return false;
        writes.push_back(std::move(write));
        return true;
    };
    for (const EtProjectModule& m : modules) {
        // A link may have been redirected since parse(). Never replace another
        // screen or the manifest through a newly aliased save destination.
        const bool dirty = dirtyScreens.count(m.id) != 0U;
        if (sameFile(m.path, path) || (dirty && std::any_of(modules.begin(), modules.end(),
                [&](const EtProjectModule& other) { return &other != &m && sameFile(other.path, m.path); }))) {
            return fail(err, path, 1, "duplicate module file '" + m.file + "'");
        }
        if (dirty && !stage(m.path, m.xml)) return false;
    }
    if (!stage(path, toXml())) return false;
    // Stage all replacements and backups first. Renames are atomic per file,
    // not as a group. Roll back the completed renames if a later one fails.
    for (size_t i = 0; i < writes.size(); ++i) {
        if (!writes[i]->commit(err)) {
            bool restored = true;
            for (size_t n = i; n > 0U; --n) {
                std::string rollbackError;
                if (!writes[n - 1U]->rollback(rollbackError)) {
                    restored = false;
                    err += "\nrollback: " + rollbackError;
                }
            }
            if (i != 0U && restored) err += " (previous files restored)";
            return false;
        }
    }
    dirtyScreens.clear();
    return true;
}
