#!/usr/bin/env python3
"""Check the generated publication packages in a separate output directory."""
from contextlib import redirect_stdout
from html.parser import HTMLParser
from io import StringIO
import json
from pathlib import Path
import posixpath
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch
from urllib.parse import unquote, urlsplit
from zipfile import ZipFile

import build
import build_blog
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
                    self.assertNotRegex(
                        link.path, r"/docs/refdoc/(ko|en)/((api|app)/[^/]+|index-(api|app))\.md$", name)
                    continue
                target = name
                if link.path:
                    target = posixpath.normpath(posixpath.join(posixpath.dirname(name), unquote(link.path)))
                self.assertTrue(target in files, f"{name}: missing {href}")
                if link.fragment and not link.fragment.startswith("bo_v_con:~:text="):
                    self.assertIn(unquote(link.fragment), pages[target].ids, f"{name}: missing {href}")

    def check_reference_links(self, page, section):
        expected = []
        for lang in ("ko", "en"):
            for source in (build.REFDOC / lang / section).glob("*.md"):
                name = "index" if source.stem == "README" else source.stem
                expected.append(f"https://api.execunix.net/board/refdoc/{lang}/{section}/{name}.html")
        self.assertCountEqual([url for url in page.links if "/refdoc/" in url], expected)

    def test_bilingual_package(self):
        files = self.package("both")
        self.check_links(files)
        self.assertEqual(len(build.BLOG_POSTS), 30)
        for folder in ("intro", "app", "preview", "en/intro", "en/app", "en/preview"):
            for section in ("api", "app"):
                self.check_reference_links(Page(files[f"{folder}/ref-{section}.html"]), section)
        for lang, folder in (("ko", "intro"), ("en", "en/intro")):
            links = Page(files[f"{folder}/libex2-01.html"]).links
            self.assertIn(f"https://api.execunix.net/board/refdoc/{lang}/api/ExWatch.html#beginmodal", links)
            self.assertIn(f"{build.GITHUB}/blob/main/extk-1.2/libex2/extk/extk2.h", links)
            widgets = files[f"{folder}/libex2-05.html"]
            self.assertIn(f"https://api.execunix.net/board/refdoc/{lang}/api/ClassHierarchy.html#libexux",
                          Page(widgets).links)
            self.assertIn(b"-lexux_x11_x64 -lex2_x11_x64", widgets)
        for source in [*build.article_links(), "README.md"]:
            page = "index.html" if source == "README.md" else Path(source).with_suffix(".html").name
            ko = files["preview/" + page].decode("utf-8")
            en = files["en/preview/" + page].decode("utf-8")
            self.assertIn('<html lang="ko">', ko)
            self.assertIn('<html lang="en">', en)
            self.assertIn(f'href="../en/preview/{page}"', ko)
            self.assertIn(f'href="../../preview/{page}"', en)

    def test_board_heading_repeated_in_contents(self):
        source = self.root / "example.md"
        source.write_text("# Example\n\n[첫 실습](#첫-실습)\n\n## 첫 실습\n\nLinux 환경입니다.\n",
                          encoding="utf-8")
        self.assertEqual(unquote(build.article_url("", "첫-실습", source, board=True)),
                         "#bo_v_con:~:text=첫 실습,-Linux")
        self.assertEqual(build.article_url("", "첫-실습", source), "#첫-실습")

    def test_reference_indexes(self):
        edition = build.Edition(build.INTRO, self.root, "")
        source = build.INTRO / "appdemo-01.md"
        for lang in ("ko", "en"):
            for section in ("api", "app"):
                href = f"../../refdoc/{lang}/index-{section}.md"
                expected = f"https://api.execunix.net/board/refdoc/{lang}/index-{section}.html"
                for mode in ("board", "blog", "preview"):
                    self.assertEqual(build.resolve(href, mode, edition, source), expected)

    def test_reference_sections(self):
        edition = build.Edition(build.INTRO, self.root, "")
        source = build.INTRO / "appdemo-01.md"
        href = "../../refdoc/ko/app/README.md#글자-배치와-빌드-환경"
        for mode in ("board", "blog", "preview"):
            self.assertEqual(build.resolve(href, mode, edition, source),
                             "https://api.execunix.net/board/refdoc/ko/app/index.html#글자-배치와-빌드-환경")
        with self.assertRaisesRegex(ValueError, "missing section"):
            build.resolve("../../refdoc/en/api/ExWatch.md#missing", "board", edition, source)
        self.assertEqual(build.resolve("../../refdoc/libexux.md", "blog", edition, source),
                         f"{build.GITHUB}/blob/main/extk-1.2/docs/refdoc/libexux.md")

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

    def test_blog_sequence(self):
        files = build_blog.build_blog(self.root, {}, require_complete=True)
        urls = json.loads(files["urls.json"])
        self.assertEqual(len(set(urls.values())), 54)
        self.assertTrue(all(urls.values()))
        self.check_blog_links(files)
        images = [link for link in Page(files["posts/13.html"].encode()).links
                  if link.startswith("../images/libex2-05/")]
        for link in set(images):
            self.assertEqual(images.count(link), 2)
            self.assertTrue(files[link[3:]].startswith(b"\x89PNG\r\n\x1a\n"))
        for key in urls:
            page = Page(files[f"posts/{key}.html"].encode())
            self.assertFalse(any("bo_table=free" in u for u in page.links))
        self.assertIn(urls["32"] + "#94-", files["posts/31.html"])

    def test_blog_pending_links(self):
        # Simulate the original 20 permalinks before the other posts were published.
        guides = build.article_links()
        notes = build_blog.note_links()
        for links in list(guides.values())[20:] + list(notes.values()):
            del links["blog"]
        with patch.object(build, "article_links", return_value=guides), \
                patch.object(build_blog, "note_links", return_value=notes):
            with self.assertRaisesRegex(ValueError, "Missing Blogger URLs: 21"):
                build_blog.build_blog(self.root, {}, require_complete=True)
            files = build_blog.build_blog(self.root, {})
            urls = json.loads(files["urls.json"])
            self.assertEqual(sum(bool(u) for u in urls.values()), 20)
            self.assertIn(build_blog.BOARD.replace("&", "&amp;") + "32#bo_v_con:~:text=",
                          files["posts/31.html"])
            self.check_blog_links(files)

    def check_blog_links(self, files):
        with ZipFile(self.root / "blog.zip") as archive:
            self.assertEqual(set(archive.namelist()), set(files))
            self.check_links({name: archive.read(name) for name in files})
        urls = json.loads(files["urls.json"])
        self.assertEqual(len(urls), 54)
        pages = {key: Page(files[f"posts/{key}.html"].encode()) for key in urls}
        for key, page in pages.items():
            preview = Page(files[f"preview/{key}.html"].encode())
            self.assertEqual(page.ids, preview.ids)
            self.assertEqual(len(page.links), len(preview.links) - 1)
            for actual, local in zip(page.links, preview.links[1:]):
                link = urlsplit(local)
                if link.scheme or not link.path or link.path.endswith(".png"):
                    self.assertEqual(actual, local)
                    continue
                other = Path(link.path).stem
                expected = urls[other] or build_blog.BOARD + str(int(other))
                self.assertEqual(actual.split("#")[0], expected)
                if link.fragment and not urls[other]:
                    self.assertIn("#bo_v_con:~:text=", actual)
                else:
                    self.assertEqual(urlsplit(actual).fragment, link.fragment)
        self.assertTrue(any("32.html#94-" in u for u in Page(files["preview/31.html"].encode()).links))
        self.check_reference_links(pages["29"], "api")
        self.check_reference_links(pages["30"], "app")
        self.assertIn("https://api.execunix.net/board/refdoc/ko/api/ExHost.html#입력-게이트",
                      [unquote(url) for url in pages["52"].links])

    def test_blog_url_validation(self):
        edition = build.Edition(build.INTRO, self.root, "")
        posts = build_blog.catalogue(edition, {})
        self.assertTrue(all(p.blog for p in posts))
        self.assertTrue(posts[0].blog.endswith("/libex2-api-extk-12.html"))
        self.assertTrue(posts[1].blog.endswith("/extk-appdemo-extk-12.html"))
        self.assertTrue(posts[19].blog.endswith("/extk-12-app-examples.html"))
        with self.assertRaises(ValueError):
            build_blog.catalogue(edition, {"21": posts[0].blog})
        with self.assertRaises(ValueError):
            build_blog.catalogue(edition, {"01": posts[1].blog})
        with self.assertRaises(ValueError):
            build_blog.catalogue(edition, {"32": posts[32].blog})
        with self.assertRaises(ValueError):
            build_blog.catalogue(edition, {"55": posts[0].blog})


if __name__ == "__main__":
    unittest.main()
