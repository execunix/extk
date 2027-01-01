# Checking HarfBuzz dependencies on Linux and Windows

[한국어](TEXT-DEPLOY.md)

`CONF_CAIRO` selects the application renderer.
With EXGL, external FreeType or media libraries can still load HarfBuzz.
Check the executable and all libraries you plan to distribute.
Removing a required DLL or replacing a system library can also prevent other programs from starting.

## Linux

On x86-64 Linux, run these commands in `extk-1.2/` to check [appcai](../appcai/README.en.md)
with playback disabled.

```sh
make -C appcai CONF_X11=y CONF_CAIRO=n APPCAI_MEDIA=n
python3 -B tools/check-text-deps.py -v out/dbg/appcai_x11_x64_a.bin
```

`APPCAI_MEDIA=n` omits FFmpeg and SDL2 playback in GNU Make builds.
If you need playback, build with `APPCAI_MEDIA=y` and repeat the check.
Some FFmpeg packages use `libavcodec → librsvg → libpangocairo → libharfbuzz`.
Replacing FreeType alone leaves this media dependency in place.

By default the checker searches `-L` paths, the ELF `RUNPATH` or `RPATH`, and the host
`ldconfig` cache in that order.
For another device, use `--isolated` to exclude the host cache and external paths.
Repeat `-L` for each target library directory.

### Local playback with a private FFmpeg build

Set `FFMPEG_SRC` to a clean FFmpeg release source directory with `configure`.
The [build script](../tools/build-ffmpeg-no-hb.sh) installs five shared libraries in a new prefix.
It enables only the file protocol and selected demuxers and decoders, including MP4 with
H.264 and AAC, Matroska with VP8 or VP9, Y4M, and PPM.
Network streams, encoders, font libraries, and SVG support are disabled.
Use a separate shell in `extk-1.2/` with SDL2 development files and NASM on x86.
To test without NASM, append `--disable-x86asm` to the script command.
Confirm that `pkg-config` reports the new prefix before testing both renderers.

```sh
mkdir -p out
prefix="$PWD/out/ffmpeg-local"
bash tools/build-ffmpeg-no-hb.sh "$FFMPEG_SRC" "$prefix"
export PKG_CONFIG_PATH="$prefix/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"
export LD_LIBRARY_PATH="$prefix/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
pkg-config --variable=prefix libavcodec
for mode in n y; do
    dest="$PWD/out/camera-$mode"
    make -C appcai CONF_X11=y CONF_CAIRO="$mode" APPCAI_MEDIA=y OUTDIR="$dest" test
    python3 -B tools/check-text-deps.py -L "$prefix/lib" "$dest/appcai_x11_x64_a.bin"
done
```

The appcai tests play a Y4M clip and save a PPM input as a PNG snapshot.
Keep the private library directory on the runtime search path when launching this build.
Test each input format used in the deployment separately.

## Windows

If the MSYS2 MINGW64 FreeType DLL loads HarfBuzz, you can build FreeType in a separate directory.
Set `FT_SRC` to a FreeType release source directory containing `configure`.
Match the installed package version and the architecture, ABI, and compression support that
Cairo and other libraries require.
The [build script](../tools/build-freetype-no-hb.sh) installs only into a new directory and checks
the result of `--without-harfbuzz` and the DLL’s direct dependencies.

Prepare the [appdemo2 tools and packages](../appdemo2/README.en.md) and run the following
commands in `extk-1.2/` from an MSYS2 MINGW64 shell.
Verify that `pkg-config` prints the new prefix before building.
Use an output directory free of files from other configurations.

```sh
mkdir -p out
prefix="$PWD/out/ft-local"
bash tools/build-freetype-no-hb.sh "$FT_SRC" "$prefix"
export PKG_CONFIG_PATH="$prefix/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"
pkg-config --variable=prefix freetype2
make -C appdemo2 -f win32.mk CONF_CAIRO=n OUTDIR="$PWD/out/nohb"
cp "$prefix/bin/libfreetype-6.dll" out/nohb/
python3 -B tools/check-text-deps.py -v -L /mingw64/bin out/nohb/appdemo2_win32_x64_a.exe
```

The checker looks for DLLs beside the executable first, then in the `-L` directories.
Copy the required DLLs beside the executable and repeat the check without `-L /mingw64/bin`.
Visual Studio builds use the bundled FreeType configuration.
Inspect the executable and external DLLs in the MSVC package.

## Interpreting the results

The [checker](../tools/check-text-deps.py) uses Python 3.9 or later and GNU Binutils.
It never runs the target.
It uses `readelf` for ELF shared libraries and dynamic symbols, `objdump` for PE imports,
and `nm` for undefined archive symbols.
Set `READELF`, `OBJDUMP`, and `NM` to specify tool paths.

| Exit status | Meaning |
| --- | --- |
| `0` | The check found no HarfBuzz library or `hb_` symbol in the inspected files. |
| `1` | The check found HarfBuzz. Review the dependency paths in the output. |
| `2` | A file, library, or analysis tool was missing, or the format was unreadable. |

The check approximates the operating system’s library search.
It stops at Windows system components.
Inspect dynamically loaded plugins and stripped static builds separately.
Test the features you use in the deployment environment, including Hangul, fallback fonts,
and media playback.
