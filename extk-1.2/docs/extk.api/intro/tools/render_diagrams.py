#!/usr/bin/env python3
"""Export libec2, appcore, libex2, appdemo and appdemo2 diagrams at their original SVG dimensions."""
from pathlib import Path
from shutil import copyfile
from xml.etree import ElementTree

import gi

gi.require_version("GdkPixbuf", "2.0")
from gi.repository import GdkPixbuf


INTRO = Path(__file__).resolve().parents[1]
OUT = INTRO.parents[2] / "out/extk.api/intro"
SERIES = ("libec2", "appcore", "libex2", "appdemo", "appdemo2")


def png_path(source):
    series, chapter, _ = source.stem.split("-", 2)
    return OUT / f"{series}-{chapter}" / source.with_suffix(".png").name


def render(source):
    target = png_path(source)
    target.parent.mkdir(parents=True, exist_ok=True)
    if source.suffix == ".png":
        return copyfile(source, target)
    svg = ElementTree.parse(source).getroot()
    size = (int(svg.attrib["width"]), int(svg.attrib["height"]))
    pixels = GdkPixbuf.Pixbuf.new_from_file(str(source))
    if (pixels.get_width(), pixels.get_height()) != size:
        raise ValueError(f"{source}: expected {size[0]}x{size[1]} pixels")

    pixels.savev(str(target), "png", [], [])
    return target


if __name__ == "__main__":
    sources = [source for series in SERIES
               for source in sorted((INTRO / "img").glob(f"{series}-??-??-*.svg"))]
    if not sources:
        raise SystemExit("No diagrams found")
    for source in sources:
        render(source)
    print(f"Exported {len(sources)} diagrams at 1x to {OUT}")
