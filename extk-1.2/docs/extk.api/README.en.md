# EXTK.API documentation

[한국어](README.md)

Read the [API reference](../refdoc/en/api/README.md) and the [30 articles introducing the embedded GUI toolkit](intro/en/README.md) in Markdown. Articles [29 (API reference)](intro/en/ref-api.md) and [30 (Application examples)](intro/en/ref-app.md) link to both language versions of each manual.

For **console** communication with a device, start with [libec2](intro/en/libec2-01.md) and [appcore](intro/en/appcore-01.md) to see how to exchange data and check the results. For **user experience (UX)**, follow a button press from input to screen update in [libex2](intro/en/libex2-01.md) and [appdemo](intro/en/appdemo-01.md). [appdemo2](intro/en/appdemo2-01.md) also uses buttons, list views, and layouts from [libexux](../../libex2/exux/exux2.h).

| Topic | English | Korean |
|---|---|---|
| Integrated design | [Library and widget design](../devnote/en/22_Integrated_Design.md) | [라이브러리와 위젯 구조](../devnote/22_Integrated_Design.md) |
| APIs and examples | [API index](../refdoc/en/api/README.md) · [Class hierarchy](../refdoc/en/api/ClassHierarchy.md) | [API index](../refdoc/ko/api/README.md) · [Class hierarchy](../refdoc/ko/api/ClassHierarchy.md) |
| Buttons and groups | [ExButton](../refdoc/en/api/ExButton.md) · [ExButtonGroup](../refdoc/en/api/ExButtonGroup.md) | [ExButton](../refdoc/ko/api/ExButton.md) · [ExButtonGroup](../refdoc/ko/api/ExButtonGroup.md) |
| Console communication tests | [appcore](../refdoc/en/app/appcore.md) · [Development overview](intro/en/appcore-01.md) | [appcore](../refdoc/ko/app/appcore.md) · [Development overview](intro/appcore-01.md) |
| UX examples and games | [appdemo](../refdoc/en/app/appdemo.md) · [appdemo2](../refdoc/en/app/appdemo2.md) · [apptetris](../refdoc/en/app/apptetris.md) | [appdemo](../refdoc/ko/app/appdemo.md) · [appdemo2](../refdoc/ko/app/appdemo2.md) · [apptetris](../refdoc/ko/app/apptetris.md) |
| Multichannel video monitor | [appcai](../refdoc/en/app/appcai.md) | [appcai](../refdoc/ko/app/appcai.md) |
| XML screen editor | [extkbldr](../refdoc/en/app/extkbldr.md) | [extkbldr](../refdoc/ko/app/extkbldr.md) |

[Building and using libexux](../../libex2/exux/README.en.md) · [Change log](../refdoc/libexux.en.md) · [Builder widgets](../../extkbldr/WIDGETS.md)

## Read the code alongside the examples

| Behavior to check | Tutorial | Related API |
| --- | --- | --- |
| Position and stacking order of a button inside its parent | [Widget tree and layout](intro/en/appdemo2-04.md) | [getRect](../refdoc/en/api/ExWidget.md#getrect) · [getBox](../refdoc/en/api/ExWidget.md#getbox) · [destroy](../refdoc/en/api/ExWidget.md#destroy) |
| Reading image dimensions before drawing | [Resources and timers](intro/en/appdemo2-07.md) | [ExImage::load](../refdoc/en/api/ExImage.md#load) · [ExTimer::start](../refdoc/en/api/ExTimer.md#start) |
| Entering a Korean name, then saving or canceling | [Modal popups](intro/en/appdemo2-08.md) | [Field validation](../refdoc/en/api/ExTextField.md#commit) · [Hangul and NFC](../refdoc/en/api/ExTextLayout.md#check-hangul-and-nfc) |
| Replaying input and checking screen updates | [Commands and input automation](intro/en/appdemo2-09.md) · [Testing behavior](intro/en/appdemo2-11.md) | [appdemo2 commands](../refdoc/en/app/appdemo2.md#controls) · [Rendering](../refdoc/en/api/ExWindow.md#render) |

See [Text layout by build environment](../refdoc/en/app/README.md#text-layout-by-build-environment)
for ICU and FreeType settings.
Common widgets and `appdemo2` use HanShape in `libexux` to position glyphs for supported FreeType
fonts.
Visual Studio 2022 and 2026 use the ICU library built into Windows by default.
See [Build and run on Windows](../refdoc/en/app/appdemo2.md#build-and-run-on-windows) to select
an external ICU installation.

## Build and run on Linux

On x86-64 Linux, install a C++17 compiler, GNU Make, `pkg-config`, and the development packages for X11, Cairo, FreeType, libpng, libjpeg, and ICU. Run these commands from `extk-1.2/` in an X11 session.

```sh
make CONF_X11=y -j"$(nproc)" appdemo appdemo2 apptetris
make CONF_X11=y -j"$(nproc)" extkbldr
(cd appdemo2 && ../out/dbg/appdemo2_x11_x64_a.bin)
```

`appdemo` uses EXGL by default. Run `make CONF_X11=y CONF_CAIRO=y appdemo` for Cairo or `make -C appdemo CONF_X11=y both` for both versions. Builds write to `out/dbg/` by default. Set `RELEASE_BUILD=y` to write the same filenames to `out/rel/`. Statically linked executables end in `_a.bin`. Dynamically linked executables end in `.bin` without the `_a` suffix. See the [appdemo design](../../appdemo/SDD.en.md) and the [appdemo2 build guide](../../appdemo2/README.en.md#build) for platform-specific options.

`appdemo2` and `extkbldr` default to `CONF_CAIRO=y`, and `apptetris` defaults to `n`. For example, `make CONF_CAIRO=n CONF_X11=y appdemo2` builds the EXGL version. Each of these three apps uses the same executable name for both settings.

## Publications

| Directory | Contents | Destination |
|---|---|---|
| [../refdoc/](../refdoc/README.en.md) | English and Korean API and application manuals, with [web publishing instructions](../refdoc/web/README.en.md) | `board/refdoc/` on api.execunix.net |
| [intro/](intro/en/README.md) | Console programming with libec2 and appcore, UX development with libex2, appdemo, and appdemo2, and bilingual reference lists | [Discussion board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free) and [ExeCUnix blog (Korean)](https://www.execunix.net/) |

After editing an article, [build the publication files](#build-publication-files) and check the text and diagrams in both languages.

## libec2 and libex2 API reference

The [API reference (English)](../refdoc/en/api/README.md) and [API reference (Korean)](../refdoc/ko/api/README.md) include the individual function pages originally published on api.execunix.net. [Getting started with libec2](intro/en/libec2-01.md) prints timer results to the console. [Getting started with libex2](../refdoc/en/api/README.md#getting-started-with-libex2) creates a window and connects input handlers. The [standalone examples](../refdoc/en/api/README.md#run-standalone-examples) run without opening a window.

## Introduction to the embedded GUI toolkit

The [article index](intro/en/README.md) covers `libec2`, `appcore`, `libex2`, `appdemo`, and `appdemo2` in order, followed by the bilingual reference lists. Article numbers run from 01 to 30 across the entire collection. Part numbers in titles and filenames start at 01 for each series. The board assigns a separate `wr_id` when it publishes a post.

| Articles | Topics |
|---|---|
| 01–04 | [Getting started with libec2](intro/en/libec2-01.md), [callbacks](intro/en/libec2-02.md), [the event loop](intro/en/libec2-03.md), and [timers and worker threads](intro/en/libec2-04.md) |
| 05–08 | [Developing libec2 and appcore](intro/en/appcore-01.md), [communication tests](intro/en/appcore-02.md), [building a UDP client](intro/en/appcore-03.md), and [build instructions](intro/en/appcore-04.md) |
| 09–14 | [libex2 API overview](intro/en/libex2-01.md), [widget callbacks](intro/en/libex2-02.md), [the GUI event loop](intro/en/libex2-03.md), [rendering](intro/en/libex2-04.md), [the widget tree](intro/en/libex2-05.md), and [build settings](intro/en/libex2-06.md) |
| 15–17 | [Building and operating appdemo](intro/en/appdemo-01.md), [starting and stopping two threads](intro/en/appdemo-02.md), and [building your own app](intro/en/appdemo-03.md) |
| 18–19 | appdemo2 [part 01, Introduction and usage](intro/en/appdemo2-01.md), and [part 02, Working with the libex2 API](intro/en/appdemo2-02.md), including the tutorial contents |
| 20–28 | appdemo2 [part 03, Program startup and input messages](intro/en/appdemo2-03.md), through [part 11, Testing behavior and analyzing performance](intro/en/appdemo2-11.md) |
| 29 | [[EXTK 1.2] API reference](intro/en/ref-api.md) · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=29) · [Blog (Korean)](https://www.execunix.net/2026/12/extk-ref-api.html) |
| 30 | [[EXTK 1.2] Application examples](intro/en/ref-app.md) · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=30) · [Blog (Korean)](https://www.execunix.net/2026/12/extk-ref-app.html) |

Edit the Markdown sources for the [English articles](intro/en/README.md) and the [Korean articles](intro/README.md) under `extk-1.2/docs/extk.api/intro/`. The English edition uses the same filenames and article numbers under `en/`. The link below each title opens the same article in the other language.

Keep SVG diagrams in [intro/img/](intro/img/) for Korean and [intro/en/img/](intro/en/img/) for English. From an English article, link to shared PNG screenshots in `../img/` and English-only screenshots in `img/`. When renaming an image, update any links in both README files at the repository root.

### Build publication files

On Linux, install Python 3.9 or later, `markdown-it-py` 3.x or 4.x, PyGObject, and the GdkPixbuf SVG loader. On Ubuntu, use `python3-markdown-it`, `python3-gi`, `gir1.2-gdkpixbuf-2.0`, and `librsvg2-common`. Install a Korean font, then run one of the following commands from `extk-1.2/`.

```sh
python3 -B docs/extk.api/intro/tools/build.py --zip
python3 -B docs/extk.api/intro/tools/build.py --lang en --zip
python3 -B docs/extk.api/intro/tools/build.py --lang both --zip
```

The first command builds the Korean edition by default. Specifying `--lang ko` gives the same result. The second builds the English edition under `out/extk.api/en/`. The third builds both editions with links between corresponding preview pages.

| Path under `out/extk.api/` | Purpose |
|---|---|
| `preview/index.html` | Index of all 30 articles in reading order and links to the local previews |
| `intro/libex2-01-제목.txt`, `intro/libex2-01.html` | Korean board title and article body |
| `intro/libex2-01/` | Full-size PNGs of the diagrams and original screenshots |
| `app/libex2-api.html` and other files in `app/` | One Blogger HTML file per introductory article, 30 in total |
| `en/preview/index.html`, `en/intro/libex2-01-title.txt` | English previews and board titles. The English HTML and images use the same directory structure under `en/`. |
| `libex2-appdemo.zip` | Korean package by default. Running `--lang both --zip` writes the bilingual package to this same path. |
| `en/libex2-appdemo.zip` | English package from `--lang en --zip` |

The build creates local files. To publish an article, copy its title and HTML into the corresponding editor fields. Image links are relative by default. After uploading each PNG, use the same public URL for the image and its original-size link. If you keep the per-article directories, `--image-base` sets both URLs at once. Replace the sample URL below with the public directory and run the command from `extk-1.2/` on Linux.

```sh
python3 -B docs/extk.api/intro/tools/build.py --lang both --zip --image-base https://example.org/intro
```

With `--lang both`, the Korean images use the supplied URL and the English images use its `/en` subdirectory. For a single language, pass its public directory directly to `--image-base`. Local previews always use the images in the package.

To check language switching and relative links, run `python3 -B docs/extk.api/intro/tools/test_build.py` from `extk-1.2/` on Linux. The tests build the bilingual and English packages in a temporary directory.

### Links to the 54 Korean posts

The package follows the board order for the [30 introductory articles (Korean)](intro/README.md) and
[18 development notes (Korean)](../devnote/README.md). It excludes note 00 and divides note 01 into
three posts and notes 10, 11, 12, and 14 into two posts each. For example, the section 9.4 link in
post 31 opens that section in post 32.

The [index for introductory posts 01–30 (Korean)](intro/README.md) and
[development note index for posts 31–54](../devnote/en/README.md#board-and-blog-posts)
list the Korean board and blog links. Posts 01–20 reuse the original permalinks in publication order.
Follow the index numbers even if an older URL names a different topic.
Links to posts without a confirmed URL open the corresponding board post and section.
The introductory articles and development notes link to the Korean and English manuals under
`api.execunix.net/board/refdoc/`.

Run the following command from `extk-1.2/` on Linux. It only creates local files.

```sh
python3 -B docs/extk.api/intro/tools/build_blog.py
```

Open `preview/index.html` under `out/extk.api/blog/` to test navigation.
The `links.md` table lists the numbers, titles, blog URLs, and board URLs. The `blog.zip` archive
includes the previews, titles in `posts/NN.txt`, and bodies in `posts/NN.html`.
The [image map](intro/tools/blog_images.json) uses the same public PNG for each image and its original.
The package includes intro diagrams missing from the map as PNGs under `images/` in `blog.zip`. Before publishing, upload each PNG and replace the relative URLs for the image and its original with the same public URL.

The build reads the Korean article and note indexes. To supply missing permalinks, copy
`urls.json` to `extk-1.2/blog-urls.json` and fill the empty entries by two-digit number.
The `--require-complete` option stops the build if any URL is missing. Omit it during partial updates.

```sh
python3 -B docs/extk.api/intro/tools/build_blog.py --urls blog-urls.json --require-complete
```
