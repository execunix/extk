/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "textsession.h"
#include "workfiles.h"
#include <exproject.h>

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <utility>

#ifdef WIN32
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace {
namespace fs = std::filesystem;
using Tab = TextSession::Tab;
constexpr size_t recentLimit = 10;
constexpr char signature[] = "EXTK-SESSION-1";

fs::path stateHome() {
#ifdef WIN32
    const auto* const path = _wgetenv(L"LOCALAPPDATA");
    return path ? fs::path(path) : fs::path();
#else
    if (const auto* dir = std::getenv("XDG_STATE_HOME"); dir && *dir == '/') return fs::path(dir);
    if (const auto* home = std::getenv("HOME"); home && *home == '/') return fs::path(home) / ".local/state";
    return {};
#endif
}

// The lock is held across atomic replacements of the checkpoint. It is
// released by the OS even when a process exits without running destructors.
struct Lease {
    fs::path dir;
#ifdef WIN32
    HANDLE handle = INVALID_HANDLE_VALUE;
    bool acquire() {
        handle = CreateFileW((dir / "lock").c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr,
                             OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        return handle != INVALID_HANDLE_VALUE;
    }
    ~Lease() { if (handle != INVALID_HANDLE_VALUE) CloseHandle(handle); }
#else
    int fd = -1;
    bool acquire() {
        fd = open((dir / "lock").c_str(), O_CREAT | O_RDWR | O_CLOEXEC | O_NOFOLLOW, 0600);
        return fd >= 0 && flock(fd, LOCK_EX | LOCK_NB) == 0;
    }
    ~Lease() { if (fd >= 0) ::close(fd); }
#endif
    explicit Lease(fs::path path) : dir(std::move(path)) {}
    Lease(const Lease&) = delete;
    Lease& operator=(const Lease&) = delete;
    fs::path file() const { return dir / "tabs"; }
};

void discard(std::unique_ptr<Lease>& lease) {
    if (!lease) return;
    std::error_code ec;
    const auto dir = lease->dir;
    fs::remove(lease->file(), ec);
    lease.reset();
    fs::remove(dir / "lock", ec);
    fs::remove(dir, ec);
}

std::string record(const Tab& tab) {
    const auto& v = tab.view;
    const auto& doc = *tab.doc;
    if (!doc.isDirty() && doc.path().empty()) return {};
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << (doc.isDirty() ? 'D' : 'C') << ' ' << v.cursor.anchor << ' ' << v.cursor.caret
        << ' ' << v.top << ' ' << v.sub << ' ' << v.left << ' ' << v.trailing << ' ';
    if (doc.isDirty()) out << doc.text().size();
    else out << std::quoted(fs::absolute(fs::u8path(doc.path())).u8string()) << ' ' << std::quoted(doc.encoding());
    return out.str() + '\n';
}

bool readSession(const fs::path& file, std::vector<Tab>& tabs) {
    std::ifstream in(file, std::ios::binary);
    in.imbue(std::locale::classic());
    std::string header;
    if (!std::getline(in, header) || in.eof() || header != signature) return false;
    // Read quoted paths directly from the stream. POSIX filenames may
    // include a line break, and a draft need not end with one.
    while (in.peek() != EOF) {
        char kind;
        ExTextEditor::View v;
        if (!(in >> kind >> v.cursor.anchor >> v.cursor.caret >> v.top >> v.sub >> v.left >> v.trailing)) return false;
        auto doc = std::make_shared<ExTextDocument>();
        doc->setByteLimit(textFileLimit);
        if (kind == 'D') {
            size_t bytes;
            if (!(in >> bytes) || in.get() != '\n' || bytes > textFileLimit) return false;
            std::string text(bytes, '\0');
            if (!in.read(text.data(), bytes) || !doc->restoreDraft(std::move(text))) return false;
        } else if (kind == 'C') {
            std::string path, codec, err;
            if (!(in >> std::quoted(path) >> std::quoted(codec)) || in.get() != '\n' ||
                !fs::u8path(path).is_absolute()) return false;
            if (!doc->loadFile(path, err, codec)) continue;
        } else {
            return false;
        }
        tabs.push_back({std::move(doc), v});
    }
    return in.eof() && !in.bad();
}
} // namespace

struct TextSession::Data {
    struct Stamp {
        std::weak_ptr<ExTextDocument> doc;
        uint64 revision;
        std::string header;
    };
    fs::path root;
    std::unique_ptr<Lease> active, recovered;
    std::vector<Stamp> stamps;

    bool prepare(std::string& err) {
        err.clear();
        if (!root.empty()) return true;
        const auto home = stateHome();
        if (!home.is_absolute()) {
            err = "No user state directory for text recovery";
            return false;
        }
        const auto dir = home / "extkbldr" / "sessions";
        fs::create_directories(dir.parent_path());
#ifdef WIN32
        fs::create_directory(dir);
        if (fs::is_symlink(fs::symlink_status(dir))) {
#else
        if (mkdir(dir.c_str(), 0700) != 0 && errno != EEXIST) {
            err = "Cannot create text recovery directory";
            return false;
        }
        struct stat st{};
        if (lstat(dir.c_str(), &st) || !S_ISDIR(st.st_mode) || st.st_uid != geteuid() || (st.st_mode & 0077)) {
#endif
            err = "Unsafe text recovery directory";
            return false;
        }
        root = dir;
        return true;
    }

    bool start(std::string& err) {
        if (active) return true;
        const auto time = std::chrono::steady_clock::now().time_since_epoch().count();
        for (unsigned i = 0; i < 64; ++i) {
            auto lease = std::make_unique<Lease>(root / ("run-" + std::to_string(time) + "-" + std::to_string(i)));
            if (!fs::create_directory(lease->dir)) continue;
            if (!lease->acquire()) break;
            active = std::move(lease);
            return true;
        }
        err = "Cannot lock a new text recovery session";
        return false;
    }
};

TextSession::TextSession() : data(std::make_unique<Data>()) {}
TextSession::~TextSession() = default;

bool TextSession::checkpoint(const std::vector<Tab>& tabs, std::string& err) try {
    if (!data->prepare(err)) return false;
    std::vector<Data::Stamp> stamps;
    bool unchanged = data->active && !data->recovered && data->stamps.size() == tabs.size();
    for (const auto& tab : tabs) {
        if (!tab.doc || tab.doc->text().size() > textFileLimit) {
            err = "Invalid or oversized recovery document";
            return false;
        }
        const auto index = stamps.size();
        stamps.push_back({tab.doc, tab.doc->revision(), record(tab)});
        if (unchanged) {
            const auto& old = data->stamps[index];
            unchanged = old.doc.lock() == tab.doc && old.revision == tab.doc->revision() &&
                        old.header == stamps.back().header;
        }
    }
    if (unchanged) return true;

    std::string bytes = std::string(signature) + '\n';
    for (size_t i = 0; i < tabs.size(); ++i) {
        bytes += stamps[i].header;
        if (tabs[i].doc->isDirty()) bytes += tabs[i].doc->text();
    }
    if (!data->start(err) || !exWriteTextFile(data->active->file().u8string(), bytes, err)) return false;
    data->stamps.swap(stamps);
    // A second crash during recovery must leave at least one complete copy.
    discard(data->recovered);
    return true;
} catch (const fs::filesystem_error& e) {
    err = e.what();
    return false;
}

bool TextSession::restore(std::vector<Tab>& tabs, std::string& err) try {
    if (!data->prepare(err)) return false;
    std::vector<std::pair<fs::file_time_type, fs::path>> sessions;
    for (const auto& entry : fs::directory_iterator(data->root)) {
        if (entry.path().filename().u8string().find("run-") != 0 ||
            !fs::is_directory(entry.symlink_status())) continue;
        std::error_code ec;
        const auto file = entry.path() / "tabs";
        if (!fs::is_regular_file(fs::symlink_status(file, ec))) continue;
        const auto time = fs::last_write_time(file, ec);
        if (!ec) sessions.emplace_back(time, entry.path());
    }
    std::sort(sessions.rbegin(), sessions.rend());
    for (const auto& pair : sessions) {
        auto lease = std::make_unique<Lease>(pair.second);
        if (!lease->acquire()) continue;
        std::vector<Tab> result;
        if (!readSession(lease->file(), result)) {
            err = "Cannot read text recovery session";
            return false;
        }
        data->recovered = std::move(lease);
        tabs.swap(result);
        return true;
    }
    const auto last = data->root / "last";
    std::vector<Tab> result;
    if (fs::exists(last) && !readSession(last, result)) {
        err = "Cannot read the last text session";
        return false;
    }
    tabs.swap(result);
    return true;
} catch (const fs::filesystem_error& e) {
    err = e.what();
    return false;
}

std::vector<std::pair<std::string, std::string>> TextSession::recent() const try {
    std::string err;
    if (!data->prepare(err)) return {};
    const auto file = data->root / "recent";
    if (!fs::is_regular_file(fs::symlink_status(file)) || fs::file_size(file) > 1024U * 1024U) return {};
    std::ifstream in(file, std::ios::binary);
    std::vector<std::pair<std::string, std::string>> entries;
    std::string path, codec;
    while (entries.size() < recentLimit && in >> std::quoted(path) >> std::quoted(codec)) {
        if (fs::u8path(path).is_absolute()) entries.emplace_back(path, codec);
    }
    return entries;
} catch (const fs::filesystem_error&) {
    return {};
}

void TextSession::remember(const std::string& path, const std::string& encoding) try {
    std::string err;
    if (path.empty() || !data->prepare(err)) return;
    Lease lease(data->root);
    if (!lease.acquire()) return;
    const auto file = fs::absolute(fs::u8path(path)).lexically_normal();
    std::ostringstream out;
    out << std::quoted(file.u8string()) << ' ' << std::quoted(encoding) << '\n';
    size_t count = 1;
    for (const auto& entry : recent()) {
        const auto other = fs::u8path(entry.first);
        std::error_code ec;
        if (other == file || fs::equivalent(file, other, ec)) continue;
        out << std::quoted(entry.first) << ' ' << std::quoted(entry.second) << '\n';
        if (++count == recentLimit) break;
    }
    (void)exWriteTextFile((data->root / "recent").u8string(), out.str(), err);
} catch (const fs::filesystem_error&) {
    // File history is optional. A failure must not interrupt opening or saving.
}

void TextSession::close() {
    if (data->active) {
        std::string clean = std::string(signature) + '\n', err;
        for (const auto& stamp : data->stamps)
            if (!stamp.header.empty() && stamp.header.front() == 'C') clean += stamp.header;
        if (clean.size() > std::char_traits<char>::length(signature) + 1)
            (void)exWriteTextFile((data->root / "last").u8string(), clean, err);
        discard(data->active);
        data->stamps.clear();
    }
    discard(data->recovered);
}
