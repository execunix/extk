"""Yield the Korean development notes in the same parts as the published board."""

import re

from build import INTRO, MD, sections


NOTES = INTRO.parents[1] / "devnote"
SPLITS = {1: ("9.4.", "9.13."), 10: ("5.",), 11: ("2.11.4.",), 12: ("3.",), 14: ("5.",)}


def note_parts():
    """Yield (source, title, part, count, tokens) with source-wide heading IDs."""
    for number in range(1, 19):
        source, = NOTES.glob(f"{number:02d}_*.md")
        text = source.read_text(encoding="utf-8")
        if number in (11, 13):
            # Use the public wording of the two dated test records.
            text = re.sub(r"2026-12-24에 [A-Za-z ]+가 (?=C\+\+17 예제로|시험 패치와 재현)",
                          "2026-12-24에 ", text, count=1)
        tokens = MD.parse(text)
        if tokens[0].tag != "h1" or tokens[2].type != "heading_close":
            raise ValueError(f"{source}: missing title")
        title = f"[DevNote-{number:02d}] {tokens[1].content}"
        tokens = tokens[3:]
        starts = SPLITS.get(number, ())
        cuts = [0]
        slugs = iter(sections(source))
        for i, token in enumerate(tokens):
            if token.type != "heading_open":
                continue
            token.attrSet("id", next(slugs))
            if tokens[i + 1].content.split()[0] in starts:
                cuts.append(i - 1 if tokens[i - 1].type == "hr" else i)
        count = len(cuts)
        if count != len(starts) + 1:
            raise ValueError(f"{source}: check part boundaries {starts}")
        cuts.append(len(tokens))
        for part, (start, end) in enumerate(zip(cuts, cuts[1:]), 1):
            suffix = f" ({part}/{count})" if count > 1 else ""
            yield source, title + suffix, part, count, tokens[start:end]
