"""Linked SVG for the Markdown, web and standalone editions of the API index."""

IMAGE = "api/img/WidgetHierarchy.svg"
TITLE = {"ko": "위젯 상속 계층도", "en": "Widget inheritance"}
DIRECT = ("ExWindow", "ExDialog", "ExBasic", "ExListView", "ExSurface")
CONTAINERS = ("ExScreen", "ExPanel", "ExGroup", "ExXmlDialog")
COLUMNS = (
    ("ExLabel", "ExButton", "ExContainer", *CONTAINERS),
    ("ExCheckBox", "ExRadioButton", "ExSwitch", "ExSlider", "ExSpinBox", "ExProgressBar", "ExGauge"),
    ("ExTextField", "ExTextEditor", "ExListBox", "ExComboBox", "ExTabBar", "ExXmlButton", "ExXmlListView", "ExXmlSurface"),
)
PARENTS = {"ExWidget": "", **dict.fromkeys(DIRECT, "ExWidget"),
           **{name: "ExBasic" for column in COLUMNS for name in column},
           "ExButton": "ExLabel", **dict.fromkeys(CONTAINERS, "ExContainer")}


def layout():
    """Place the five immediate subclasses above the three branches under ExBasic."""
    positions = {"ExWidget": (300, 6, 160)}
    paths = ["M380 50V66 M80 66H680"]
    for i, name in enumerate(DIRECT):
        x = 80 + i * 150
        positions[name] = (x - 68, 82, 136)
        paths.append(f"M{x} 66V82")
    paths.append("M380 126V144 M12 144H512")
    for col, names in enumerate(COLUMNS):
        stem = 12 + col * 250
        last = {}
        for row, name in enumerate(names):
            parent = PARENTS[name]
            y = 162 + row * 56
            x = stem if parent == "ExBasic" else positions[parent][0] + 16
            positions[name] = (x + 20, y, stem + 225 - x - 20)
            last[parent] = (x, y + 22)
            paths.append(f"M{x} {y + 22}h20")
        for parent, (x, end) in last.items():
            top = 144 if parent == "ExBasic" else positions[parent][1] + 44
            paths.append(f"M{x} {top}V{end}")
    return positions, paths


def compact_layout():
    """Walk in tree order so each subtree stays together on narrow screens."""
    positions, paths = {}, []

    def place(name, x):
        y = 6 + 54 * len(positions)
        positions[name] = (x, y)
        children = [place(child, x + 32) for child, parent in PARENTS.items() if parent == name]
        if children:
            paths.append(f"M{x + 14} {y + 44}V{children[-1] + 22}")
            paths.extend(f"M{x + 14} {bottom + 22}h18" for bottom in children)
        return y

    place("ExWidget", 6)
    return positions, paths


def diagram(lang, *, inline=False, markdown=False):
    title = TITLE[lang]
    desc = ("선은 기반 클래스와 직접 파생된 클래스를 연결합니다. 이름을 누르면 클래스 문서가 열립니다."
            if lang == "ko" else "Lines connect base classes to their subclasses. Select a name to open its reference.")
    prefix = "api/" if inline else "../"
    ext = "md" if markdown else "html"
    positions, paths = layout()
    height = 156 + 56 * max(map(len, COLUMNS))
    # The compact diagram uses the same viewBox width and one row per class.
    compact_style = f' style="--tree-ratio:760 / {54 * len(positions) * 2.4:g}"' if inline else ""
    lines = [
        f'<svg xmlns="http://www.w3.org/2000/svg" class="widget-tree" width="760" height="{height}" '
        f'viewBox="0 0 760 {height}" preserveAspectRatio="xMinYMin meet" role="group" aria-label="{title}"{compact_style}>',
        f'<title>{title}</title><desc>{desc}</desc>',
        '<style>',
        '.widget-tree a {cursor:pointer;text-decoration:none}',
        '.widget-tree rect {fill:#eff5ff;stroke:#8eafd7;stroke-width:1.3}',
        '.widget-tree text {font:600 17px Arial,sans-serif;fill:#183f72;text-anchor:middle}',
        '.widget-tree .branch rect {fill:#18569a;stroke:#18569a}',
        '.widget-tree .root rect {fill:#182f50;stroke:#182f50}',
        '.widget-tree .branch text,.widget-tree .root text {fill:white}',
        '.widget-tree .leaf rect {fill:#e6f6f2;stroke:#76b6a9}',
        '.widget-tree .leaf text {fill:#10584f}',
        '.widget-tree a:hover rect,.widget-tree a:focus rect {stroke:#e88617;stroke-width:4}',
        '</style>',
        '<g fill="none" stroke="#6d89ac" stroke-width="2" stroke-linejoin="round">',
        f'<path class="wide" d="{" ".join(paths)}"/>',
    ]
    if inline:
        compact, connectors = compact_layout()
        lines.append(f'<path class="compact" display="none" transform="scale(2.4)" d="{" ".join(connectors)}"/>')
    lines.append('</g>')
    for name in (compact if inline else positions):
        parent = PARENTS[name]
        x, y, width = positions[name]
        kind = "root" if not parent else "branch" if name in PARENTS.values() else (
            "leaf" if parent in ("ExLabel", "ExContainer") else "node")
        style = ""
        if inline:
            cx, cy = compact[name]
            style = f' style="--compact:scale(2.4) translate({cx}px,{cy}px)"'
        lines.extend([
            f'<a href="{prefix}{name}.{ext}" data-widget="{name}" data-base="{parent}" '
            f'class="{kind}" transform="translate({x} {y})"{style} aria-label="{name}" tabindex="0">',
            f'<rect width="{width}" height="44" rx="8"/>',
            f'<text x="{width/2:g}" y="28">{name}</text></a>',
        ])
    return "\n".join(lines + ['</svg>', ''])
