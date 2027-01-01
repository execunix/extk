#!/usr/bin/env python3
"""Build the two static EXTK manuals from the paired refdoc trees."""
import argparse
import hashlib
import os
import re
import shutil
import struct
import subprocess
import sys
import xml.etree.ElementTree as ET
from dataclasses import dataclass
from functools import cache
from html import escape
from pathlib import Path
from tempfile import TemporaryDirectory
from urllib.parse import quote, unquote, urlsplit
from zipfile import ZIP_DEFLATED, ZipFile

from jinja2 import Environment, FileSystemLoader, StrictUndefined
from markdown_it import MarkdownIt
from pygments import highlight
from pygments.formatters import HtmlFormatter
from pygments.lexers import get_lexer_by_name

import widget_tree
from redirects import API_RENAMES, redirect_html

HERE = Path(__file__).resolve().parent
DOC = HERE.parent
DOCS = DOC.parent
ROOT = DOCS.parent  # extk-1.2/
REPO = ROOT.parent
LANGS = ("ko", "en")
SECTIONS = ("api", "app")
GITHUB = "https://github.com/execunix/extk"
INTRO = DOCS / "extk.api" / "intro"
SELECTION_SOURCE = ROOT / "extkbldr" / "test" / "selection.xml"
SELECTION = Path("examples") / SELECTION_SOURCE.name
SHARED_API = "libec2 / libex2"
UX_API = "libex2 · UX"
WIDGET_API = "libexux"
API_GROUPS = ("", SHARED_API, UX_API, WIDGET_API)
APPS = {
    "appcore": "appcore.svg",
    "appdemo": "appdemo-panels.png",
    "appdemo2": "appdemo2-list.png",
    "appcai": "appcai.svg",
    "apptetris": "apptetris-seed7.png",
    "extkbldr": "extkbldr-editor.png",
}
env = Environment(loader=FileSystemLoader(HERE), autoescape=True,
                  undefined=StrictUndefined, trim_blocks=True, lstrip_blocks=True)
md = MarkdownIt("commonmark").enable("table")


@dataclass
class Page:
    source: Path
    lang: str
    section: str
    filename: str
    title: str
    group: str
    headings: list
    tokens: list
    chapter: str = ""

    @property
    def topic(self):
        return self.title.partition(" · ")[2] if self.chapter else self.title

    @property
    def path(self):
        return self.source.parent.relative_to(DOC) / self.filename

    @property
    def is_index(self):
        return self.source.parent == DOC / self.lang

    def href(self, target):
        return os.path.relpath(target.path, self.path.parent).replace(os.sep, "/")


def parse(path):
    lang = path.relative_to(DOC).parts[0]
    is_index = path.parent == DOC / lang
    section = path.stem.removeprefix("index-") if is_index else path.parent.name
    tokens = md.parse(path.read_text(encoding='utf-8'))
    headings, seen = [], set()
    for i, token in enumerate(tokens):
        if token.type == "heading_open":
            label = "".join(c.content for c in tokens[i+1].children
                            if c.type in ("text", "code_inline"))
            slug = re.sub(r"[^\w -]", "", label.lower()).replace(" ", "-")
            if not slug or slug in seen:
                raise ValueError(f"Check heading in {path}: {label}")
            seen.add(slug)
            token.attrSet("id", slug)
            headings.append((token.tag, label, slug))
    if tokens[0].tag != "h1" or tokens[3].type != "paragraph_open":
        raise ValueError(f"Missing document header: {path}")
    name = path.stem
    if is_index:
        return Page(path, lang, section, name + ".html", headings[0][1], "", headings, tokens)
    if name == "README":
        title = {"api": ("API 레퍼런스", "API Reference"), "app": ("APP 예제", "APP Examples")}[section][lang == 'en']
    elif name == "ClassHierarchy":
        title = "클래스 계층도" if lang == "ko" else "Class hierarchy"
    else:
        title = name
    number = ""
    group = ""
    if section == "api" and name not in ("README", "ClassHierarchy"):
        # Use the Library fields, including pages with both shared and UX-only entries.
        paragraphs = [t for t in tokens if t.type == "inline"]
        libs = [value.content for label, value in zip(paragraphs, paragraphs[1:]) if label.content == "**Library**"]
        shared = any("`libec2`" in value for value in libs)
        widgets = any(f"`{WIDGET_API}`" in value for value in libs)
        group = SHARED_API if shared else (WIDGET_API if widgets else UX_API)
    elif section == "app" and name != "README":
        group, sep, number = name.partition("-")
        if group not in APPS or (sep and not re.fullmatch(r"[0-9]{2}", number)):
            raise ValueError(f"Unknown app or chapter: {path}")
        if sep:
            title = headings[0][1]
            if not title.startswith(f"{group} {number} · ") or not title.partition(" · ")[2].strip():
                raise ValueError(f"Chapter title and filename differ: {path}")
    return Page(path, lang, section, "index.html" if name == "README" else name+".html",
                title, group, headings, tokens, number)


def grouped_pages(pages, lang, section):
    """Keep the title list, sidebar and page navigation in the same order."""
    groups = ("", *APPS) if section == "app" else API_GROUPS
    entries = {key: [] for key in groups}
    for page in pages.values():
        if page.lang == lang and page.section == section:
            entries[page.group].append(page)
    for group, items in entries.items():
        items.sort(key=lambda p: (not p.is_index, p.source.stem not in ("README", "Global"), p.source.stem))
        if items:
            yield group, items


def index_markdown(pages, lang, section):
    ko = lang == "ko"
    other = "app" if section == "api" else "api"
    language = "[English](../en/index-{}.md)" if ko else "[한국어](../ko/index-{}.md)"
    label = "문서 목록" if ko else "Index"
    lines = [f"# {section.upper()} {label}", "",
             f"[{other.upper()} {label}](index-{other}.md) · " + language.format(section)]
    for group, items in grouped_pages(pages, lang, section):
        heading = group or ("전체 안내" if ko else "Overview")
        links = [f"[{p.headings[0][1]}]({section}/{p.source.name})" for p in items if not p.is_index]
        if section == "app" and group:
            # The app manual introduces its numbered walkthroughs.
            heading = links.pop(0)
        lines.extend(["", "## " + heading, ""])
        lines.extend("- " + link for link in links)
    if section == "api":
        title = widget_tree.TITLE[lang]
        hint = ("위젯 이름을 누르면 그 클래스의 문서가 열립니다." if ko else
                "Select a widget name to open its class reference.")
        original = "원본 보기" if ko else "View original"
        lines.extend(["", f"## {title}", "", hint, "", f"![{title}]({widget_tree.IMAGE})",
                      "", f"[{original}]({widget_tree.IMAGE})"])
    return "\n".join(lines) + "\n"


@cache
def intro_posts(intro):
    """Use the board column, independently of reading order and blog publication."""
    posts = {}
    for row in (intro / "README.md").read_text(encoding="utf-8").splitlines():
        if not re.match(r"\| \d{2} \|", row):
            continue
        _, article, board, _ = row.strip("|").split("|")
        source = re.search(r"\]\(([\w-]+\.md)\)", article)
        if not source:
            raise ValueError(f"Missing intro article in {row}")
        if board.strip() in {"게시 전", "Unpublished"}:
            continue
        name = source[1]
        link = re.search(r"\]\((https://api\.execunix\.net/board/[^)]+)\)", board)
        if not link or name in posts:
            raise ValueError(f"Check board link in {row}")
        # The two reference lists contain only links to the manuals.
        if name not in ("ref-api.md", "ref-app.md"):
            lines = (intro / name).read_text(encoding="utf-8").splitlines()
            navigation = next((line for line in lines if "](README.md) · " in line), "")
            if f"]({link[1]})" not in navigation:
                raise ValueError(f"Board link differs from the intro index in {name}")
        posts[name] = link[1]
    return posts


def resolve_link(page, href, pages):
    url = urlsplit(href)
    if url.scheme in {"http", "https"}:
        return href
    if url.scheme or url.netloc or url.query:
        raise ValueError(f"Unsupported URL: {href}")
    dest = (page.source.parent / unquote(url.path)).resolve() if url.path else page.source
    if not dest.exists() or not dest.is_relative_to(REPO):
        raise ValueError(f"Missing link in {page.source}: {href}")
    anchor = unquote(url.fragment)
    if dest in pages:
        target = pages[dest]
        if anchor and not any(anchor == h[2] for h in target.headings):
            raise ValueError(f"Missing heading in {dest}: {anchor}")
        link = page.href(target) if url.path else ""
    elif page.is_index and href == widget_tree.IMAGE:
        link = href
    elif dest.suffix in (".svg", ".png") and dest.is_relative_to(page.source.parent / "img"):
        link = dest.relative_to(page.source.parent).as_posix()
    elif dest == SELECTION_SOURCE:
        link = os.path.relpath(SELECTION, page.path.parent)
    elif dest.parent in (INTRO, INTRO / "en") and not anchor and dest.name in intro_posts(dest.parent):
        link = intro_posts(dest.parent)[dest.name]
    else:
        kind = "tree" if dest.is_dir() else "blob"
        link = f"{GITHUB}/{kind}/main/" + quote(dest.relative_to(REPO).as_posix())
    return link.replace(os.sep, "/") + ("#" + anchor if anchor else "")


def snippet(tokens, idx, options, env):
    token = tokens[idx]
    lang = token.info.strip() or "text"
    label = {"cpp": "C++", "sh": "Shell", "powershell": "PowerShell", "text": "Text"}.get(lang, lang)
    body = highlight(token.content, get_lexer_by_name(lang, stripnl=False), HtmlFormatter(nowrap=True))
    copy = "복사" if env["ko"] else "Copy"
    return (f'<div class="snippet"><div><span>{escape(label)}</span>'
            f'<button type="button" class="copy" hidden>{copy}</button></div>'
            f'<pre tabindex="0"><code>{body}</code></pre></div>\n')


def illustration(tokens, idx, options, env):
    # Reserve space for lazy images before the browser jumps to a fragment.
    token = tokens[idx]
    src = token.attrGet("src")
    if src == widget_tree.IMAGE:
        # SVG links are inert in an img. Only inline the diagram generated here.
        svg = widget_tree.diagram("ko" if env["ko"] else "en", inline=True)
        return f'<span class="widget-chart">{svg}</span>'
    path = env["source_dir"]/src
    if path.suffix == ".svg":
        svg = ET.parse(path).getroot()
        width, height = int(svg.get("width")), int(svg.get("height"))
    else:
        with path.open("rb") as stream:
            width, height = struct.unpack(">II", stream.read(24)[16:24])
    token.attrSet("width", width)
    token.attrSet("height", height)
    token.attrSet("loading", "lazy")
    img = md.renderer.image(tokens, idx, options, env)
    label = "원본 보기" if env["ko"] else "View original"
    return f'<a class="original" href="{escape(src)}">{img}<span>{label} ↗</span></a>'


md.renderer.rules.update({
    "fence": snippet,
    "image": illustration,
    "table_open": lambda *_: '<div class="sheet"><table>\n',
    "table_close": lambda *_: '</table></div>\n',
})


def render(page, other, pages, versions):
    ko = page.lang == "ko"
    tokens = page.tokens
    ctx = {"ko": ko, "source_dir": page.source.parent}
    if [t for t, *_ in page.headings] != [t for t, *_ in other.headings]:
        raise ValueError(f"Translation headings out of sync: {page.source}")
    alt_ids = iter(other.headings)
    for i, tok in enumerate(tokens):
        if tok.type == "heading_open":
            tok.attrSet("data-alt", next(alt_ids)[2])
        if tok.type == "html_block":
            raise ValueError(f"Unexpected HTML in {page.source}")
        if tok.type != "inline":
            continue
        for child in tok.children:
            if child.type == "html_inline" and child.content != "<br>":
                raise ValueError(f"Unexpected HTML: {child.content}")
            if child.type in ("link_open", "image"):
                key = "href" if child.type == "link_open" else "src"
                child.attrSet(key, resolve_link(page, child.attrGet(key), pages))
                if child.attrGet("href") == widget_tree.IMAGE:
                    child.attrSet("class", "tree-original")
        if tok.children and tok.children[0].type == "strong_open" and len(tok.children) == 3:
            if tokens[i-1].type == "paragraph_open":
                tokens[i-1].attrSet("class", "field")
    # Move the Markdown navigation bar to the page header, sidebar and footer.
    links = []
    for n, c in enumerate(tokens[4].children):
        if c.type == 'link_open':
            links.append((tokens[4].children[n+1].content, c.attrGet('href')))
    other_url = page.href(other)
    if links[-1][1] != other_url:
        raise ValueError(f"Missing language link: {page.source}")
    shortcuts = [(name, url) for name, url in links if url.startswith('#')]
    resources = [(name, url) for name, url in links if url.startswith('https:')]
    body = tokens[6:]
    if page.chapter:
        # The web header and pagers replace the Markdown chapter links.
        body = body[:-3]
    cards = []
    if page.section == "app" and page.filename == "index.html":
        # The four columns of the application index become illustrated entries.
        start = next(i for i, t in enumerate(body) if t.type == 'table_open')
        end = next(i for i, t in enumerate(body) if t.type == 'table_close')
        row = []
        for t in body[start:end]:
            if t.type == 'tr_open':
                row = []
            if t.type == 'inline':
                row.append(md.renderer.renderInline(t.children, md.options, ctx))
            if t.type == 'tr_close' and row and '<a ' in row[0]:
                name = next(k for k in APPS if f'href="{k}.html"' in row[0])
                cards.append((name, APPS[name], *row[1:]))
        if [item[0] for item in cards] != list(APPS):
            raise ValueError("Check application index")
        body = body[end+1:]
    content = md.renderer.render(body, md.options, ctx)
    groups = list(grouped_pages(pages, page.lang, page.section))
    siblings = [item for _, entries in groups for item in entries]
    at = siblings.index(page)
    return env.get_template("page.html").render(
        page=page, ko=ko, other=other, alternate=other_url, content=content, versions=versions,
        groups=groups,
        previous=siblings[at-1] if at else None,
        following=siblings[at+1] if at+1 < len(siblings) else None,
        shortcuts=shortcuts, resources=resources, cards=cards,
        titles={s: pages[DOC/page.lang/s/'README.md'].title for s in SECTIONS})


def check_chapters(pages):
    """Check the chapter sequence and the Markdown navigation before rewriting URLs."""
    def links(tokens):
        return [c.attrGet("href") for t in tokens if t.type == "inline"
                for c in t.children if c.type == "link_open"]

    for lang in LANGS:
        for app in APPS:
            home = DOC / lang / "app" / f"{app}.md"
            contents = links(pages[home].tokens)
            chapters = sorted(p for p in pages if p.parent == home.parent and pages[p].chapter
                              and pages[p].group == app)
            if not chapters:
                raise ValueError(f"No chapters for {home}")
            sequence = ["README.md", *(p.name for p in chapters), "README.md"]
            for i, path in enumerate(chapters, 1):
                if path.name != f"{app}-{i:02d}.md" or path.name not in contents:
                    raise ValueError(f"Missing chapter or index link: {path}")
                footer = pages[path].tokens[-3:]
                expected = [sequence[i-1], home.name, sequence[i+1]]
                if footer[0].type != "paragraph_open" or links(footer) != expected:
                    raise ValueError(f"Check previous, contents and next links in {path}")


def build(out):
    files = sorted(path for lang in LANGS for kind in SECTIONS
                   for path in (DOC/lang/kind).glob('*.md'))
    pages = {p: parse(p) for p in files}
    check_chapters(pages)
    for lang in LANGS:
        tree = DOC / lang / widget_tree.IMAGE
        svg = widget_tree.diagram(lang, markdown=True)
        if not tree.is_file() or tree.read_text(encoding="utf-8") != svg:
            tree.write_text(svg, encoding="utf-8")
        for section in SECTIONS:
            path = DOC / lang / f"index-{section}.md"
            source = index_markdown(pages, lang, section)
            if not path.is_file() or path.read_text(encoding="utf-8") != source:
                path.write_text(source, encoding="utf-8")
            pages[path] = parse(path)
    assets = out/'assets'
    assets.mkdir(parents=True, exist_ok=True)
    (out/SELECTION.parent).mkdir(exist_ok=True)
    shutil.copyfile(SELECTION_SOURCE, out/SELECTION)
    versions = {}
    for file in ('site.css', 'site.js'):
        shutil.copyfile(HERE/file, assets/file)
        versions[file] = hashlib.sha256((assets/file).read_bytes()).hexdigest()[:12]
    for lang in LANGS:
        for kind in SECTIONS:
            images = out/lang/kind/'img'
            images.mkdir(parents=True)
            for image in (DOC/lang/kind/'img').iterdir():
                if image == DOC/lang/widget_tree.IMAGE:
                    (images/image.name).write_text(widget_tree.diagram(lang), encoding="utf-8")
                elif image.suffix in {'.png', '.svg'}:
                    shutil.copyfile(image, images/image.name)
    for page in pages.values():
        other_lang = 'en' if page.lang == 'ko' else 'ko'
        other = pages[DOC / other_lang / page.source.relative_to(DOC / page.lang)]
        if page.group != other.group:
            raise ValueError(f"Translation groups out of sync: {page.source}")
        html = render(page, other, pages, versions)
        (out/page.path).write_text(html, encoding='utf-8')
    for lang in LANGS:
        api = out/lang/'api'
        for old, new in API_RENAMES.items():
            if not (api/f'{new}.html').is_file():
                raise ValueError(f"Missing redirect target for {old}: {new}")
            with (api/f'{old}.html').open('x', encoding='utf-8') as file:
                file.write(redirect_html(lang, new))
    (out/'index.html').write_text(
        '<!doctype html><html lang="ko"><meta charset="utf-8"><title>EXTK.API</title>'
        '<meta http-equiv="refresh" content="0;url=ko/index-api.html">'
        '<a href="ko/index-api.html">API 레퍼런스</a> · <a href="ko/index-app.html">APP 예제</a>'
        ' · <a href="en/index-api.html">English</a></html>\n', encoding='utf-8')
    print(f"Rendered {len(pages)} documents for {len(LANGS)} languages", flush=True)


def package(target):
    archive = target.parent/'extk-refdoc-web.zip'
    with ZipFile(archive, 'w', compression=ZIP_DEFLATED) as bundle:
        for path in sorted(target.rglob('*')):
            if path.is_file():
                bundle.write(path, path.relative_to(target.parent))
        for name in ('README.md', 'README.en.md', 'theme/refdoc-links.patch'):
            bundle.write(HERE/name, name)
    print(archive)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--zip', action='store_true', help='Package the site, theme patch and deployment guide')
    args = parser.parse_args()
    target = ROOT/'out'/'refdoc'
    target.parent.mkdir(exist_ok=True)
    with TemporaryDirectory(dir=target.parent) as work:
        staged = Path(work)/'refdoc'
        build(staged)
        subprocess.run([sys.executable, '-B', str(HERE/'check.py'), str(staged)], check=True)
        if target.exists():
            target.rename(Path(work)/'previous')
        try:
            staged.rename(target)
        except OSError:
            previous = Path(work)/'previous'
            if previous.exists():
                previous.rename(target)
            raise
    print(target)
    if args.zip:
        package(target)
