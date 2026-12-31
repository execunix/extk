#!/usr/bin/env python3
"""Regression tests for the refdoc access log checks."""
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from check import EXTLOG_TAG, Page
from redirects import redirect_html


class ExtlogTest(unittest.TestCase):
    def setUp(self):
        work = TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.root = Path(work.name)

    def errors(self, html, name="ko/api/ExWidget.html", *, redirect=False):
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(html, encoding="utf-8")
        return Page(path, root=self.root, redirect=redirect).errors

    def manual(self, content):
        return f"<!doctype html>\n<html>\n<body>\n{content}\n</body>\n</html>\n"

    def test_exact_tag_and_position(self):
        for name in ("ko/api/ExWidget.html", "en/index-app.html", "ko/api/index.html"):
            with self.subTest(name=name):
                self.assertFalse(self.errors(self.manual(EXTLOG_TAG), name))
                self.assertIn("missing extlog script", self.errors(self.manual(""), name)[0])
        for content in (EXTLOG_TAG.replace(" async", ""), EXTLOG_TAG + "\n<p>Text</p>",
                        f"{EXTLOG_TAG}\n<!--\n{EXTLOG_TAG}\n</body>\n-->"):
            with self.subTest(content=content):
                self.assertTrue(self.errors(self.manual(content)))

    def test_duplicate_sources(self):
        for src in ("/board/extlog/extlog.js", "https://api.execunix.net/board/extlog/extlog.js",
                    "//API.EXECUNIX.NET:443/board/extlog/extlog.js#log",
                    "../../../extlog/extlog.js?v=2", "/board/./extlog/%65xtlog.js"):
            with self.subTest(src=src):
                html = self.manual(f'<script src="{src}"></script>\n{EXTLOG_TAG}')
                self.assertEqual(self.errors(html), ["duplicate extlog scripts on lines [4, 5]"])
        other = '<script src="https://example.org/board/extlog/extlog.js"></script>'
        self.assertFalse(self.errors(self.manual(f"{other}\n{EXTLOG_TAG}")))

    def test_script_text_does_not_exempt_manuals(self):
        for text in ('// location.replace("next")', '/* location.replace("next") */',
                     'const example = "location.replace(";'):
            with self.subTest(text=text):
                script = f"<script>{text}</script>"
                self.assertIn("missing extlog script", self.errors(self.manual(script))[0])
                self.assertFalse(self.errors(self.manual(f"{script}\n{EXTLOG_TAG}")))
        refresh = '<meta http-equiv="refresh" content="0;url=next.html">'
        self.assertTrue(self.errors(self.manual(refresh)))
        self.assertTrue(self.errors(self.manual(f"{refresh}\n{EXTLOG_TAG}")))

    def test_redirects_omit_script(self):
        landing = '<meta http-equiv="refresh" content="0;url=ko/index-api.html">'
        for name, html in (("index.html", landing),
                           ("en/api/EtButton.html", redirect_html("en", "ExButton"))):
            with self.subTest(name=name):
                self.assertFalse(self.errors(html, name, redirect=True))
                self.assertTrue(self.errors(EXTLOG_TAG + html, name, redirect=True))
                alias = '<script src="https://api.execunix.net/board/extlog/extlog.js"></script>'
                self.assertTrue(self.errors(alias + html, name, redirect=True))


if __name__ == "__main__":
    unittest.main()
