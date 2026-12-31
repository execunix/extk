#!/usr/bin/env python3
"""Check generated EXTK manuals and their local references without network access."""
import argparse
import posixpath
import re
import xml.etree.ElementTree as ET
from html.parser import HTMLParser
from pathlib import Path
from urllib.parse import unquote, urljoin, urlsplit

from redirects import API_RENAMES, redirect_html
from widget_tree import IMAGE as WIDGET_TREE, PARENTS

DOC = Path(__file__).resolve().parents[1]
LANGS = {"ko": "en", "en": "ko"}
INDEXES = {"index-api.html": "api", "index-app.html": "app"}
SELECTION = Path("examples/selection.xml")
PUBLIC_HOST = "api.execunix.net"
PUBLIC_ROOT = f"https://{PUBLIC_HOST}/board/refdoc/"
EXTLOG_SRC = "/board/extlog/extlog.js"
EXTLOG_TAG = f'<script src="{EXTLOG_SRC}" async></script>'


def is_extlog(page_url, src):
    """Resolve aliases for duplicate detection only. The required tag stays literal."""
    url = urlsplit(urljoin(page_url, src.strip()))
    return (url.scheme in {"http", "https"} and url.hostname == PUBLIC_HOST
            and posixpath.normpath(unquote(url.path)) == EXTLOG_SRC)


class Page(HTMLParser):
    def __init__(self, path, *, root, redirect):
        super().__init__()
        self.url = PUBLIC_ROOT + path.relative_to(root).as_posix()
        self.ids = set()
        self.translations = set()
        self.navs = {}
        self.nav = None
        self.refresh = []
        self.extlog_lines = []
        self.body_line = 0
        self.index = INDEXES.get(path.name)
        self.in_article = False
        self.entries = {}
        self.entry = None
        self.in_tree = False
        self.tree_count = 0
        self.widgets = []
        self.originals = []
        self.links = []
        self.errors = []
        source = path.read_text(encoding="utf-8")
        self.feed(source)
        self.close()
        if redirect:
            if self.extlog_lines:
                self.errors.append("unexpected extlog script on redirect")
        else:
            if self.refresh:
                self.errors.append("unexpected meta refresh on a manual page or index")
            if not self.extlog_lines:
                self.errors.append(f"missing extlog script: {EXTLOG_TAG}")
            elif len(self.extlog_lines) > 1:
                self.errors.append(f"duplicate extlog scripts on lines {self.extlog_lines}")
            elif (self.extlog_lines[0] != self.body_line - 1
                    or source.split("\n")[self.body_line - 2:self.body_line] != [EXTLOG_TAG, "</body>"]):
                self.errors.append(f"expected {EXTLOG_TAG} on the line before </body>")

    def handle_starttag(self, tag, attrs):
        attrs = dict(attrs)
        if tag == "meta" and (attrs.get("http-equiv") or "").strip().lower() == "refresh":
            self.refresh.append(attrs.get("content"))
        if tag == "script" and attrs.get("src") and is_extlog(self.url, attrs["src"]):
            self.extlog_lines.append(self.getpos()[0])
        if tag == "nav":
            for name in ("pager-top", "pager-bottom", "tabs"):
                if name in attrs.get("class", "").split():
                    self.nav = self.navs[name] = []
        if tag == "a" and self.nav is not None:
            self.nav.append((attrs.get("rel"), attrs.get("href")))
        if tag == "article":
            self.in_article = True
        if self.index and self.in_article:
            classes = attrs.get("class", "").split()
            if self.index == "api" and tag == "svg" and "widget-tree" in classes:
                self.in_tree = True
                self.tree_count += 1
            if tag == "a":
                if self.in_tree:
                    self.widgets.append(attrs)
                elif self.index == "api" and "tree-original" in classes:
                    self.originals.append(attrs.get("href"))
                else:
                    self.entry = attrs.get("href") or ""
                    if self.entry in self.entries:
                        self.errors.append(f"duplicate index entry: {self.entry}")
                    self.entries[self.entry] = ""
        if "id" in attrs:
            key = attrs["id"]
            if not key or key in self.ids:
                self.errors.append(f"empty or duplicate id: {key!r}")
            self.ids.add(key)
        if "data-alt" in attrs:
            self.translations.add(attrs["data-alt"])
        if "href" in attrs or "src" in attrs or tag == "img":
            self.links.append((tag, attrs))

    def handle_data(self, data):
        if self.entry is not None:
            self.entries[self.entry] += data

    def handle_endtag(self, tag):
        if tag == "body":
            self.body_line = self.getpos()[0]
        if tag == "nav":
            self.nav = None
        if tag == "a":
            self.entry = None
        if tag == "svg":
            self.in_tree = False
        if tag == "article":
            self.in_article = False


def check_index(page, titles):
    # Check the title list in the article, independently of the sidebar links.
    for href in sorted(titles.keys() - page.entries.keys()):
        yield f"missing index entry: {href}"
    for href in sorted(page.entries.keys() - titles.keys()):
        yield f"unexpected index entry: {href}"
    for href, title in page.entries.items():
        if href in titles and title.strip() != titles[href]:
            yield f"wrong index title for {href}: expected {titles[href]!r}, got {title!r}"


def check_widgets(page, folder, titles):
    if page.tree_count != 1 or page.originals != [WIDGET_TREE]:
        yield "expected one widget tree and its original SVG link"
    try:
        svg = ET.parse(folder / WIDGET_TREE)
    except (OSError, ET.ParseError) as error:
        yield f"invalid {WIDGET_TREE}: {error}"
        return
    original = svg.findall(".//{http://www.w3.org/2000/svg}a")
    widgets = {a.get("data-widget"): (a.get("data-base"), a.get("href")) for a in page.widgets}
    if len(widgets) != len(page.widgets) or widgets.keys() != PARENTS.keys():
        yield "missing, duplicate or unexpected widget in the API index"
    expected = {}
    for name, (base, href) in widgets.items():
        if name not in PARENTS:
            continue
        if base != PARENTS[name]:
            yield f"wrong base class for {name}: {base}"
        direct = f"api/{name}.html"
        if direct not in titles or href != direct:
            yield f"wrong widget link for {name}: {href}"
        expected[name] = (base, f"../{name}.html")
    actual = {a.get("data-widget"): (a.get("data-base"), a.get("href")) for a in original}
    if len(actual) != len(original) or actual != expected:
        yield f"widget links or base classes differ in {WIDGET_TREE}"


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
        if tag == "script" and href == EXTLOG_SRC:
            continue  # Served by the board, outside the refdoc bundle.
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
    if path == root / "index.html" and page.refresh != ["0;url=ko/index-api.html"]:
        yield "expected redirect to ko/index-api.html"
    if lang in LANGS:
        tabs = [href for _, href in page.navs.get("tabs", [])]
        prefix = "" if page.index else "../"
        if tabs != [prefix + name for name in INDEXES]:
            yield "expected API and APP tabs to link to the current language's indexes"
        top = page.navs.get("pager-top", [])
        bottom = page.navs.get("pager-bottom", [])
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
    indexes = {}
    for lang in LANGS:
        for index, section in INDEXES.items():
            titles = indexes[root / lang / index] = {}
            for source in (DOC / lang / section).glob("*.md"):
                name = "index.html" if source.name == "README.md" else source.stem + ".html"
                expected.add(root / lang / section / name)
                with source.open(encoding="utf-8") as stream:
                    titles[f"{section}/{name}"] = stream.readline().removeprefix("# ").strip()
    expected.update(indexes)
    redirects = {root / lang / "api" / f"{old}.html": new
                 for lang in LANGS for old, new in API_RENAMES.items()}
    # Only the generated landing page and old API names are redirects.
    redirect_pages = redirects.keys() | {root / "index.html"}
    html = set(root.rglob("*.html"))
    actual = html - redirect_pages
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
    pages = {path: Page(path, root=root, redirect=path in redirect_pages) for path in sorted(html)}
    for path, page in pages.items():
        if path in indexes:
            page.errors.extend(check_index(page, indexes[path]))
            if page.index == "api":
                page.errors.extend(check_widgets(page, path.parent, indexes[path]))
        if path not in redirects:
            page.errors.extend(check_links(root, path, pages))
        for issue in page.errors:
            errors.append(f"{path.relative_to(root)}: {issue}")
    if errors:
        raise SystemExit("\n".join(errors))
    print(f"Checked {len(expected) - len(indexes)} manual pages, {len(indexes)} indexes, "
          f"{len(redirect_pages)} redirects, {sum(len(p.extlog_lines) for p in pages.values())} extlog scripts "
          f"and {sum(len(p.links) for p in pages.values())} URLs")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", nargs="?", type=Path, default=DOC.parents[1] / "out" / "refdoc")
    check(parser.parse_args().output.resolve())
