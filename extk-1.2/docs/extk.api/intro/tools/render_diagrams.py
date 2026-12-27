#!/usr/bin/env python3
"""Export libec2, appcore, libex2, appdemo and appdemo2 diagrams at their original SVG dimensions."""
import argparse
from pathlib import Path
from shutil import copyfile
from xml.etree import ElementTree

import gi

gi.require_version("GdkPixbuf", "2.0")
from gi.repository import GdkPixbuf


INTRO = Path(__file__).resolve().parents[1]
OUT = INTRO.parents[2] / "out/extk.api/intro"
SERIES = ("libec2", "appcore", "libex2", "appdemo", "appdemo2")


def editions(lang):
    """Keep the original Korean tree and give English its own publication root."""
    if lang in ("ko", "both"):
        yield INTRO, OUT
    if lang in ("en", "both"):
        yield INTRO / "en", OUT.parent / "en" / "intro"


def png_path(source, out=OUT):
    series, chapter, _ = source.stem.split("-", 2)
    return out / f"{series}-{chapter}" / source.with_suffix(".png").name


def render(source, out=OUT):
    target = png_path(source, out)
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
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--lang", choices=("ko", "en", "both"), default="ko")
    for intro, out in editions(parser.parse_args().lang):
        sources = [source for series in SERIES
                   for source in sorted((intro / "img").glob(f"{series}-??-??-*.svg"))]
        if not sources:
            raise SystemExit(f"No diagrams found in {intro / 'img'}")
        for source in sources:
            render(source, out)
        print(f"Exported {len(sources)} diagrams at 1x to {out}")
