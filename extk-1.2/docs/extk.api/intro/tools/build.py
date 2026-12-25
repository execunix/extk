#!/usr/bin/env python3
"""Build the libex2 board and Blogger fragments and a local HTML preview."""
import argparse
from functools import lru_cache
from html import escape
from pathlib import Path
import re
from urllib.parse import quote, unquote, urlsplit
from zipfile import ZIP_DEFLATED, ZipFile

from markdown_it import MarkdownIt

from render_diagrams import INTRO, OUT, render as render_png


HERE = Path(__file__).resolve().parent
ROOT = INTRO.parents[3]  # repository root
BLOG = OUT.parent / "app"
PREVIEW = OUT.parent / "preview"
GITHUB = "https://github.com/execunix/extk"
MD = MarkdownIt("commonmark").enable("table")
# Keep the existing Blogger filenames for the seven cross-posted guides.
BLOG_POSTS = {
    "01": "libex2-api",
    "02": "appdemo-guide",
    "03": "excallback-guide",
    "04": "exwatch-guide",
    "05": "exrender-guide",
    "06": "exwidget-tree-guide",
    "07": "mkcore-build-guide",
}
# The board editor strips style blocks. Put the essential formatting on each tag.
STYLES = {
    "h2": "font-size:20px;margin:32px 0 14px;color:#173b62;",
    "h3": "font-size:17px;margin:22px 0 10px;",
    "ol": "padding-left:28px;list-style-type:decimal;margin:12px 0 18px;",
    "ul": "padding-left:28px;list-style-type:disc;margin:12px 0 18px;",
    "blockquote": "padding:10px 16px;background:#f1f6fc;border-left:4px solid #3378b3;margin:15px 0;",
    "table": "width:100%;font-size:14px;line-height:1.82;border-collapse:collapse;word-break:keep-all;overflow-wrap:normal;",
    "thead": "background:#e3edf8;color:#163b62;",
    "pre": "font-size:14px;line-height:1.82;overflow-x:auto;padding:12px;background:#172e48;color:white;",
}


def article_links():
    """Read both publication URLs from the same index as the Markdown guides."""
    index = (INTRO / "README.md").read_text(encoding="utf-8")
    links = {}
    for line in index.splitlines():
        if not re.match(r"\| \d{2} \|", line):
            continue
        filename, board, blog = re.findall(r"\]\(([^)]+)\)", line)
        links[filename] = {"board": board, "blog": blog}
    return links


@lru_cache(maxsize=None)
def sections(path):
    tokens = MD.parse(path.read_text(encoding="utf-8"))
    headings = {}
    for i, token in enumerate(tokens):
        if token.tag == "h1" or token.type != "heading_open":
            continue
        label = "".join(c.content for c in tokens[i + 1].children)
        slug = re.sub(r"[^\w -]", "", label.lower()).replace(" ", "-")
        if not slug or slug in headings:
            raise ValueError(f"{path}: check heading {label}")
        headings[slug] = label
    return headings


def resolve(href, mode, links, source):
    url = urlsplit(href)
    if url.scheme in ("http", "https"):
        return href
    dest = (INTRO / unquote(url.path)).resolve() if url.path else source
    if not dest.is_relative_to(ROOT) or not dest.exists():
        raise ValueError(f"Invalid source link: {href}")
    fragment = url.fragment
    if dest.parent == INTRO and dest.name in links:
        if not url.path:
            target = ""
        elif mode == "preview" and dest.stem.startswith("libex2-"):
            target = dest.with_suffix(".html").name
        else:
            target = links[dest.name]["blog" if mode == "blog" else "board"]
        if fragment:
            label = sections(dest).get(unquote(fragment))
            if label is None:
                raise ValueError(f"{source}: missing section {href}")
            if mode == "board":
                # The board removes heading IDs. Use the heading as a text fragment.
                # Its URL filter also decodes %2D. The numbered heading alone
                # uniquely identifies the section without the hyphenated target.
                label = re.sub(r" \(target-(?:ar|so)\)$", "", label)
                fragment = "bo_v_con:~:text=" + quote(label, safe="").replace("-", "%2D")
    else:
        kind = "tree" if dest.is_dir() else "blob"
        target = f"{GITHUB}/{kind}/develop/" + quote(dest.relative_to(ROOT).as_posix())
    return target + ("#" + fragment if fragment else "")


def render(path, mode, links, image_base):
    tokens = MD.parse(path.read_text(encoding="utf-8"))
    if len(tokens) < 6 or tokens[0].tag != "h1" or not tokens[1].content.startswith(f"[{path.stem}] "):
        raise ValueError(f"{path}: title and filename differ")
    title = tokens[1].content
    # The publication platform supplies its own heading. Keep navigation at the end.
    if (not tokens[4].content.startswith("[전체 목록](README.md)")
            or links[path.name]["board"] not in tokens[4].content):
        raise ValueError(f"{path}: missing article navigation")
    tokens = tokens[6:]
    anchors = iter(sections(path))
    diagrams = []
    for i, token in enumerate(tokens):
        if token.type == "heading_open" and mode != "board":
            token.attrSet("id", next(anchors))
        if mode == "board" and token.nesting == 1 and token.tag in STYLES:
            token.attrSet("style", STYLES[token.tag])
            if token.tag == "table":
                token.attrSet("border", "1")
                token.attrSet("cellpadding", "6")
        for child in token.children or []:
            if child.type == "link_open":
                href = child.attrGet("href")
                child.attrSet("href", resolve(href, mode, links, path))
            elif child.type == "image":
                source = INTRO / child.attrGet("src")
                prefix = f"{path.stem}-{len(diagrams)+1:02d}-"
                if (source.parent != INTRO / "img" or source.suffix != ".svg"
                        or not source.name.startswith(prefix) or not child.content.strip()):
                    raise ValueError(f"{path}: check diagram {source.name} and alt text")
                diagrams.append(source)
                png = OUT / path.stem / source.with_suffix(".png").name
                base = image_base or ("." if mode == "board" else "../intro")
                url = escape(f"{base}/{png.relative_to(OUT).as_posix()}")
                number = prefix[len("libex2-"):-1]
                child.type = "html_inline"
                child.content = (f'<img src="{url}" alt="{escape(child.content)}" width="920" '
                                 'style="max-width:100%;height:auto;" /><br />'
                                 f'<a href="{url}" style="color:#12579c;">그림 {number} 원본 보기</a>')
                tokens[i-1].attrSet("style", "margin:22px auto;text-align:center;")

    body = MD.renderer.render(tokens, MD.options, {})
    if mode == "board":
        body = body.replace("<pre>", f'<pre style="{STYLES["pre"]}">')
        # Collapse markup between table cells without changing any code samples.
        body = re.sub(r"(</(?:th|td|tr)>)\n(?=<)", r"\1", body)
        body = body.replace("<table ", '<div style="overflow-x:auto;"><table ').replace("</table>", "</table></div>")
    part = int(path.stem[-2:])
    nav = []
    for n, label in [(part-1, "이전 글"), (part+1, "다음 글")]:
        if n == 0:
            continue
        filename = f"libex2-{n:02d}.md" if n <= len(BLOG_POSTS) else "appdemo2-01.md"
        url = escape(resolve(filename, mode, links, path))
        nav.append(f'<a href="{url}" style="color:#12579c;">{label} · {filename[:-3]}</a>')
    body += '<p style="margin-top:32px;border-top:1px solid #ceddeb;padding-top:14px;">' + " · ".join(nav) + "</p>"
    return title, body, diagrams


def preview_page(css, title, body, home=False):
    nav = "EXTK 1.2" if home else '<a href="index.html">← libex2 전체 목록</a>'
    return (f'<!doctype html><html lang="ko"><meta charset="utf-8"><title>{escape(title)}</title>'
            '<meta name="viewport" content="width=device-width,initial-scale=1">'
            f'<style>{css}body{{max-width:920px;margin:auto;padding:20px;font-family:sans-serif}}'
            'nav{padding:10px 0;border-bottom:2px solid #173b62;color:#173b62;font-weight:bold}'
            'nav a{text-decoration:none}h1{color:#173b62;word-break:keep-all}'
            '.guide{display:block;padding:14px 4px;border-bottom:1px solid #ceddeb;text-decoration:none}'
            '.guide:hover{background:#eef5fc}.guide small{display:block;color:#506682}</style>'
            f'<body class="exdoc"><nav>{nav}</nav><h1>{escape(title)}</h1>{body}</body></html>\n')


def build(image_base, make_zip):
    links = article_links()
    css = (HERE / "blog.css").read_text(encoding="utf-8")
    files = []
    contents = []
    for directory in (BLOG, OUT, PREVIEW):
        directory.mkdir(parents=True, exist_ok=True)
    for number, slug in BLOG_POSTS.items():
        name = f"libex2-{number}"
        source = INTRO / f"{name}.md"
        if source.name not in links:
            raise ValueError(f"Missing {name} in intro/README.md")
        title, board, diagrams = render(source, "board", links, image_base)
        if set(diagrams) != set((INTRO / "img").glob(f"{name}-*.svg")):
            raise ValueError(f"{source}: check for unreferenced diagrams")
        files.extend(render_png(svg) for svg in diagrams)
        _, blog, _ = render(source, "blog", links, image_base)
        _, local, _ = render(source, "preview", links, "")
        outputs = {
            OUT / f"{name}-제목.txt": title + "\n",
            OUT / f"{name}.html": (f'<div style="font-size:14px;line-height:1.82;color:#21334a;'
                                   f'overflow-wrap:anywhere;">\n{board}</div>\n'),
            BLOG / f"{slug}.html": f'<style>\n{css}</style>\n<div class="exdoc">\n{blog}</div>\n',
            PREVIEW / f"{name}.html": preview_page(css, title, local),
        }
        for path, content in outputs.items():
            path.write_text(content, encoding="utf-8")
            files.append(path)
        contents.append(f'<a class="guide" href="{name}.html"><strong>{escape(title)}</strong>'
                        f'<small>도식 {len(diagrams)}개 · 게시판 {int(number)}번 · 블로그 {slug}.html</small></a>')
        print(f"{name}: {len(diagrams)} diagrams, {(OUT / (name+'.html')).stat().st_size} board bytes")
    index = PREVIEW / "index.html"
    index.write_text(preview_page(css, "libex2와 appdemo", "\n".join(contents), home=True), encoding="utf-8")
    if make_zip:
        output = OUT.parent / "libex2-01-07.zip"
        with ZipFile(output, "w", ZIP_DEFLATED) as archive:
            for path in [index, *files]:
                archive.write(path, path.relative_to(OUT.parent))
            archive.writestr("게시안내.txt", (
                "압축을 풀고 preview/index.html에서 각 편을 열어 보세요.\n"
                "제목은 intro/*-제목.txt, 게시판 본문은 intro/*.html, 블로그 본문은 app/*.html에 있습니다.\n"
                "그림은 intro/ 아래 편별 폴더의 1배 PNG입니다. 원본 보기 링크와 그림은 같은 파일을 사용합니다.\n"
                + (f"게시용 그림 주소의 기준 경로는 {image_base}입니다.\n" if image_base else
                   "현재 그림은 상대 경로입니다. 게시 전 PNG를 올리고 본문에서 이미지와 원본 보기 주소를 함께 바꾸세요.\n"
                   "편별 폴더를 그대로 올렸다면 build.py --image-base 옵션으로 상위 폴더의 공개 주소를 지정할 수 있습니다.\n")
            ))
        print(output)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--image-base", default="", help="Public URL of the directory containing libex2-01/ etc.")
    parser.add_argument("--zip", action="store_true", help="Bundle the seven guides, previews and images")
    args = parser.parse_args()
    base = urlsplit(args.image_base)
    if args.image_base and (base.scheme not in ("http", "https") or not base.netloc or base.query or base.fragment):
        parser.error("--image-base requires an HTTP or HTTPS directory URL")
    build(args.image_base.rstrip("/"), args.zip)
