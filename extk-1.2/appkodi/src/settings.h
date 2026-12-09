/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __appkodi_settings_h__
#define __appkodi_settings_h__

#include "library.h"

#include <string>
#include <vector>

// Settings - persisted in an ini file (key=value), like Kodi's guisettings.xml + sources.xml.
//
//   player=auto              auto | mpv | ffplay | gstreamer | custom
//   player.custom=mpv --fs {file}
//   volume=80                0..100, given to the player when a track starts
//   slideshow=5              seconds per picture
//   hidden=0                 show hidden files
//   repeat=0 / shuffle=0     playlist modes
//   sort=0                   0 name, 1 date, 2 size
//   theme=night              night | day
//   source.video=~/Videos;/media/usb/movies     sources, ';' separated
//   source.music=~/Music
//   source.pictures=~/Pictures
//
enum class PlayerChoice : int { Auto = 0, Mpv, Ffplay, GStreamer, Custom, Max };
enum class SkinTheme { Night, Day };

struct Settings {
    std::string  path;                 // ini file
    PlayerChoice player = PlayerChoice::Auto;
    std::string  customCommand;        // {file} is replaced by the media path
    int32        volume = 80;
    int32        slideshowSec = 5;
    bool         showHidden = false;
    bool         repeat = false;
    bool         shuffle = false;
    SortMode     sort = SortMode::Name;
    SkinTheme    theme = SkinTheme::Night;
    std::vector<std::string> sources[3]; // MediaKind::Video, Music, Pictures (absolute)

    void setDefaults();
    bool load(const std::string& file);  // missing file: defaults, returns false
    bool save(std::string& err) const;   // creates the directory
    const std::vector<std::string>& sourcesOf(MediaKind kind) const;
    std::vector<std::string> allSources() const; // Files window: every source, no duplicates

    static std::string defaultPath();    // $XDG_CONFIG_HOME/appkodi/appkodi.ini
    static const char* playerName(PlayerChoice c);
};

#endif//__appkodi_settings_h__
