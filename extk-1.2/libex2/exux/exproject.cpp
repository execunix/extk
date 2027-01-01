/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exproject.h"
#include "exproject_p.h"
#include "explat.h"

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <set>
#ifdef WIN32
#include <windows.h>
#elif defined(__linux__)
#include <cerrno>
#include <cstdio>
#include <fcntl.h>
#endif

namespace {

namespace fs = std::filesystem;

bool fail(std::string& err, const std::string& file, int line, const std::string& message) {
    err = (file.empty() ? "<project>" : file) + ":" + std::to_string(std::max(1, line)) + ": error: " + message;
    return false;
}

bool validFileName(const std::string& file) noexcept {
    return !file.empty() && file.find('\0') == std::string::npos && exValidUtf8(file);
}

bool saveDestination(const std::string& file, fs::path& dest, std::string& err) {
    if (!validFileName(file)) return fail(err, file, 1, "invalid file name");
    std::error_code ec;
    const auto path = fs::u8path(file);
    // A dangling link must not be silently replaced by a regular file.
    dest = fs::is_symlink(path, ec) ? fs::canonical(path, ec) : fs::weakly_canonical(path, ec);
    return !ec || fail(err, file, 1, "cannot resolve save destination: " + ec.message());
}

bool attrsAre(const ExXmlNode& node, std::initializer_list<const char*> names,
              const std::string& file, std::string& err) {
    for (const ExXmlAttr& attr : node.attrs) {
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
    return !file.empty() && file.find('\0') == std::string::npos && !ExPath::isAbsolute(file) &&
           file[0] != '\\' && (file.size() < 2U || file[1] != ':');
}

bool parseScreen(const std::string& xml, const std::string& path, ExModel& model, std::string& err) {
    model.path = path;
    if (ExModel::parseString(xml, std::string(ExPath::dirName(path)), model)) return true;
    err = model.report();
    return false;
}

const ExModelNode* explicitWidget(const ExModelNode* node, const std::string& id) {
    if (node == nullptr) return nullptr;
    if (!node->autoId && node->id == id) return node;
    for (const auto& child : node->children) {
        if (const ExModelNode* found = explicitWidget(child.get(), id)) return found;
    }
    return nullptr;
}

bool validLink(const ExProject& project, const ExProjectLink& link, int line, std::string& err,
               const ExProjectModule* changing = nullptr, const ExModel* replacement = nullptr) {
    const ExProjectModule* source = project.module(link.module);
    if (source == nullptr) {
        return fail(err, project.path, line, "unknown link source module '" + link.module + "'");
    }
    const ExModel& model = source == changing ? *replacement : source->model;
    const ExModelNode* widget = explicitWidget(model.root.get(), link.widget);
    if (widget == nullptr) {
        return fail(err, project.path, line, "link source '" + link.module + "." + link.widget +
                    "' needs an explicit widget id in " + source->path);
    }
    const std::string widgetLocation = source->path + ":" + std::to_string(widget->line);
    if (!widget->klass->hasEvent(ExEvent::Click)) {
        return fail(err, project.path, line, "link source '" + link.module + "." + link.widget +
                    "' does not support onClick (" + widgetLocation + ")");
    }
    const auto click = std::find_if(widget->events.begin(), widget->events.end(),
                                    [](const auto& event) { return event.first == ExEvent::Click; });
    if (click != widget->events.end()) {
        return fail(err, project.path, line, "link source '" + link.module + "." + link.widget +
                    "' already has an onClick handler (" + widgetLocation + ")");
    }
    if (link.action == ExProjectLink::Open) {
        const ExProjectModule* target = project.module(link.target);
        if (target == nullptr) {
            return fail(err, project.path, line, "unknown open link target module '" + link.target + "'");
        }
        if (source->kind != ExProjectModule::Window || target->kind != ExProjectModule::Dialog) {
            return fail(err, project.path, line, "open links must connect the Window to a Dialog");
        }
    } else if (source->kind != ExProjectModule::Dialog || !link.target.empty()) {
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
        const auto writer = [&](std::ostream& out) { return bool(out << text); };
        if (!stage(writer, err, allowRollback)) return false;
        if (allowRollback) replacement = text;
        return true;
    }

    template<class Writer>
    bool stage(const Writer& writer, std::string& err, bool allowRollback) {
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
        if (!writer(out)) {
            if (!err.empty()) return false;
            return fail(err, file, 1, "write failed; the original file was not replaced");
        }
        out.close();
        if (!out) return fail(err, file, 1, "write failed; the original file was not replaced");

        const fs::file_status original = fs::symlink_status(dest, ec);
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
        if (exReadTextFile(file, disk) && disk == replacement) {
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

bool exReadTextFile(const std::string& file, std::string& text) {
    if (!validFileName(file)) return false;
    const fs::path path = fs::u8path(file);
    std::error_code ec;
    if (!fs::is_regular_file(path, ec)) return false;
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    text.clear();
    char buffer[8192];
    while (in.read(buffer, sizeof(buffer))) text.append(buffer, sizeof(buffer));
    text.append(buffer, static_cast<size_t>(in.gcount()));
    return in.eof() && !in.bad();
}

bool exSameFile(const std::string& a, const std::string& b) {
    if (!validFileName(a) || !validFileName(b)) return false;
    const fs::path pa = fs::u8path(a), pb = fs::u8path(b);
    std::error_code ec;
    const bool equivalent = fs::equivalent(pa, pb, ec);
    return ec ? pa.lexically_normal() == pb.lexically_normal() : equivalent;
}

bool exWriteTextFile(const std::string& file, const std::string& text, std::string& err) {
    err.clear();
    fs::path dest;
    if (!saveDestination(file, dest, err)) return false;
    StagedWrite write(dest);
    return write.write(text, err, false) && write.commit(err);
}

bool exCreateTextFile(const std::string& file, const std::string& text, std::string& err) {
    return exWriteStagedFile(file, false, [&](std::ostream& out) { return bool(out << text); }, err);
}

bool exWriteStagedFile(const std::string& file, bool overwrite,
                       const std::function<bool(std::ostream&)>& writer, std::string& err) {
    err.clear();
    if (!validFileName(file)) return fail(err, file, 1, "invalid file name");
    if (!writer) return fail(err, file, 1, "no file writer");
    // Keep the last path component intact. Even a newly created symlink is a conflict.
    StagedWrite write(fs::u8path(file));
    std::error_code ec;
    const auto status = fs::symlink_status(write.dest, ec);
    if (ec && ec != std::errc::no_such_file_or_directory)
        return fail(err, file, 1, "cannot inspect save destination: " + ec.message());
    const bool existing = fs::exists(status);
    if (existing && (!overwrite || !fs::is_regular_file(status)))
        return fail(err, file, 1, "destination exists or is not a regular file");
    if (!write.stage(writer, err, false)) return false;
    if (existing) return write.commit(err);
    ec.clear();
#ifdef WIN32
    if (!MoveFileW(write.temp.c_str(), write.dest.c_str())) {
        ec = std::error_code(GetLastError(), std::system_category());
    }
#else
#if defined(__linux__) && defined(RENAME_NOREPLACE)
    if (renameat2(AT_FDCWD, write.temp.c_str(), AT_FDCWD, write.dest.c_str(), RENAME_NOREPLACE) == 0) return true;
    if (errno != ENOSYS && errno != EINVAL && errno != EOPNOTSUPP) ec = std::error_code(errno, std::generic_category());
#endif
    // link() never replaces a file. StagedWrite removes the temporary name.
    if (!ec) fs::create_hard_link(write.temp, write.dest, ec);
#endif
    return !ec || fail(err, file, 1, "cannot create new file: " + ec.message());
}

bool exWriteTextFiles(const std::vector<ExTextFile>& files, std::string& err) {
    std::vector<std::unique_ptr<StagedWrite>> writes;
    for (const auto& [file, text] : files) {
        std::string disk;
        if (exReadTextFile(file, disk) && disk == text) continue;
        fs::path dest;
        if (!saveDestination(file, dest, err)) return false;
        std::unique_ptr<StagedWrite> write(new StagedWrite(dest));
        if (!write->write(text, err)) return false;
        writes.push_back(std::move(write));
    }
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
    return true;
}

const ExProjectModule* ExProject::module(const std::string& id) const noexcept {
    const auto found = std::find_if(modules.begin(), modules.end(),
                                    [&id](const ExProjectModule& m) { return m.id == id; });
    return found == modules.end() ? nullptr : &*found;
}

const ExProjectLink* ExProject::link(const std::string& module, const std::string& widget) const noexcept {
    const auto found = std::find_if(links.begin(), links.end(), [&](const ExProjectLink& l) {
        return l.module == module && l.widget == widget;
    });
    return found == links.end() ? nullptr : &*found;
}

bool ExProject::load(const std::string& file, ExProject& out, std::string& err) {
    std::string xml;
    if (!exReadTextFile(file, xml)) return fail(err, file, 1, "cannot read project file");
    return parse(xml, file, out, err);
}

bool ExProject::parse(const std::string& manifest, const std::string& projectFile, ExProject& out,
                      std::string& err, const ReadModule& read) {
    err.clear();
    if (!projectFile.empty() && !validFileName(projectFile)) return fail(err, projectFile, 1, "invalid file name");
    ExXmlError xmlError;
    const auto root = ExXml::parse(manifest, xmlError);
    if (!root) return fail(err, projectFile, xmlError.line, xmlError.message);
    if (root->name != "Project") {
        return fail(err, projectFile, root->line, "expected a <Project> root, found <" + root->name + ">");
    }
    if (!attrsAre(*root, { "startup", "title" }, projectFile, err)) return false;

    ExProject result;
    result.path = projectFile;
    result.startup = root->attr("startup", "");
    result.title = root->attr("title", "");
    if (!exIsIdentifier(result.startup)) {
        const ExXmlAttr* a = root->findAttr("startup");
        return fail(err, projectFile, a ? a->line : root->line, "<Project> needs a valid startup module id");
    }

    int windows = 0;
    std::vector<const ExXmlNode*> pendingLinks;
    for (const auto& child : root->children) {
        const ExXmlNode& entry = *child;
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

        ExProjectModule m;
        m.kind = entry.name == "Window" ? ExProjectModule::Window : ExProjectModule::Dialog;
        m.id = entry.attr("id", "");
        m.file = entry.attr("file", "");
        if (!exIsIdentifier(m.id)) return fail(err, projectFile, entry.line, "invalid <" + entry.name + "> module id");
        if (result.module(m.id)) return fail(err, projectFile, entry.line, "duplicate module id '" + m.id + "'");
        if (!isRelativeFile(m.file)) {
            return fail(err, projectFile, entry.line, "module '" + m.id + "' needs a relative file path");
        }
        if (m.kind == ExProjectModule::Window && ++windows > 1) {
            return fail(err, projectFile, entry.line, "the project must contain exactly one <Window>");
        }
        m.path = ExPath::join(ExPath::dirName(projectFile), m.file);
        if (exSameFile(m.path, projectFile) ||
            std::any_of(result.modules.begin(), result.modules.end(), [&](const ExProjectModule& existing) {
                return exSameFile(existing.path, m.path);
            })) {
            return fail(err, projectFile, entry.line, "duplicate module file '" + m.file + "'");
        }
        if (!(read ? read(m.file, m.xml) : exReadTextFile(m.path, m.xml))) {
            return fail(err, projectFile, entry.line, "cannot read Screen XML for module '" + m.id + "': " + m.path);
        }
        if (!parseScreen(m.xml, m.path, m.model, err)) return false;
        result.modules.push_back(std::move(m));
    }

    const auto* startup = result.module(result.startup);
    if (windows != 1 || startup == nullptr || startup->kind != ExProjectModule::Window) {
        return fail(err, projectFile, root->line, "startup must name the project's only <Window>");
    }
    if (result.modules.size() < 2U) {
        return fail(err, projectFile, root->line, "the project needs at least one <Dialog>");
    }

    for (const ExXmlNode* entry : pendingLinks) {
        ExProjectLink l;
        l.module = entry->attr("module", "");
        l.widget = entry->attr("widget", "");
        l.target = entry->attr("target", "");
        if (!exIsIdentifier(l.module) || !exIsIdentifier(l.widget)) {
            return fail(err, projectFile, entry->line, "<Link> needs valid module and widget ids");
        }
        if (std::string(entry->attr("event", "")) != "onClick") {
            return fail(err, projectFile, entry->line, "<Link> event must be onClick");
        }
        const std::string action = entry->attr("action", "");
        if (action == "open") {
            l.action = ExProjectLink::Open;
            if (!exIsIdentifier(l.target)) return fail(err, projectFile, entry->line, "open link needs a Dialog target id");
        } else if (action == "close") {
            l.action = ExProjectLink::Close;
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

std::string ExProject::toXml() const {
    auto attr = [](const char* name, const std::string& value) {
        return " " + std::string(name) + "=\"" + ExXml::escape(value) + "\"";
    };
    std::string xml = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<Project" + attr("startup", startup);
    if (!title.empty()) xml += attr("title", title);
    xml += ">\n";
    for (const ExProjectModule& m : modules) {
        xml += m.kind == ExProjectModule::Window ? "  <Window" : "  <Dialog";
        xml += attr("id", m.id) + attr("file", m.file) + "/>\n";
    }
    for (const ExProjectLink& l : links) {
        xml += "  <Link" + attr("module", l.module) + attr("widget", l.widget) + " event=\"onClick\"";
        if (l.action == ExProjectLink::Open) xml += " action=\"open\"" + attr("target", l.target);
        else xml += " action=\"close\"";
        xml += "/>\n";
    }
    return xml + "</Project>\n";
}

bool ExProject::replaceScreen(const std::string& id, const std::string& xml, std::string& err) {
    err.clear();
    const auto change = std::find_if(modules.begin(), modules.end(),
                                     [&id](const ExProjectModule& m) { return m.id == id; });
    if (change == modules.end()) return fail(err, path, 1, "unknown module '" + id + "'");
    if (change->xml != xml) {
        ExModel model;
        if (!parseScreen(xml, change->path, model, err)) return false;
        for (const ExProjectLink& l : links) {
            if (!validLink(*this, l, 1, err, &*change, &model)) return false;
        }
        change->xml = xml;
        change->model = std::move(model);
    }
    dirtyScreens.insert(id);
    return true;
}

bool ExProject::setLink(const std::string& source, const std::string& widget, const std::string& action,
                        const std::string& target, std::string& err) {
    err.clear();
    if (!exIsIdentifier(source) || !exIsIdentifier(widget)) {
        return fail(err, path, 1, "link needs valid module and widget ids");
    }
    const auto found = std::find_if(links.begin(), links.end(), [&](const ExProjectLink& l) {
        return l.module == source && l.widget == widget;
    });
    if (action.empty()) {
        if (!target.empty()) return fail(err, path, 1, "removing a link cannot specify a target");
        if (module(source) == nullptr) return fail(err, path, 1, "unknown link source module '" + source + "'");
        if (found != links.end()) links.erase(found);
        return true;
    }
    ExProjectLink l;
    l.module = source;
    l.widget = widget;
    l.target = target;
    if (action == "open") {
        l.action = ExProjectLink::Open;
        if (!exIsIdentifier(target)) return fail(err, path, 1, "open link needs a Dialog target id");
    } else if (action == "close") {
        l.action = ExProjectLink::Close;
    } else {
        return fail(err, path, 1, "link action must be open or close");
    }
    if (!validLink(*this, l, 1, err)) return false;
    if (found == links.end()) links.push_back(std::move(l));
    else *found = std::move(l);
    return true;
}

bool ExProject::save(std::string& err) const {
    err.clear();
    if (path.empty()) return fail(err, path, 1, "no project file name");
    std::vector<ExTextFile> files;
    for (const ExProjectModule& m : modules) {
        // A link may have been redirected since parse(). Never replace another
        // screen or the manifest through a newly aliased save destination.
        const bool dirty = dirtyScreens.count(m.id) != 0U;
        if (exSameFile(m.path, path) || (dirty && std::any_of(modules.begin(), modules.end(),
                [&](const ExProjectModule& other) { return &other != &m && exSameFile(other.path, m.path); }))) {
            return fail(err, path, 1, "duplicate module file '" + m.file + "'");
        }
        if (dirty) files.push_back({m.path, m.xml});
    }
    files.push_back({path, toXml()});
    if (!exWriteTextFiles(files, err)) return false;
    dirtyScreens.clear();
    return true;
}
