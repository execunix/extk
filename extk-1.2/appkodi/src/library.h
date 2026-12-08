/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __appkodi_library_h__
#define __appkodi_library_h__

#include <ex.h>

#include <string>
#include <vector>

// Library - media sources, directory listing and media classification.
//
// Like Kodi's file mode: each media window (video, music, pictures) browses its own sources and
// lists only the files of its kind; the Files window lists every source and every file.

enum class MediaKind : int { Video = 0, Music, Pictures, Files, Max };

enum class EntryType : int {
    Parent,     // ".." (go up)
    Source,     // a configured source root
    Folder,
    Video,
    Music,
    Picture,
    Other,
};

enum class SortMode : int { Name = 0, Date, Size };

struct MediaEntry {
    EntryType   type = EntryType::Other;
    std::string name;       // display name (file name)
    std::string path;       // absolute path
    int64       size = 0;   // bytes
    int64       mtime = 0;  // seconds since the epoch

    bool isPlayable() const { return type == EntryType::Video || type == EntryType::Music; }
    bool isContainer() const {
        return type == EntryType::Parent || type == EntryType::Source || type == EntryType::Folder;
    }
};

namespace Library {

EntryType classify(const std::string& path);           // by file extension
bool accepts(MediaKind kind, EntryType type);          // a file of 'type' is listed in 'kind'
const char* kindTitle(MediaKind kind);                 // "동영상"
const char* typeName(EntryType type);                  // "음악 파일"

// Directory entries: folders first, then the files the window shows. false: cannot open.
bool listDir(const std::string& dir, MediaKind kind, bool showHidden, std::vector<MediaEntry>& out,
             std::string& err);
void sort(std::vector<MediaEntry>& items, SortMode mode); // parent/source rows stay on top

// Newest files of 'kind' below the roots (bounded walk: depth and entry count).
std::vector<MediaEntry> recent(const std::vector<std::string>& roots, MediaKind kind, bool showHidden,
                               size_t max);

std::string findCover(const std::string& dir);         // folder.jpg, cover.png, ... or ""
int64 wavDurationMs(const std::string& path);           // -1 when unknown
bool imageSize(const std::string& path, int32& w, int32& h); // PNG/JPEG/GIF/BMP header only

std::string expandHome(const std::string& path);       // "~/Music" -> "/home/u/Music"
std::string displayPath(const std::string& path);      // "/home/u/Music" -> "~/Music"
std::string parentDir(const std::string& path);
std::string formatSize(int64 bytes);
std::string formatTime(int64 ms);                      // "3:07", "1:02:03"
std::string formatDate(int64 sec);                     // "2026-12-09 14:30"

} // namespace Library

#endif//__appkodi_library_h__
