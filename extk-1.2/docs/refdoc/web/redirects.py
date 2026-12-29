"""Keep links from published articles working after API renames."""

API_RENAMES = {
    "ExCairo": "AppCr",
    "ExConnection": "ExLink",
    "ExEvent": "ExEvCnt",
    "ExLifetime": "ExLife",
    "ExWeakLifetime": "ExWeakLife",
    **{"Et" + name: "Ex" + name for name in (
        "Button", "ButtonGroup", "Dialog", "GridLayout", "HBoxLayout",
        "HangulInput", "Host", "Layout", "ListModel", "ListView",
        "StackLayout", "Surface", "TextField", "TextInput", "TextLayout",
        "VBoxLayout",
    )},
}


def redirect_html(lang, name):
    """Preserve section links and provide a fallback without JavaScript."""
    target = name + ".html"
    return (
        f'<!doctype html><html lang="{lang}"><meta charset="utf-8"><title>{name}</title>'
        f'<link rel="canonical" href="{target}">'
        f'<script>location.replace("{target}" + location.search + location.hash)</script>'
        f'<meta http-equiv="refresh" content="0;url={target}">'
        f'<a href="{target}">{name}</a></html>\n'
    )
