# appkodi · the extk media center

[한국어](README.md)

appkodi is a Linux media player built with `libex2` and `libexux`.
Screen navigation and media browsing follow Kodi conventions, and the default XML skin takes its
cues from Winamp Classic.
The 1280×720 layout combines a dark metal panel, a green LCD, playback controls that resemble
physical buttons, and a playlist.
appkodi supports keyboard and mouse input and uses no Winamp assets or `.wsz` files.
[Kodi](https://kodi.tv) ·
[Winamp Desktop Help](https://support.winamp.com/winamp-desktop-player-for-windows)

| Playback in Night mode (default) | Playback in Day mode |
|---|---|
| ![Night theme playback screen](doc/nowplaying.png) | ![Day theme playback screen](doc/nowplaying-day.png) |

| Home | Media Browser |
|---|---|
| ![Home Screen](doc/home.png) | ![Media Browser](doc/media.png) |
| **Slideshow** | **Settings** |
| ![Slideshow](doc/slideshow.png) | ![Settings](doc/settings.png) |

## How appkodi maps to Kodi

| Kodi | appkodi |
|---|---|
| Skin XML (`Home.xml`, `MyMusicNav.xml`, …) | `ExDoc` loads the libexux UI documents in `skin/*.xml` at startup. Restart appkodi to apply XML edits without recompiling. |
| Window manager (window IDs and back stack) | `App` manages the navigation stack with `activate()`, `goHome()`, and `back()`, handles global key bindings, and shows toast notifications. |
| Home menu and Recently Added widget | `HomeWindow` provides Video, Music, Photos, Files, Settings, and Exit, plus recent media, a clock, and a Now Playing bar. |
| File view and media sources (`sources.xml`) | `MediaWindow` browses sources, folders, and files, filters by type, sorts by name, date, or size, and displays cover art. |
| Player core and external players (`playercorefactory.xml`) | `Player` tries mpv, ffplay, and GStreamer (`gst-launch-1.0 playbin`) in order or runs a custom command. |
| Playlist, repeat, shuffle, and on-screen display | `NowPlayingWindow` shows the progress bar, previous, pause, stop, and next controls, and the playlist. |
| Photo slideshow | `SlideshowWindow` displays PNG, baseline JPEG, and BMP images, the first frame of a GIF, and the first page of a Classic TIFF file. |
| `guisettings.xml` | `$XDG_CONFIG_HOME/appkodi/appkodi.ini` or `~/.config/appkodi/appkodi.ini` if `XDG_CONFIG_HOME` is unset |

## Build and run

On x86-64 Linux, run these commands from the repository root.
Specify `appkodi` explicitly as the `make` target.
Both configurations draw the skin and widgets with EXGL.
The default build (`CONF_CAIRO=y`) saves snapshots with Cairo.
Run `make CONF_CAIRO=n CONF_X11=y appkodi` from `extk-1.2/` to save PNG files with
[ExHost::renderPng()](../libex2/exux/exhost.cpp).

```sh
cd extk-1.2
make CONF_X11=y -j"$(nproc)" appkodi      # Build the application for an X11 window
out/dbg/appkodi_x11_x64_a.bin --skin appkodi/skin

make -C appkodi CONF_X11=y test           # Regression tests for snapshots, keys, the player, and invalid skins
make CONF_X11=n -j"$(nproc)" appkodi      # Build for headless testing
make -C appkodi CONF_X11=n test
```

```
appkodi [--skin DIR] [--config FILE] [--snapshot DIR]
appkodi --check-skin DIR
  --skin DIR       Skin document directory (home.xml, media.xml, ...)
  --config FILE    Configuration file (see the table above for the default path)
  --snapshot DIR   Render every screen to DIR/*.png without a display or player process, then exit
  --check-skin DIR Check the skin structure and event bindings required by appkodi without a display or settings
```

- The `make CONF_X11=n appkodi` build supports `--snapshot` and `--check-skin`.
- Snapshots require a playlist of playable tracks and photos that appkodi can decode.
  To use sample media, run `make -C appkodi CONF_X11=y snapshot`.
  appkodi creates the output directory automatically and returns an error if it cannot prepare a
  screen.
- The skin loads NanumGothic from the relative path `../../appdemo/res/font/`.
  Update the font path if you move the skin directory.

## Day and night themes

Press `S` to open Settings and click the **Screen theme** switch.
To use the keyboard, select Screen theme with `↑` or `↓`, then press `←` for Night, `→` for Day, or
`Enter` to toggle.
**Night**, the default, keeps the graphite console and lime-green LCD.
**Day** uses bright silver panels, dark text, and green accents.
Photos and album art keep their original colors.

Switching themes takes effect immediately and preserves playback and the current selection.
appkodi saves `theme=night` or `theme=day` in the configuration file for subsequent runs and
`--snapshot`.
Restoring the defaults resets the theme to Night.

## Controls

The **Home** icon at the top left clears the navigation history and takes you directly home.
The **Back** arrow on other screens steps back one screen at a time.
In the media browser, `Backspace` opens the parent folder independently of screen history.
Both buttons preserve playback and the queue.
The navigation buttons remain available even when you hide photo information in a slideshow.

| Key | Behavior |
|---|---|
| `↑` `↓` `PageUp` `PageDown` `Home` `End` | Navigate the list. The arrow keys wrap at either end. The other keys move to page or list boundaries. |
| `Enter` | Open the selected folder, play a file, or view a photo. |
| `Backspace` | Open the parent folder or return to the previous screen from the source list. |
| `Esc`, right-click | Return to the previous screen. |
| `Space`, `P` | Pause or resume playback. |
| `X` | Stop |
| `.` / `,` | Play the next or previous track. After at least 3 seconds of playback, `,` restarts the current track. |
| `Tab` | Open the playback screen. |
| `+` / `-` | Adjust the volume for the next track. |
| `S` | Settings |
| `Q` | Queue the selected audio or video file in the media browser. For a folder, queue only audio and video files directly inside it that match the current filter. |
| `◀` `▶` | Move focus between the home menu and recent items, change the browser sort order, switch tracks or slides, or adjust a setting. |
| `↑` `↓` `Enter`, `R` / `D` | In Settings, change a value or run the selected action. `R` reloads the library. `D` restores defaults and keeps media sources. |
| `I`, `Enter` | Show or hide photo information in the slideshow. |
| Mouse wheel | Scroll a list or change slides. |

Starting music in the media browser keeps the list open and shows the Now Playing bar at the bottom.
Playing a recent item from Home or a video from the media browser opens the playback screen.
The external player displays video in its own window.

## Configuration file

appkodi creates the configuration file with default values on first launch.
Quit appkodi before editing the source paths in this file.
Put comments on separate lines starting with `#` or `;`.
The parser does not support comments after a value.

```ini
# auto | mpv | ffplay | gstreamer | custom
player=auto
player.custom=mpv --fs {file}
volume=80
slideshow=5
hidden=0
repeat=0
shuffle=0
theme=night
# 0 name, 1 date, 2 size
sort=0
# Separate multiple sources with semicolons
source.video=~/Videos;/media/usb/movies
source.music=~/Music
source.pictures=~/Pictures
```

- **Media types by extension** · Video
  `mp4 m4v mkv avi mov webm mpg mpeg ts m2ts wmv flv ogv 3gp vob`, music
  `mp3 flac wav ogg oga m4a aac opus wma ape aiff mka`, and photos `jpg jpeg png bmp gif tif tiff`.
  [ExImage](../docs/refdoc/en/api/ExImage.md#load) reads only the first frame of GIF87a and GIF89a
  files and the first page of Classic TIFF files.
  The slideshow advances from file to file.
  Photo information shows the width and height of the first TIFF page.
  Set `CONF_IMM_GIF=n` to exclude GIF files or `CONF_IMM_TIFF=n` to exclude TIFF files from
  photo classification and cover searches.
  Both options default to `y` and work independently of `CONF_CAIRO`.
  Convert progressive JPEG files to PNG or baseline JPEG even if their extension lets them appear in
  the list.
- **Cover art** · In the media file's folder, appkodi first checks for `.jpg` and `.png` files
  named `folder`, `cover`, `front`, or `poster`.
  If none are present, appkodi searches for `.gif`, `.tif`, then `.tiff` files.
  For each extension, it checks `folder`, `cover`, `front`, `poster`, `Folder`, and `Cover`
  in that order.
- **Recently added** · appkodi scans up to four levels and 5,000 items per source and shows the 30
  most recently modified items.
  Select Reload library in Settings to refresh the list.

## Source layout

During [normal startup](src/main.cpp), [ExHost::runGui()](../docs/refdoc/en/api/ExHost.md#rungui)
starts the GUI thread, which opens the window and handles input and playback status.
`--snapshot` and `--check-skin` run on the main thread without a separate GUI thread.

| File | Description |
|---|---|
| `src/main.cpp` | Command-line arguments, the `ExHost` window, and input callbacks |
| `src/gui.h/.cpp` | `GuiWindow` loads skins and binds handlers. `App` manages the screen stack, key bindings, toast notifications, dynamic images, and snapshots. Shared helpers handle tasks such as truncating text with an ellipsis. |
| `src/windows.h/.cpp` | Home, media, playback, slideshow, and settings screens |
| `src/player.h/.cpp` | External player processes, playlists, repeat, and shuffle |
| `src/library.h/.cpp` | Directory listings, file types by extension, natural sorting, recent items, cover art lookup, WAV duration, and image dimensions |
| `src/settings.h/.cpp` | Reads and writes the INI file |
| `skin/*.xml` | Screen definitions for editing and previewing in extkbldr |
| `skin/day.palette` | Maps the night colors in the screen XML to day colors |
| `test/mkmedia.py` | Generates sample WAV files, PNG images, cover art, and empty video files |
| `test/snapshot.sh` | Renders all screens as PNG images with the sample library |
| `test/selftest.cpp` | Tests keyboard input, playback, stopping, errors, shuffle, queue operations, and settings changes with a real child process |
| `test/check_cli.py` | Checks skin requirements and tests the snapshot command line for regressions |

### Editing a skin

[`Gui::fit()`](src/gui.cpp) shortens long labels and list items at grapheme boundaries.
It measures the prefix together with the ellipsis to keep the result within the available width.
If even the ellipsis is too wide, the function returns an empty string.

Skins are libexux XML documents.
Edit them directly in extkbldr.
On x86-64 Linux, build appkodi for X11 as shown above, then run these commands from `extk-1.2/`.

```sh
make CONF_X11=y extkbldr
out/dbg/extkbldr_x11_x64_a.bin appkodi/skin/media.xml          # GUI builder
out/dbg/extkbldr_x11_x64_a.bin preview appkodi/skin/home.xml   # Reload on save
for file in appkodi/skin/*.xml; do
    out/dbg/extkbldr_x11_x64_a.bin check "$file" || break       # Validate one document at a time
done
out/dbg/appkodi_x11_x64_a.bin --check-skin appkodi/skin         # Check required widgets and events
```

`extkbldr check` validates a standard UI document.
`--check-skin` also verifies the widget IDs, types, events, and handler bindings that appkodi
requires.
For example, `tabSort` must be a `TabBar` with `onChange="sortChanged"`.
[GuiWindow::bind()](src/gui.cpp) verifies this name and binds the callback to `ExEvent::Change`.
The callback receives the sending widget as an `ExBasic&`.

In [media.xml](skin/media.xml), both `<Image id="imgThumb">` and `<Label>` create an `ExLabel`.
The [screen code](src/windows.cpp) finds the widget with `req<ExLabel>("imgThumb")` and sets the
thumbnail with `setSrc()`.
`<Button>` creates an `ExXmlButton`, which derives directly from `ExBasic`.

You can change the colors, fonts, and text.
Keyboard focus in Settings follows rows starting at `y=8` and spaced 72 px apart.

Specify night colors in the XML.
Each `#RRGGBB #RRGGBB` pair in `day.palette` maps a night color to its day equivalent.
A `;` starts a comment.
Unmapped colors and existing alpha values stay unchanged.
To use a palette, declare a `Switch` named `swTheme` with `onChange="themeChanged"` and a `Label`
named `lblTheme` in `settings.xml`.
`extkbldr preview` shows the night colors from the XML.
Check the day colors in appkodi.
If a custom skin omits the palette, appkodi keeps the original colors and disables theme switching.

For top navigation, declare both `btnNavHome` and `btnNavBack` as `Button` widgets and bind
`onClick="navHomeClicked"` and `onClick="navBackClicked"`, respectively.
Existing custom skins that omit both buttons still support keyboard navigation.
The default skin uses `MaterialIcons-Regular.ttf` from the repository.
If the font is missing, appkodi displays `홈` and `←` instead.

Declare the same fonts in every skin document because `ExDoc::build()` reloads shared resources
(`ExRes`) for each document.
After loading all documents, appkodi registers the thumbnail, cover, and slide images (`thumb`,
`cover`, and `slide`).

## Playback and limitations

- **External player** · Each external player runs in its own process group.
  appkodi pauses and resumes playback with `SIGSTOP` and `SIGCONT`.
  When stopping or switching tracks, appkodi asks the group to exit and uses a timer for cleanup so
  the GUI stays responsive.
  If the group is still running after about 0.5 seconds, appkodi sends `SIGKILL`.
  When the player exits with code 0, appkodi plays the next track if available or stops at the end
  of the list.
  appkodi reports playback failures as errors.
- **Queue and shuffle** · Adding a folder updates the queue in one operation.
  Shuffle plays each item once per cycle and stops after the last item if repeat is off.
- **Playback position** · appkodi measures elapsed time with a clock, excluding pauses, because it
  does not query the player.
  appkodi reads the total duration from WAV headers and displays `--:--` for other formats.
- **Seeking and live volume changes are unsupported.** appkodi passes the volume to mpv, ffplay, or
  GStreamer when the next track starts.
  appkodi does not append a volume argument to custom commands.
- **Video** · The external player decodes video and displays it in its own window.
  libex2 does not decode the video.
- **Windows** · Process management relies on POSIX APIs (`posix_spawn`, `waitid`, and signals), so
  appkodi has no Visual Studio project.

## Screen updates and testing

appkodi loads skins at startup.
Switching screens requires neither reloading the XML nor waiting for the 500 ms playback display
update.
When building the initial media list, the UI thread scans directories, sorts entries, and
measures text.
The same thread decodes new cover images and photos.
Slow operations delay the first frame of a transition.

On Linux with X11, libexux first copies the updated region to an off-screen Pixmap, then transfers
it to the window in one operation.
This prevents the previous screen from lingering at the bottom of the window during transitions.
List and image preparation remain synchronous.
See the [libexux test guide](../libex2/exux/README.en.md#building-and-testing) for details on
verifying transfers to a real window.

Both builds support running `test` without a display.
Generating samples and running CLI checks require Python 3.
The tests cover invalid skins, saved themes, playback state during navigation, and snapshot
failures.
On Linux with X11, the keyboard and mouse checks ran during WAV playback with GStreamer `fakesink`.
The checks excluded physical audio output, mpv, and ffplay.
