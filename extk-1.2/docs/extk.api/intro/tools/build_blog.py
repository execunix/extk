#!/usr/bin/env python3
"""Build a local Blogger publication package. Never sends data to the blog."""
import argparse
from copy import deepcopy
from dataclasses import dataclass
from html import escape
import json
from pathlib import Path
import re
from urllib.parse import unquote, urlsplit
from zipfile import ZIP_DEFLATED, ZipFile

from blog_notes import NOTES, note_parts
from build import HERE, INTRO, MD, Edition, article_url, local_target, render, resolve, sections
from render_diagrams import OUT, render as render_png


BOARD = "https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id="
BLOG_URL = re.compile(r"https://www\.execunix\.net/20\d\d/(?:0[1-9]|1[0-2])/[\w%-]+\.html")


@dataclass
class Post:
    number: int
    source: Path
    title: str
    board: str
    blog: str = ""
    tokens: list = None
    part: int = 1
    count: int = 1

    @property
    def key(self):
        return f"{self.number:02d}"

    def link(self, preview, fragment=""):
        if preview:
            return article_url(self.key + ".html", fragment, self.source)
        return article_url(self.blog or self.board, fragment, self.source, board=not self.blog)


def note_links():
    """Read the Korean publication table. Split notes have one row per post."""
    links = {}
    for row in (NOTES / "README.md").read_text(encoding="utf-8").splitlines():
        if not re.match(r"\| \d+ \|", row):
            continue
        number, article, board, blog = (cell.strip() for cell in row.strip("|").split("|"))
        source = re.search(r"\]\(([\w-]+\.md)(?:#[^)]+)?\)$", article)
        if not source or number != str(len(links) + 31):
            raise ValueError(f"Check the development note number and source in {row}")
        entry = {"source": source[1]}
        for name, field in (("board", board), ("blog", blog)):
            if name == "blog" and field == "게시 전":
                continue
            link = re.search(r"\]\((https://[^)]+)\)$", field)
            if not link:
                raise ValueError(f"Check the {name} URL in {row}")
            entry[name] = link[1]
        links[int(number)] = entry
    return links


def catalogue(edition, urls):
    """Use the existing intro index and the confirmed board order for note parts."""
    posts = []
    for name, links in edition.links.items():
        source = INTRO / name
        title = source.read_text(encoding="utf-8").splitlines()[0][2:]
        posts.append(Post(len(posts) + 1, source, title, links["board"], links.get("blog", "")))
    if len(posts) != 30:
        raise ValueError("Check the introduction series before assigning note numbers")
    notes = note_links()
    for source, title, part, count, tokens in note_parts():
        number = len(posts) + 1
        entry = notes.get(number)
        if not entry or entry["source"] != source.name:
            raise ValueError(f"Check the publication row for {number}: {source.name}")
        posts.append(Post(number, source, title, entry["board"], entry.get("blog", ""), tokens, part, count))

    if len(posts) != 54 or len(notes) != 24 or set(urls) - {p.key for p in posts}:
        raise ValueError("Check the 54 post numbers")
    assigned = set()
    for post in posts:
        url = urls.get(post.key, "")
        if post.board != BOARD + str(post.number):
            raise ValueError(f"{post.key}: check board order")
        if post.blog and url and post.blog != url:
            raise ValueError(f"{post.key}: existing permalink differs from the index")
        if not isinstance(url, str):
            raise ValueError(f"{post.key}: expected a permalink or an empty string")
        post.blog = post.blog or url
        if not post.blog and post.number > 20:
            continue
        if not BLOG_URL.fullmatch(post.blog) or post.blog in assigned:
            raise ValueError(f"{post.key}: invalid or repeated permalink {post.blog}")
        assigned.add(post.blog)
    return posts


def destinations(posts):
    """Index each heading before resolving links, including links within a split note."""
    targets = {}
    for post in posts:
        if post.part == 1:
            targets[post.source, ""] = post
        if post.tokens is not None:
            ids = [t.attrGet("id") for t in post.tokens if t.type == "heading_open"]
        else:
            ids = sections(post.source)
        for slug in ids:
            if not slug or (post.source, slug) in targets:
                raise ValueError(f"{post.key}: invalid or repeated heading {slug}")
            targets[post.source, slug] = post
    return targets


def note_body(post, edition, posts, targets, preview):
    tokens = deepcopy(post.tokens)
    for token in tokens:
        for child in token.children or []:
            if child.type not in ("image", "link_open"):
                continue
            attr = "src" if child.type == "image" else "href"
            href = child.attrGet(attr)
            url = urlsplit(href)
            if url.scheme:
                continue
            dest = local_target(NOTES, url.path) if url.path else post.source
            if dest.parent == NOTES / "img":
                target = edition.blog_images[dest.with_suffix(".png").name]
            elif (dest, "") in targets:
                key = dest, unquote(url.fragment)
                if key not in targets:
                    raise ValueError(f"{post.source}: invalid article link {href}")
                other = targets[key]
                if other is post and url.fragment:
                    target = article_url("", url.fragment, dest)
                else:
                    target = other.link(preview, url.fragment)
            else:
                target = resolve(href, "blog", edition, post.source)
            child.attrSet(attr, target)
    body = MD.renderer.render(tokens, MD.options, {})
    if post.part != 1:
        language = resolve("en/" + post.source.name, "blog", edition, post.source)
        body = f'<p><a href="{escape(language)}">English</a></p>\n' + body
    nav = []
    for index, label in ((post.number - 2, "이전 글"), (post.number, "다음 글")):
        if index < len(posts):
            neighbor = posts[index]
            nav.append(f'<a href="{escape(neighbor.link(preview))}">{label} · {escape(neighbor.title)}</a>')
    return body + '<p class="note-nav">' + " · ".join(nav) + "</p>\n"


def generate(edition, posts, preview):
    targets = destinations(posts)
    for post in posts:
        if post.source.parent == INTRO:
            edition.links[post.source.name]["blog"] = post.key + ".html" if preview else post.blog
    for post in posts:
        if post.tokens is None:
            _, body, _ = render(post.source, "blog", edition)
        else:
            body = note_body(post, edition, posts, targets, preview)
        yield post, body


def build_blog(root, urls, require_complete=False):
    edition = Edition(INTRO, OUT, "")
    edition.blog_images = json.loads((HERE / "blog_images.json").read_text(encoding="utf-8"))
    posts = catalogue(edition, urls)
    pending = [p.key for p in posts if not p.blog]
    if require_complete and pending:
        raise ValueError("Missing Blogger URLs: " + ", ".join(pending))

    # New and renumbered diagrams have no published URL yet. Keep their
    # image and original links usable from both posts/ and preview/.
    local_images = {}
    for source in sorted((INTRO / "img").glob("*.svg")):
        name = source.with_suffix(".png").name
        if name not in edition.blog_images:
            path = render_png(source, root / "images")
            relative = path.relative_to(root).as_posix()
            edition.blog_images[name] = "../" + relative
            local_images[relative] = path

    css = (HERE / "blog.css").read_text(encoding="utf-8")
    head = ('<!doctype html><html lang="ko"><meta charset="utf-8">'
            '<meta name="viewport" content="width=device-width,initial-scale=1">'
            f'<style>{css}body{{max-width:920px;margin:auto;padding:20px;font-family:sans-serif}}</style>')
    files = {}
    index = []
    listing = ["# EXTK 게시글 목록", "",
               "| 번호 | 제목 | 블로그 | 게시판 |", "|---|---|---|---|"]
    for post, body in generate(edition, posts, False):
        key = post.key
        files[f"posts/{key}.txt"] = post.title + "\n"
        files[f"posts/{key}.html"] = f'<style>\n{css}</style>\n<div class="exdoc">\n{body}</div>\n'
        url = f"[블로그 원문]({post.blog})" if post.blog else "게시 전"
        listing.append(f"| {key} | {post.title} | {url} | [게시판 원문]({post.board}) |")
    for post, body in generate(edition, posts, True):
        title = escape(post.title)
        key = post.key
        index.append(f'<li><a href="{key}.html">{title}</a></li>')
        files[f"preview/{key}.html"] = (
            f'{head}<title>{title}</title><body class="exdoc"><a href="index.html">전체 54편</a>'
            f'<h1>{title}</h1>{body}</body></html>\n')
    files["preview/index.html"] = (head + '<title>EXTK</title><body class="exdoc">'
                                   '<h1>EXTK 블로그 게시 순서</h1><ol>' + "\n".join(index) + "</ol></body></html>\n")
    files["links.md"] = "\n".join(listing) + "\n"
    files["urls.json"] = json.dumps({p.key: p.blog for p in posts}, indent=2) + "\n"

    root.mkdir(exist_ok=True, parents=True)
    with ZipFile(root / "blog.zip", "w", ZIP_DEFLATED) as archive:
        for name, text in files.items():
            path = root / name
            path.parent.mkdir(exist_ok=True, parents=True)
            path.write_bytes(text.encode("utf-8"))
            archive.write(path, name)
        for name, path in local_images.items():
            archive.write(path, name)
            files[name] = path.read_bytes()
    print(f"{root / 'blog.zip'}: {len(posts)} posts, {len(pending)} pending permalinks")
    return files


def unique_urls(pairs):
    result = dict(pairs)
    if len(result) != len(pairs):
        raise ValueError("Repeated post number in URL file")
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--urls", type=Path, help="JSON map of post numbers to confirmed Blogger URLs")
    parser.add_argument("--require-complete", action="store_true", help="Reject missing permalinks")
    args = parser.parse_args()
    data = json.loads(args.urls.read_text(encoding="utf-8-sig"), object_pairs_hook=unique_urls) if args.urls else {}
    if not isinstance(data, dict):
        parser.error("Expected a JSON object")
    build_blog(OUT.parent / "blog", data, args.require_complete)
