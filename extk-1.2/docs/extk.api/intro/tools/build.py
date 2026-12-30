#!/usr/bin/env python3
"""Build board and preview pages in the intro index order, plus Blogger guides."""
import argparse
from functools import lru_cache
from html import escape
from os.path import relpath
from pathlib import Path
import re
from urllib.parse import quote, unquote, urlsplit
from zipfile import ZIP_DEFLATED, ZipFile

from markdown_it import MarkdownIt

from render_diagrams import INTRO, SERIES, editions, png_path, render as render_png


HERE = Path(__file__).resolve().parent
ROOT = INTRO.parents[3]  # repository root
GITHUB = "https://github.com/execunix/extk"
REFDOC = INTRO.parents[1] / "refdoc"
REFDOC_DIRS = {REFDOC / lang / section for lang in ("ko", "en") for section in ("api", "app")}
REFDOC_INDEXES = {folder.with_name(f"index-{folder.name}.md") for folder in REFDOC_DIRS}
REFERENCE_LISTS = ("ref-api.md", "ref-app.md")
PREVIEW_SECTIONS = {
    "libec2-01": "콘솔 · libec2와 appcore",
    "libex2-01": "사용자 경험(UX) · libex2와 appdemo, appdemo2",
    "ref-api": "한영 레퍼런스",
}
ENGLISH_SECTIONS = {
    "libec2-01": "Console · libec2 and appcore",
    "libex2-01": "User experience (UX) · libex2, appdemo, and appdemo2",
    "ref-api": "API and application references",
}
MD = MarkdownIt("commonmark").enable("table")
# Local filenames only. Publication URLs come from the index, never from a slug.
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
    **{f"appdemo2-{n:02d}": f"appdemo2-{n:02d}" for n in range(1, 12)},
    "ref-api": "ref-api",
    "ref-app": "ref-app",
}
# The board editor strips style blocks. Put the essential formatting on each tag.
STYLES = {
    "h2": "font-size:20px;margin:32px 0 14px;color:#173b62;",
    "h3": "font-size:17px;margin:22px 0 10px;",
    "h4": "font-size:17px;margin:18px 0 8px;",
    "ol": "padding-left:28px;list-style-type:decimal;margin:12px 0 18px;",
    "ul": "padding-left:28px;list-style-type:disc;margin:12px 0 18px;",
    "blockquote": "padding:10px 16px;background:#f1f6fc;border-left:4px solid #3378b3;margin:15px 0;",
    "table": "width:100%;font-size:14px;line-height:1.82;border-collapse:collapse;word-break:keep-all;overflow-wrap:normal;",
    "thead": "background:#e3edf8;color:#163b62;",
    "pre": "font-size:14px;line-height:1.82;overflow-x:auto;padding:12px;background:#172e48;color:white;",
}


def article_links(intro=INTRO):
    """Read both publication URLs from the same index as the Markdown guides."""
    index = (intro / "README.md").read_text(encoding="utf-8")
    unpublished = "게시 전" if intro == INTRO else "Unpublished"
    links = {}
    for line in index.splitlines():
        if not re.match(r"\| \d+ \|", line):
            continue
        number, article, board, blog = (cell.strip() for cell in line.strip("|").split("|"))
        source = re.search(r"\]\(([\w-]+\.md)\)$", article)
        if not source or source[1] in links or number != f"{len(links)+1:02d}":
            raise ValueError(f"Check the article and publication number in {line}")
        title = (intro / source[1]).read_text(encoding="utf-8").splitlines()[0].removeprefix("# ")
        if article != f"[{title}]({source[1]})":
            raise ValueError(f"Article title differs from {intro}/README.md: {source[1]}")
        urls = {}
        for key, cell in (("board", board), ("blog", blog)):
            if cell == unpublished:
                continue
            url = re.search(r"\]\((https://[^)]+)\)$", cell)
            if not url or any(row.get(key) == url[1] for row in links.values()):
                raise ValueError(f"Check the {key} URL of {source[1]}")
            urls[key] = url[1]
        links[source[1]] = urls
    if set(links) != {p.name for p in intro.glob("*.md") if p.name != "README.md"}:
        raise ValueError(f"Check the article list in {intro}/README.md")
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
        raise ValueError(f"Check the series and reference lists in {intro}/README.md")
    return links


class Edition:
    def __init__(self, intro, out, image_base):
        self.intro = intro
        self.out = out
        self.blog = out.parent / "app"
        self.preview = out.parent / "preview"
        self.english = intro != INTRO
        self.image_base = image_base
        self.links = article_links(intro)
        self.blog_images = {}
        self.other = None

    def counterpart(self, name):
        return f"../{name}" if self.english else f"en/{name}"


def is_reference(path):
    return path in REFDOC_INDEXES or (path.parent in REFDOC_DIRS and path.suffix == ".md")


@lru_cache(maxsize=None)
def sections(path, board=False):
    tokens = MD.parse(path.read_text(encoding="utf-8"))
    headings = {}
    earlier = []
    # refdoc/web/build.py keeps the title as a heading. Article titles are separate.
    reference = is_reference(path)
    for i, token in enumerate(tokens):
        if board and token.type == "inline":
            earlier.append("".join(c.content for c in token.children if c.type in ("text", "code_inline")))
        if token.type != "heading_open" or (token.tag == "h1" and not reference):
            continue
        label = "".join(c.content for c in tokens[i + 1].children
                        if not reference or c.type in ("text", "code_inline"))
        slug = re.sub(r"[^\w -]", "", label.lower()).replace(" ", "-")
        if not slug or slug in headings:
            raise ValueError(f"{path}: check heading {label}")
        if board:
            # The board strips IDs and decodes %2D. Match the numbered heading.
            label = re.sub(r" \(target-(?:ar|so)\)$", "", label)
            fragment = "bo_v_con:~:text=" + quote(label, safe="").replace("-", "%2D")
            # A table of contents can repeat the heading. Use the first word
            # of its opening paragraph as text-fragment context in that case.
            if (any(label in line for line in earlier) and i + 4 < len(tokens)
                    and tokens[i + 3].type == "paragraph_open"):
                word = re.match(r"(\w+)(?:\s|$)", tokens[i + 4].content)
                if word:
                    fragment += ",-" + quote(word[1], safe="")
            headings[slug] = fragment
        else:
            headings[slug] = label
    return headings


def article_url(target, fragment, dest, board=False):
    if not fragment:
        return target
    section = sections(dest, board).get(unquote(fragment))
    if section is None:
        raise ValueError(f"{dest}: missing section #{fragment}")
    return target + "#" + (section if board else fragment)


@lru_cache(maxsize=None)
def local_target(parent, path):
    dest = (parent / unquote(path)).resolve()
    if not dest.is_relative_to(ROOT) or not dest.exists():
        raise ValueError(f"{parent}: invalid source link {path}")
    return dest


def resolve(href, mode, edition, source):
    url = urlsplit(href)
    if url.scheme in ("http", "https"):
        return href
    dest = local_target(source.parent, url.path) if url.path else source
    fragment = url.fragment
    site = edition if dest.parent == edition.intro else edition.other
    # The generated index groups the series differently from README.md.
    # A link to a specific README section must retain the Markdown target.
    index_link = dest.name == "README.md" and not fragment
    if site and dest.parent == site.intro and (dest.name in site.links or index_link):
        if not url.path or (dest == source and fragment):
            return article_url("", fragment, dest, mode == "board")
        elif mode == "preview":
            filename = "index.html" if index_link else dest.with_suffix(".html").name
            target = Path(relpath(site.preview / filename, edition.preview)).as_posix()
            return article_url(target, fragment, dest)
        elif dest.name in site.links:
            urls = site.links[dest.name]
            if mode == "blog" and urls.get("blog"):
                return article_url(urls["blog"], fragment, dest)
            if urls.get("board"):
                return article_url(urls["board"], fragment, dest, board=True)
    query = "?" + url.query if url.query else ""
    if is_reference(dest):
        page = dest.relative_to(REFDOC).with_suffix(".html")
        if page.name == "README.html":
            page = page.with_name("index.html")
        target = "https://api.execunix.net/board/refdoc/" + quote(page.as_posix())
        return article_url(target + query, fragment, dest)
    # Sources and unpublished guides open on GitHub.
    kind = "tree" if dest.is_dir() else "blob"
    target = f"{GITHUB}/{kind}/main/" + quote(dest.relative_to(ROOT).as_posix())
    return target + query + ("#" + fragment if fragment else "")


def render(path, mode, edition):
    tokens = MD.parse(path.read_text(encoding="utf-8"))
    english = edition.english
    links = edition.links
    reference = path.name in REFERENCE_LISTS
    tutorial = path.stem.startswith("appdemo2-")
    prefix = "[EXTK 1.2] " if reference else f"[{path.stem}] "
    if len(tokens) < 6 or tokens[0].tag != "h1" or not tokens[1].content.startswith(prefix):
        raise ValueError(f"{path}: title and filename differ")
    title = tokens[1].content
    order = list(links)
    part = order.index(path.name)
    # Leave a standalone language link visible on every platform. Older Korean
    # articles can still be built without a translation.
    tokens = tokens[3:]
    language = []
    if tokens[0].type == "paragraph_open" and re.match(r"\[(English|한국어|Korean)\]", tokens[1].content):
        counterpart = edition.counterpart(path.name)
        labels = ("한국어", "Korean") if english else ("English",)
        if tokens[1].content not in [f"[{label}]({counterpart})" for label in labels]:
            raise ValueError(f"{path}: check language link")
        language, tokens = tokens[:3], tokens[3:]
    elif english:
        raise ValueError(f"{path}: missing Korean counterpart")
    previous, following = ("Previous article", "Next article") if english else ("이전 글", "다음 글")
    if not reference:
        navigation = tokens[1].content
        start = "[All articles](README.md) · Article" if english else "[전체 목록](README.md) · 게시글"
        if (not navigation.startswith(f"{start} {part+1:02d}")
                or links[path.name].get("board", "") not in navigation):
            raise ValueError(f"{path}: check article navigation")
        if tutorial:
            navigation += " · " + tokens[-2].content
        for label, n in ((previous, part-1), (following, part+1)):
            word = label.split()[0]
            targets = re.findall(rf"\[(?:{label}|{word}(?: · [^\]]+)?)\]\(([^)]+)\)", navigation)
            if targets != ([order[n]] if 0 <= n < len(order) else []):
                raise ValueError(f"{path}: check {label} link in article navigation")
        tokens = tokens[3:]
        if mode == "blog":
            index = "All articles" if english else "전체 목록"
            tokens = MD.parse(f"[{index}](README.md)") + tokens
    if tutorial:
        # Keep the tutorial's own contents and previous/next links.
        contents = ("contents", "table-of-contents") if english else ("목차",)
        if not any(f"]({doc}#{slug})" in tokens[-2].content for slug in contents for doc in ("appdemo2-02.md", "")):
            raise ValueError(f"{path}: missing tutorial navigation")
        if path.stem == "appdemo2-01":
            tokens[-2].children[0:0] = MD.parseInline(f"[{previous}]({order[part-1]}) · ")[0].children
    tokens = language + tokens
    anchors = iter(sections(path))
    diagrams = []
    base = "" if mode == "preview" else edition.image_base
    base = base or ("." if mode == "board" else "../intro")

    def image_url(source):
        relative = png_path(source, edition.out).relative_to(edition.out)
        if mode == "blog" and edition.blog_images:
            return edition.blog_images[relative.name]
        return f"{base}/{quote(relative.as_posix())}"

    original = "view original" if english else "원본 보기"
    originals = {child.attrGet("href") for token in tokens for j, child in enumerate(token.children or [])
                 if child.type == "link_open" and child.attrGet("href").startswith(("img/", "../img/"))
                 and original in token.children[j+1].content.lower()}
    sources = {child.attrGet("src") for token in tokens for child in token.children or [] if child.type == "image"}
    if originals - sources:
        raise ValueError(f"{path}: original link does not match the image: {originals - sources}")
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
                    child.attrSet("href", image_url(path.parent / unquote(href)))
                else:
                    child.attrSet("href", resolve(href, mode, edition, path))
            elif child.type == "image":
                source = local_target(path.parent, child.attrGet("src"))
                local = source.parent == path.parent / "img"
                shared = english and source.parent == INTRO / "img" and source.suffix == ".png"
                prefix = f"{path.stem}-{len(diagrams)+1:02d}-"
                if (not (local or shared) or not source.is_file()
                        or source.suffix not in ((".png", ".svg") if tutorial or english else (".svg",))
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
                    label = f"Figure {number} · View original" if english else f"그림 {number} 원본 보기"
                    child.content += f'<br /><a href="{url}" style="color:#12579c;">{label}</a>'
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
    for n, label in [(part-1, previous), (part+1, following)]:
        if not 0 <= n < len(order):
            continue
        filename = order[n]
        url = escape(resolve(filename, mode, edition, path))
        nav.append(f'<a href="{url}" style="color:#12579c;">{label} · {filename[:-3]}</a>')
    body += '<p style="margin-top:32px;border-top:1px solid #ceddeb;padding-top:14px;">' + " · ".join(nav) + "</p>"
    return title, body, diagrams


def preview_page(css, title, body, edition, home=False):
    lang = "en" if edition.english else "ko"
    label = "All articles" if edition.english else "전체 목록"
    nav = "EXTK 1.2" if home else f'<a href="index.html">← {label}</a>'
    if home:
        index = edition.intro / "README.md"
        other = edition.counterpart(index.name)
        if edition.other or f"]({other})" in index.read_text(encoding="utf-8"):
            url = resolve(other, "preview", edition, index)
            label = "한국어" if edition.english else "English"
            nav += f' · <a href="{escape(url)}">{label}</a>'
    return (f'<!doctype html><html lang="{lang}"><meta charset="utf-8"><title>{escape(title)}</title>'
            '<meta name="viewport" content="width=device-width,initial-scale=1">'
            f'<style>{css}body{{max-width:920px;margin:auto;padding:20px;font-family:sans-serif}}'
            'nav{padding:10px 0;border-bottom:2px solid #173b62;color:#173b62;font-weight:bold}'
            'nav a{text-decoration:none}h1{color:#173b62;word-break:keep-all}'
            '.guide{display:block;padding:14px 4px;border-bottom:1px solid #ceddeb;text-decoration:none}'
            '.guide:hover{background:#eef5fc}.guide small{display:block;color:#506682}</style>'
            f'<body class="exdoc"><nav>{nav}</nav><h1>{escape(title)}</h1>{body}</body></html>\n')


def build_pages(edition):
    intro, out = edition.intro, edition.out
    english = edition.english
    headings = ENGLISH_SECTIONS if english else PREVIEW_SECTIONS
    css = (HERE / "blog.css").read_text(encoding="utf-8")
    files = []
    images = {}
    contents = []
    for directory in (edition.blog, out, edition.preview):
        directory.mkdir(parents=True, exist_ok=True)
    for number, filename in enumerate(edition.links, 1):
        source = intro / filename
        name = source.stem
        title, board, diagrams = render(source, "board", edition)
        if set((intro / "img").glob(f"{name}-*.svg")) - set(diagrams):
            raise ValueError(f"{source}: check for unreferenced diagrams")
        for image in diagrams:
            target = png_path(image, out)
            if target not in images:
                files.append(render_png(image, out))
                images[target] = image
            elif images[target] != image:
                raise ValueError(f"{source}: two images would overwrite {target}")
        _, local, _ = render(source, "preview", edition)
        suffix = "title" if english else "제목"
        outputs = {
            out / f"{name}-{suffix}.txt": title + "\n",
            out / f"{name}.html": (f'<div style="font-size:14px;line-height:1.82;color:#21334a;'
                                   f'overflow-wrap:anywhere;">\n{board}</div>\n'),
            edition.preview / f"{name}.html": preview_page(css, title, local, edition),
        }
        if english:
            count = len(diagrams)
            details = [f"{count} image" if count == 1 else f"{count} images", f"Board {name}.html"]
        else:
            details = [f"그림 {len(diagrams)}개", f"게시판 {name}.html"]
        if name in BLOG_POSTS:
            _, blog, _ = render(source, "blog", edition)
            slug = BLOG_POSTS[name]
            outputs[edition.blog / f"{slug}.html"] = f'<style>\n{css}</style>\n<div class="exdoc">\n{blog}</div>\n'
            details.append(f"Blog {slug}.html" if english else f"블로그 {slug}.html")
        for path, content in outputs.items():
            path.write_bytes(content.encode("utf-8"))
            files.append(path)
        if name in headings:
            contents.append(f'<h2>{escape(headings[name])}</h2>')
        contents.append(f'<a class="guide" href="{name}.html"><strong>{number:02d} · {escape(title)}</strong>'
                        f'<small>{" · ".join(details)}</small></a>')
        print(f"{number:02d} {name}: {len(diagrams)} images, {(out / (name+'.html')).stat().st_size} board bytes")
    index = edition.preview / "index.html"
    title = (intro / "README.md").read_text(encoding="utf-8").splitlines()[0].removeprefix("# ")
    index.write_bytes(preview_page(css, title, "\n".join(contents), edition, home=True).encode("utf-8"))
    return [index, *files]


def publishing_notes(edition):
    image_base = edition.image_base
    if edition.english:
        return "publishing.txt", (
            "Unzip the package and open preview/index.html to browse the articles.\n"
            "Use intro/*-title.txt for board titles and intro/*.html for the article bodies.\n"
            "The app/ directory contains the Blogger HTML for all 30 articles.\n"
            "Update the index and article links when publication URLs change, then rebuild.\n"
            "The images and original links use the same full-size PNG files under intro/.\n"
            + (f"The public image directory is {image_base}.\n" if image_base else
               "Upload the PNG files and update both the images and their original links before publishing.\n"
               "To keep the directory structure, pass the public image directory to build.py --image-base.\n")
        )
    return "게시안내.txt", (
        "압축을 풀고 preview/index.html에서 각 편을 열어 보세요.\n"
        "게시판 제목은 intro/*-제목.txt, 게시판 본문은 intro/*.html에 있습니다.\n"
        "소개 글 30편의 블로그 본문은 app/*.html에 있습니다.\n"
        "게시판 주소가 바뀌면 게시글 목록과 원고의 주소를 갱신한 뒤 파일을 다시 생성해주세요.\n"
        "그림은 intro/ 아래 편별 폴더의 1배 PNG입니다. 원본 보기 링크와 그림은 같은 파일을 사용합니다.\n"
        + (f"게시용 그림 주소의 기준 경로는 {image_base}입니다.\n" if image_base else
           "현재 그림은 상대 경로입니다. 게시 전 PNG를 올리고 본문에서 이미지와 원본 보기 주소를 함께 바꾸세요.\n"
           "편별 폴더를 그대로 올렸다면 build.py --image-base 옵션으로 상위 폴더의 공개 주소를 지정할 수 있습니다.\n")
    )


def build(image_base, make_zip, lang="ko"):
    sites = [Edition(intro, out, image_base) for intro, out in editions(lang)]
    if lang == "both":
        ko, en = sites
        ko.other, en.other = en, ko
        if image_base:
            en.image_base += "/en"
    if lang != "ko":
        korean = sites[0].links if lang == "both" else article_links()
        if list(sites[-1].links) != list(korean):
            raise ValueError("English article order must match intro/README.md")
    bundles = [(site, build_pages(site)) for site in sites]
    if make_zip:
        root = sites[0].out.parent
        output = root / "libex2-appdemo.zip"
        with ZipFile(output, "w", ZIP_DEFLATED) as archive:
            for site, files in bundles:
                for path in files:
                    archive.write(path, path.relative_to(root))
                name, text = publishing_notes(site)
                archive.writestr((site.out.parent / name).relative_to(root).as_posix(), text)
        print(output)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--lang", choices=("ko", "en", "both"), default="ko", help="Build one or both languages")
    parser.add_argument("--image-base", default="", help="Public image URL. With --lang both, English uses its en/ subdirectory.")
    parser.add_argument("--zip", action="store_true", help="Bundle the guides, previews and images")
    args = parser.parse_args()
    base = urlsplit(args.image_base)
    if args.image_base and (base.scheme not in ("http", "https") or not base.netloc or base.query or base.fragment):
        parser.error("--image-base requires an HTTP or HTTPS directory URL")
    build(args.image_base.rstrip("/"), args.zip, args.lang)
