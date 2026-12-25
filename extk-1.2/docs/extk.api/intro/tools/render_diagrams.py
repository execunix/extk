#!/usr/bin/env python3
"""Export libex2 and appdemo2 diagrams at their original SVG dimensions."""
from pathlib import Path
from xml.etree import ElementTree

import gi

gi.require_version("GdkPixbuf", "2.0")
from gi.repository import GdkPixbuf


INTRO = Path(__file__).resolve().parents[1]
OUT = INTRO.parents[2] / "out/extk.api/intro"


def render(source):
    svg = ElementTree.parse(source).getroot()
    size = (int(svg.attrib["width"]), int(svg.attrib["height"]))
    pixels = GdkPixbuf.Pixbuf.new_from_file(str(source))
    if (pixels.get_width(), pixels.get_height()) != size:
        raise ValueError(f"{source}: expected {size[0]}x{size[1]} pixels")

    series, chapter, _ = source.stem.split("-", 2)
    target = OUT / f"{series}-{chapter}" / source.with_suffix(".png").name
    target.parent.mkdir(parents=True, exist_ok=True)
    pixels.savev(str(target), "png", [], [])
    return target


if __name__ == "__main__":
    sources = [source for series in ("libex2", "appdemo2")
               for source in sorted((INTRO / "img").glob(f"{series}-??-??-*.svg"))]
    if not sources:
        raise SystemExit("No diagrams found")
    for source in sources:
        render(source)
    print(f"Exported {len(sources)} diagrams at 1x to {OUT}")
