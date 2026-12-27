#!/usr/bin/env python3
"""Check the generated publication packages in a separate output directory."""
from contextlib import redirect_stdout
from html.parser import HTMLParser
from io import StringIO
from pathlib import Path
import posixpath
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch
from urllib.parse import unquote, urlsplit
from zipfile import ZipFile

import build
import render_diagrams


class Page(HTMLParser):
    def __init__(self, data):
        super().__init__()
        self.links = []
        self.ids = set()
        self.feed(data.decode("utf-8"))
        self.close()

    def handle_starttag(self, tag, attrs):
        for key, value in attrs:
            if key == "id":
                self.ids.add(value)
            elif key in ("src", "href"):
                self.links.append(value)


class PublicationTest(unittest.TestCase):
    def setUp(self):
        tmp = TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)

    def package(self, lang, image_base=""):
        with patch.object(render_diagrams, "OUT", self.root / "intro"), redirect_stdout(StringIO()):
            build.build(image_base, True, lang)
        root = self.root / "en" if lang == "en" else self.root
        with ZipFile(root / "libex2-appdemo.zip") as archive:
            self.assertEqual(len(set(archive.namelist())), len(archive.namelist()))
            return {name: archive.read(name) for name in archive.namelist()}

    def check_links(self, files):
        pages = {name: Page(data) for name, data in files.items() if name.endswith(".html")}
        for name, page in pages.items():
            for href in page.links:
                link = urlsplit(href)
                if link.scheme:
                    continue
                target = name
                if link.path:
                    target = posixpath.normpath(posixpath.join(posixpath.dirname(name), unquote(link.path)))
                self.assertTrue(target in files, f"{name}: missing {href}")
                if link.fragment and not link.fragment.startswith("bo_v_con:~:text="):
                    self.assertIn(unquote(link.fragment), pages[target].ids, f"{name}: missing {href}")

    def test_bilingual_package(self):
        files = self.package("both")
        self.check_links(files)
        for source in [*build.article_links(), "README.md"]:
            page = "index.html" if source == "README.md" else Path(source).with_suffix(".html").name
            ko = files["preview/" + page].decode("utf-8")
            en = files["en/preview/" + page].decode("utf-8")
            self.assertIn('<html lang="ko">', ko)
            self.assertIn('<html lang="en">', en)
            self.assertIn(f'href="../en/preview/{page}"', ko)
            self.assertIn(f'href="../../preview/{page}"', en)

    def test_standalone_english(self):
        base = "https://example.org/intro/en"
        files = self.package("en", base)
        self.assertFalse((self.root / "intro").exists())
        self.check_links(files)
        for source in build.article_links():
            name = Path(source).stem
            self.assertIn(f"intro/{name}-title.txt", files.keys())
            self.assertIn(f"intro/{name}.html", files.keys())
            if name in build.BLOG_POSTS:
                self.assertIn(f"app/{build.BLOG_POSTS[name]}.html", files.keys())
        self.assertIn(base.encode(), files["intro/libec2-01.html"])
        self.assertNotIn(base.encode(), files["preview/libec2-01.html"])


if __name__ == "__main__":
    unittest.main()
