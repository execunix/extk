#!/usr/bin/env python3
"""Build board and preview pages in the intro index order, plus Blogger guides."""
import argparse
from functools import lru_cache
from html import escape
from pathlib import Path
import re
from urllib.parse import quote, unquote, urlsplit
from zipfile import ZIP_DEFLATED, ZipFile

from markdown_it import MarkdownIt

from render_diagrams import INTRO, OUT, SERIES, png_path, render as render_png


HERE = Path(__file__).resolve().parent
ROOT = INTRO.parents[3]  # repository root
BLOG = OUT.parent / "app"
PREVIEW = OUT.parent / "preview"
GITHUB = "https://github.com/execunix/extk"
REFDOC = INTRO.parents[1] / "refdoc"
REFERENCE_LISTS = ("ref-api.md", "ref-app.md")
PREVIEW_SECTIONS = {
    "libec2-01": "콘솔 · libec2와 appcore",
    "libex2-01": "사용자 경험(UX) · libex2와 appdemo, appdemo2",
    "ref-api": "한영 레퍼런스",
}
MD = MarkdownIt("commonmark").enable("table")
# Guides in reading order. Keep the Blogger filenames of the published posts.
BLOG_POSTS = {
    "libec2-01": "libec2-start-guide",
    "libec2-02": "libec2-callback-guide",
    "libec2-03": "libec2-watch-guide",
    "libec2-04": "libec2-timer-guide",
    "appcore-01": "appcore-overview",
    "appcore-02": "appcore-architecture",
    "appcore-03": "appcore-udp-client",
    "appcore-04": "appcore-build",
    "libex2-01": "libex2-api",
    "libex2-02": "excallback-guide",
    "libex2-03": "exwatch-guide",
    "libex2-04": "exrender-guide",
    "libex2-05": "exwidget-tree-guide",
    "libex2-06": "mkcore-build-guide",
    "appdemo-01": "appdemo-guide",
    "appdemo-02": "appdemo-threads-guide",
    "appdemo-03": "appdemo-patterns-guide",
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
        if not re.match(r"\| \d+ \|", line):
            continue
        number, article, board, blog = (cell.strip() for cell in line.strip("|").split("|"))
        source = re.search(r"\]\(([\w-]+\.md)\)$", article)
        if not source or source[1] in links or number != f"{len(links)+1:02d}":
            raise ValueError(f"Check the article and publication number in {line}")
        title = (INTRO / source[1]).read_text(encoding="utf-8").splitlines()[0].removeprefix("# ")
        if article != f"[{title}]({source[1]})":
            raise ValueError(f"Article title differs from intro/README.md: {source[1]}")
        urls = {}
        for key, cell in (("board", board), ("blog", blog)):
            if cell == "게시 전":
                continue
            url = re.search(r"\]\((https://[^)]+)\)$", cell)
            if not url:
                raise ValueError(f"Check the {key} URL of {source[1]}")
            urls[key] = url[1]
        links[source[1]] = urls
    if set(links) != {p.name for p in INTRO.glob("*.md") if p.name != "README.md"}:
        raise ValueError("Check the article list in intro/README.md")
    # Publication numbers span all series. File numbers restart at 01 in each.
    expected = []
    for series in SERIES:
        count = sum(name.startswith(series + "-") for name in links)
        expected.extend(f"{series}-{n:02d}.md" for n in range(1, count+1))
    expected.extend(REFERENCE_LISTS)
    for number, (actual, wanted) in enumerate(zip(links, expected), 1):
        if actual != wanted:
            raise ValueError(f"Publication {number:02d}: expected {wanted}, found {actual}")
    if len(links) != len(expected):
        raise ValueError("Check the series and reference lists in intro/README.md")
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
    target = None
    if dest.parent == INTRO and dest.name in links:
        if not url.path:
            target = ""
        elif mode == "preview":
            target = dest.with_suffix(".html").name
        else:
            target = links[dest.name].get("blog" if mode == "blog" else "board")
    if source.name in REFERENCE_LISTS and dest.is_relative_to(REFDOC):
        page = dest.relative_to(REFDOC).with_suffix(".html")
        if page.name == "README.html":
            page = page.with_name("index.html")
        target = "https://api.execunix.net/board/refdoc/" + quote(page.as_posix())
    if target is not None:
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
        # Sources and unpublished guides open on GitHub.
        kind = "tree" if dest.is_dir() else "blob"
        target = f"{GITHUB}/{kind}/main/" + quote(dest.relative_to(ROOT).as_posix())
    return target + ("#" + fragment if fragment else "")


def render(path, mode, links, image_base):
    tokens = MD.parse(path.read_text(encoding="utf-8"))
    reference = path.name in REFERENCE_LISTS
    tutorial = path.stem.startswith("appdemo2-")
    prefix = "[EXTK 1.2] " if reference else f"[{path.stem}] "
    if len(tokens) < 6 or tokens[0].tag != "h1" or not tokens[1].content.startswith(prefix):
        raise ValueError(f"{path}: title and filename differ")
    title = tokens[1].content
    order = list(links)
    part = order.index(path.name)
    # The platform supplies the heading. Reference lists contain no navigation.
    if reference:
        tokens = tokens[3:]
    else:
        navigation = tokens[4].content
        if (not navigation.startswith(f"[전체 목록](README.md) · 게시글 {part+1:02d}")
                or links[path.name].get("board", "") not in navigation):
            raise ValueError(f"{path}: check article navigation")
        if tutorial:
            navigation += " · " + tokens[-2].content
        for label, n in (("이전", part-1), ("다음", part+1)):
            targets = re.findall(rf"\[{label}(?: 글| · [^\]]+)\]\(([^)]+)\)", navigation)
            if targets != ([order[n]] if 0 <= n < len(order) else []):
                raise ValueError(f"{path}: check {label} link in article navigation")
        tokens = tokens[6:]
    if tutorial:
        # Keep the tutorial's own contents and previous/next links.
        if "](appdemo2-02.md#목차)" not in tokens[-2].content and "](#목차)" not in tokens[-2].content:
            raise ValueError(f"{path}: missing tutorial navigation")
        if path.stem == "appdemo2-01":
            tokens[-2].children[0:0] = MD.parseInline(f"[이전 글]({order[part-1]}) · ")[0].children
    anchors = iter(sections(path))
    diagrams = []
    base = image_base or ("." if mode == "board" else "../intro")

    def image_url(source):
        return f"{base}/{png_path(source).relative_to(OUT).as_posix()}"

    originals = {child.attrGet("href") for token in tokens for j, child in enumerate(token.children or [])
                 if child.type == "link_open" and child.attrGet("href").startswith("img/")
                 and "원본 보기" in token.children[j+1].content}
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
                if href in originals:
                    child.attrSet("href", image_url(INTRO / href))
                else:
                    child.attrSet("href", resolve(href, mode, links, path))
            elif child.type == "image":
                source = INTRO / child.attrGet("src")
                prefix = f"{path.stem}-{len(diagrams)+1:02d}-"
                if (source.parent != INTRO / "img" or not source.is_file()
                        or source.suffix not in ((".png", ".svg") if tutorial else (".svg",))
                        or not child.content.strip()
                        or not (source.name.startswith(prefix) or
                                (path.stem == "appdemo2-01" and source.name.startswith("appdemo2-")))):
                    raise ValueError(f"{path}: check diagram {source.name} and alt text")
                diagrams.append(source)
                url = escape(image_url(source))
                number = "-".join(source.stem.split("-")[1:3])
                width = ' width="920"' if source.suffix == ".svg" else ""
                child.type = "html_inline"
                child.content = (f'<img src="{url}" alt="{escape(child.content)}"{width} '
                                 'style="max-width:100%;height:auto;" />')
                if child.attrGet("src") not in originals:
                    child.content += f'<br /><a href="{url}" style="color:#12579c;">그림 {number} 원본 보기</a>'
                tokens[i-1].attrSet("style", "margin:22px auto;text-align:center;")

    body = MD.renderer.render(tokens, MD.options, {})
    if mode == "board":
        body = body.replace("<pre>", f'<pre style="{STYLES["pre"]}">')
        # Collapse markup between table cells without changing any code samples.
        body = re.sub(r"(</(?:th|td|tr)>)\n(?=<)", r"\1", body)
        body = body.replace("<table ", '<div style="overflow-x:auto;"><table ').replace("</table>", "</table></div>")
    if reference or tutorial:
        return title, body, diagrams
    nav = []
    for n, label in [(part-1, "이전 글"), (part+1, "다음 글")]:
        if not 0 <= n < len(order):
            continue
        filename = order[n]
        url = escape(resolve(filename, mode, links, path))
        nav.append(f'<a href="{url}" style="color:#12579c;">{label} · {filename[:-3]}</a>')
    body += '<p style="margin-top:32px;border-top:1px solid #ceddeb;padding-top:14px;">' + " · ".join(nav) + "</p>"
    return title, body, diagrams


def preview_page(css, title, body, home=False):
    nav = "EXTK 1.2" if home else '<a href="index.html">← 전체 목록</a>'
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
    images = set()
    contents = []
    for directory in (BLOG, OUT, PREVIEW):
        directory.mkdir(parents=True, exist_ok=True)
    for number, filename in enumerate(links, 1):
        source = INTRO / filename
        name = source.stem
        title, board, diagrams = render(source, "board", links, image_base)
        if set((INTRO / "img").glob(f"{name}-*.svg")) - set(diagrams):
            raise ValueError(f"{source}: check for unreferenced diagrams")
        for image in diagrams:
            if image not in images:
                files.append(render_png(image))
                images.add(image)
        _, local, _ = render(source, "preview", links, "")
        outputs = {
            OUT / f"{name}-제목.txt": title + "\n",
            OUT / f"{name}.html": (f'<div style="font-size:14px;line-height:1.82;color:#21334a;'
                                   f'overflow-wrap:anywhere;">\n{board}</div>\n'),
            PREVIEW / f"{name}.html": preview_page(css, title, local),
        }
        details = [f"그림 {len(diagrams)}개", f"게시판 {name}.html"]
        if name in BLOG_POSTS:
            _, blog, _ = render(source, "blog", links, image_base)
            slug = BLOG_POSTS[name]
            outputs[BLOG / f"{slug}.html"] = f'<style>\n{css}</style>\n<div class="exdoc">\n{blog}</div>\n'
            details.append(f"블로그 {slug}.html")
        for path, content in outputs.items():
            path.write_text(content, encoding="utf-8")
            files.append(path)
        if name in PREVIEW_SECTIONS:
            contents.append(f'<h2>{escape(PREVIEW_SECTIONS[name])}</h2>')
        contents.append(f'<a class="guide" href="{name}.html"><strong>{number:02d} · {escape(title)}</strong>'
                        f'<small>{" · ".join(details)}</small></a>')
        print(f"{number:02d} {name}: {len(diagrams)} images, {(OUT / (name+'.html')).stat().st_size} board bytes")
    index = PREVIEW / "index.html"
    index.write_text(preview_page(css, "Embedded GUI 툴킷 소개", "\n".join(contents), home=True), encoding="utf-8")
    if make_zip:
        output = OUT.parent / "libex2-appdemo.zip"
        with ZipFile(output, "w", ZIP_DEFLATED) as archive:
            for path in [index, *files]:
                archive.write(path, path.relative_to(OUT.parent))
            archive.writestr("게시안내.txt", (
                "압축을 풀고 preview/index.html에서 각 편을 열어 보세요.\n"
                "게시판 제목은 intro/*-제목.txt, 게시판 본문은 intro/*.html에 있습니다.\n"
                "libec2, appcore, libex2, appdemo의 블로그 본문은 app/*.html에 있습니다.\n"
                "게시판 주소가 바뀌면 게시글 목록과 원고의 주소를 갱신한 뒤 파일을 다시 생성해주세요.\n"
                "그림은 intro/ 아래 편별 폴더의 1배 PNG입니다. 원본 보기 링크와 그림은 같은 파일을 사용합니다.\n"
                + (f"게시용 그림 주소의 기준 경로는 {image_base}입니다.\n" if image_base else
                   "현재 그림은 상대 경로입니다. 게시 전 PNG를 올리고 본문에서 이미지와 원본 보기 주소를 함께 바꾸세요.\n"
                   "편별 폴더를 그대로 올렸다면 build.py --image-base 옵션으로 상위 폴더의 공개 주소를 지정할 수 있습니다.\n")
            ))
        print(output)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--image-base", default="", help="Public URL of the directory containing libex2-01/ etc.")
    parser.add_argument("--zip", action="store_true", help="Bundle the guides, previews and images")
    args = parser.parse_args()
    base = urlsplit(args.image_base)
    if args.image_base and (base.scheme not in ("http", "https") or not base.netloc or base.query or base.fragment):
        parser.error("--image-base requires an HTTP or HTTPS directory URL")
    build(args.image_base.rstrip("/"), args.zip)
