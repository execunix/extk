#!/usr/bin/env python3
"""Check generated EXTK manuals and their local references without network access."""
import argparse
import re
from html.parser import HTMLParser
from pathlib import Path
from urllib.parse import unquote, urlsplit

from redirects import API_RENAMES, redirect_html

DOC = Path(__file__).resolve().parents[1]
LANGS = {"ko": "en", "en": "ko"}
SELECTION = Path("examples/selection.xml")


class Page(HTMLParser):
    def __init__(self, path):
        super().__init__()
        self.ids = set()
        self.translations = set()
        self.pagers = {}
        self.pager = None
        self.links = []
        self.errors = []
        self.feed(path.read_text(encoding="utf-8"))
        self.close()

    def handle_starttag(self, tag, attrs):
        attrs = dict(attrs)
        if tag == "nav":
            for name in ("pager-top", "pager-bottom"):
                if name in attrs.get("class", "").split():
                    self.pager = self.pagers[name] = []
        if tag == "a" and self.pager is not None:
            self.pager.append((attrs.get("rel"), attrs.get("href")))
        if "id" in attrs:
            key = attrs["id"]
            if not key or key in self.ids:
                self.errors.append(f"empty or duplicate id: {key!r}")
            self.ids.add(key)
        if "data-alt" in attrs:
            self.translations.add(attrs["data-alt"])
        if "href" in attrs or "src" in attrs or tag == "img":
            self.links.append((tag, attrs))

    def handle_endtag(self, tag):
        if tag == "nav":
            self.pager = None


def check_links(root, path, pages):
    page = pages[path]
    relative = path.relative_to(root)
    lang = relative.parts[0]
    sibling = Path(*relative.parts[1:])
    alternates, assets = set(), set()
    for tag, attrs in page.links:
        href = attrs.get("href", attrs.get("src"))
        if not href:
            yield f"missing URL on <{tag}>"
            continue
        url = urlsplit(href)
        if url.scheme or url.netloc:
            if url.hostname == "github.com":
                source = re.fullmatch(r"/execunix/extk/(?:blob|tree)/(.*)", unquote(url.path))
                if source and (url.scheme != "https" or not re.fullmatch(r"main/.+", source[1])):
                    yield f"expected a public main link: {href}"
            continue
        target = (path.parent / unquote(url.path)).resolve() if url.path else path
        if target.is_dir():
            target /= "index.html"
        if not target.is_relative_to(root) or target.suffix.lower() == ".md" or not target.is_file():
            yield f"invalid local URL: {href}"
            continue
        if url.fragment and target.suffix == ".html":
            if target not in pages or unquote(url.fragment) not in pages[target].ids:
                yield f"missing anchor: {href}"
        rel = (attrs.get("rel") or "").lower().split()
        if tag == "link" and "alternate" in rel:
            code = attrs.get("hreflang")
            if code in LANGS and target != root / code / sibling:
                yield f"wrong {code} alternate: {href}"
            alternates.add(code)
        if tag == "link" and "stylesheet" in rel and target.suffix == ".css":
            assets.add("CSS")
        if tag == "script" and target.suffix == ".js":
            assets.add("JS")
        if tag == "a" and target == root / SELECTION:
            assets.add("selection.xml")
        if tag == "img" and target.suffix.lower() not in {".svg", ".png", ".jpg", ".jpeg", ".webp", ".gif"}:
            yield f"invalid image: {href}"
    if lang in LANGS:
        top = page.pagers.get("pager-top", [])
        bottom = page.pagers.get("pager-bottom", [])
        if (None, "#page-end") not in top or (None, "#content") not in bottom:
            yield "missing top or bottom jump link"
        if [link for link in top if link[0]] != [link for link in bottom if link[0]]:
            yield "previous or next page differs between the two navigation bars"
        for code in LANGS.keys() - alternates:
            yield f"missing {code} alternate"
        other = pages.get(root / LANGS[lang] / sibling)
        if other:
            for key in page.translations - other.ids:
                yield f"missing translated anchor: {key}"
        for kind in {"CSS", "JS"} - assets:
            yield f"missing local {kind} reference"
        if sibling == Path("app/extkbldr.html") and "selection.xml" not in assets:
            yield f"missing link to {SELECTION}"


def check(root):
    expected = set()
    for lang in LANGS:
        for section in ("api", "app"):
            for source in (DOC / lang / section).glob("*.md"):
                name = "index.html" if source.name == "README.md" else source.stem + ".html"
                expected.add(root / lang / section / name)
    redirects = {root / lang / "api" / f"{old}.html": new
                 for lang in LANGS for old, new in API_RENAMES.items()}
    actual = {p for lang in LANGS for p in (root / lang).rglob("*.html")} - redirects.keys()
    errors = [f"missing page: {p.relative_to(root)}" for p in sorted(expected - actual)]
    errors += [f"unexpected page: {p.relative_to(root)}" for p in sorted(actual - expected)]
    for path, new in redirects.items():
        lang = path.relative_to(root).parts[0]
        if path.with_name(new + ".html") not in expected:
            errors.append(f"unknown redirect target: {new}")
        if not path.is_file() or path.read_text(encoding="utf-8") != redirect_html(lang, new):
            errors.append(f"missing or invalid redirect: {path.relative_to(root)}")
    for required in ("index.html", "assets/site.css", "assets/site.js"):
        file = root / required
        if not file.is_file() or not file.stat().st_size:
            errors.append(f"missing or empty file: {required}")
    source = DOC.parents[1] / "extkbldr/test/selection.xml"
    example = root / SELECTION
    if not example.is_file() or not source.is_file() or example.read_bytes() != source.read_bytes():
        errors.append(f"missing or outdated example: {SELECTION}")
    if (root / "index.html").is_file():
        actual.add(root / "index.html")
    pages = {path: Page(path) for path in sorted(actual)}
    for path, page in pages.items():
        for issue in page.errors + list(check_links(root, path, pages)):
            errors.append(f"{path.relative_to(root)}: {issue}")
    if errors:
        raise SystemExit("\n".join(errors))
    print(f"Checked {len(expected)} manual pages, {len(redirects)} redirects "
          f"and {sum(len(p.links) for p in pages.values())} URLs")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", nargs="?", type=Path, default=DOC.parents[1] / "out" / "refdoc")
    check(parser.parse_args().output.resolve())
