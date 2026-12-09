#!/usr/bin/env python3
#
# Copyright (C) 2026 C.H Park <execunix@gmail.com>
# SPDX-License-Identifier: GPL-2.0+

"""Exercise skin contracts, themes and snapshot failures independently of X11."""

import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET
import zlib


def top_left_rgb(path):
    """Read Cairo's first PNG pixel without depending on an image library."""
    data = path.read_bytes()
    assert data.startswith(b"\x89PNG\r\n\x1a\n"), path
    chunks = []
    offset = 8
    while offset < len(data):
        length, kind = struct.unpack_from(">I4s", data, offset)
        begin = offset + 8
        payload = data[begin:begin + length]
        if kind == b"IHDR":
            assert tuple(payload[8:10]) in ((8, 2), (8, 6)) and payload[12] == 0, path
        elif kind == b"IDAT":
            chunks.append(payload)
        offset += length + 12
    # None/Sub/Up/Average/Paeth all preserve the first pixel's bytes when
    # there is no pixel above or to the left.
    return tuple(zlib.decompressobj().decompress(b"".join(chunks), 4)[1:4])


def lightness(rgb):
    red, green, blue = rgb
    return (3 * red + 6 * green + blue) // 10


def main():
    binary, skin, sample_ini, test_dir = (Path(p).resolve() for p in sys.argv[1:])
    env = {**os.environ, "DISPLAY": ""}

    def run(*args):
        return subprocess.run([binary, *args], env=env, capture_output=True, text=True, timeout=20)

    def expect(result, ok, diagnostic=""):
        status_ok = result.returncode == 0 if ok else result.returncode > 0
        if not status_ok or diagnostic not in (result.stdout + result.stderr):
            raise AssertionError(f"{result.args}: exit {result.returncode}\n{result.stdout}{result.stderr}")

    with tempfile.TemporaryDirectory(prefix="cli-", dir=test_dir) as tmp:
        root = Path(tmp)
        env["XDG_CONFIG_HOME"] = str(root / "config")
        copy = root / "appkodi" / "skin"
        shutil.copytree(skin, copy)
        (root / "appdemo").symlink_to(skin.parent.parent / "appdemo", target_is_directory=True)
        (root / "freetype-2.10.1").symlink_to(skin.parent.parent / "freetype-2.10.1", target_is_directory=True)
        expect(run("--check-skin", copy), True)
        assert not (root / "config").exists(), "skin validation wrote user settings"

        media = copy / "media.xml"
        for mutation in ("missing id", "wrong type", "wrong event"):
            doc = ET.parse(skin / "media.xml")
            tab = doc.find(".//*[@id='tabSort']")
            if mutation == "missing id":
                tab.set("id", "unusedSort")
            elif mutation == "wrong type":
                tab.tag = "Label"
                for prop in ("items", "selected", "onChange"):
                    tab.attrib.pop(prop, None)
            else:
                ET.SubElement(doc.getroot(), "Button", {"id": "otherSort", "onClick": tab.attrib.pop("onChange")})
            doc.write(media, encoding="utf-8", xml_declaration=True)
            expect(run("--check-skin", copy), False, "tabSort")
            print(f"  ok   skin contract rejects {mutation}")

        expect(run("--skin", copy, "--config", sample_ini, "--snapshot", root / "invalid-skin"), False, "tabSort")
        assert not (root / "invalid-skin").exists(), "started capturing with an invalid skin"

        navigation = {"btnNavHome": "navHomeClicked", "btnNavBack": "navBackClicked"}
        for name in ("home", "media", "nowplaying", "slideshow", "settings"):
            doc = ET.parse(skin / f"{name}.xml")
            for widget_id, handler in navigation.items():
                button = doc.find(f".//*[@id='{widget_id}']")
                valid = button is not None and button.tag == "Button" and button.get("onClick") == handler
                assert valid, f"{name}: missing shipped navigation button {widget_id}"

        for mutation in ("missing partner", "wrong type", "wrong handler"):
            doc = ET.parse(skin / "media.xml")
            if mutation == "missing partner":
                doc.find(".//*[@id='btnNavHome']").set("id", "unusedHome")
                diagnostic = "btnNavHome"
            else:
                back = doc.find(".//*[@id='btnNavBack']")
                diagnostic = "btnNavBack"
                if mutation == "wrong type":
                    back.tag = "Label"
                    back.attrib.pop("onClick")
                else:
                    ET.SubElement(doc.getroot(), "Button", {
                        "id": "otherBack", "onClick": back.attrib.pop("onClick"),
                    })
            doc.write(media, encoding="utf-8", xml_declaration=True)
            expect(run("--check-skin", copy), False, diagnostic)
            print(f"  ok   navigation skin contract rejects {mutation}")

        doc = ET.parse(skin / "media.xml")
        for parent in doc.iter():
            for node in list(parent):
                if node.get("id") in navigation:
                    parent.remove(node)
        doc.write(media, encoding="utf-8", xml_declaration=True)
        expect(run("--check-skin", copy), True)
        assert not (root / "config").exists(), "navigation skin validation wrote user settings"
        print("  ok   legacy screen can omit both navigation buttons")

        shutil.copy2(skin / "media.xml", media)
        palette = copy / "day.palette"
        valid_palette = palette.read_bytes()
        palette.write_text("#16191D invalid-color\n", encoding="utf-8")
        expect(run("--check-skin", copy), False, "day.palette")
        palette.write_bytes(valid_palette)

        settings_xml = copy / "settings.xml"
        doc = ET.parse(skin / "settings.xml")
        theme_switch = doc.find(".//*[@id='swTheme']")
        theme_switch.set("id", "unusedTheme")
        doc.write(settings_xml, encoding="utf-8", xml_declaration=True)
        expect(run("--check-skin", copy), False, "swTheme")
        assert not (root / "config").exists(), "failed theme validation wrote user settings"
        print("  ok   skin validation rejects malformed theme palettes and missing theme controls safely")

        palette.unlink()
        doc = ET.parse(skin / "settings.xml")
        for parent in doc.iter():
            for node in list(parent):
                if node.get("id") in ("swTheme", "lblTheme"):
                    parent.remove(node)
        doc.write(settings_xml, encoding="utf-8", xml_declaration=True)
        expect(run("--check-skin", copy), True)
        assert not (root / "config").exists(), "legacy skin validation wrote user settings"
        print("  ok   skin without a palette or theme controls remains valid")

        settings = sample_ini.read_text(encoding="utf-8").splitlines()

        def with_theme(config, theme=None):
            lines = [line for line in settings if not line.startswith("theme=")]
            if theme is not None:
                lines.append(f"theme={theme}")
            config.write_text("\n".join(lines) + "\n", encoding="utf-8")

        snapshots = root / "new" / "nested" / "screens"
        default_theme = root / "default-theme.ini"
        with_theme(default_theme)
        expect(run("--skin", skin, "--config", default_theme, "--snapshot", snapshots), True)
        for name in ("home", "media", "nowplaying", "home-playing", "pictures", "slideshow", "settings"):
            with (snapshots / f"{name}.png").open("rb") as fp:
                assert fp.read(8) == b"\x89PNG\r\n\x1a\n", name
        print("  ok   snapshot creates nested output and renders every view")

        invalid_theme = root / "malformed-theme.ini"
        day_theme = root / "day-theme.ini"
        with_theme(invalid_theme, "sunset")
        with_theme(day_theme, "day")
        malformed, daylight = root / "malformed-theme", root / "daylight"
        for config, output in ((invalid_theme, malformed), (day_theme, daylight)):
            before = config.read_bytes()
            expect(run("--skin", skin, "--config", config, "--snapshot", output), True)
            assert config.read_bytes() == before, "snapshot rewrote a theme setting"
        for name in ("home.png", "media.png", "nowplaying.png", "pictures.png", "settings.png"):
            night = top_left_rgb(snapshots / name)
            assert lightness(night) < 100, f"{name}: default canvas is not Night ({night})"
            assert top_left_rgb(malformed / name) == night, f"{name}: malformed theme did not fall back to Night"
            assert lightness(top_left_rgb(daylight / name)) > lightness(night) + 75, f"{name}: Day did not repaint"
        assert top_left_rgb(daylight / "slideshow.png") == top_left_rgb(snapshots / "slideshow.png"), \
            "Day unexpectedly changed the slideshow matte"
        print("  ok   default/malformed theme renders Night; configured Day renders light with a dark slideshow matte")

        def with_pictures(config, directory):
            config.write_text("\n".join(f"source.pictures={directory}" if line.startswith("source.pictures=")
                                        else line for line in settings) + "\n", encoding="utf-8")

        empty = root / "empty.ini"
        with_pictures(empty, "")
        no_pictures = root / "no-pictures"
        expect(run("--skin", skin, "--config", empty, "--snapshot", no_pictures), False, "slideshow.png")
        assert not (no_pictures / "slideshow.png").exists(), "wrote a mislabeled slideshow"
        print("  ok   snapshot does not write a slideshow with no photos")

        bad_source = root / "bad-source"
        bad_source.mkdir()
        (bad_source / "broken.png").write_bytes(b"not a PNG")
        bad_config = root / "bad-source.ini"
        with_pictures(bad_config, bad_source)
        bad_pictures = root / "bad-pictures"
        expect(run("--skin", skin, "--config", bad_config, "--snapshot", bad_pictures), False, "slideshow.png")
        assert not (bad_pictures / "slideshow.png").exists(), "wrote a slideshow with a broken photo"
        print("  ok   snapshot reports a photo decoding failure")


if __name__ == "__main__":
    main()
