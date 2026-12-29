# Writing development notes

[한국어](../00_DevNote.md)

[Development notes](README.md) · [API index](../../refdoc/en/api/README.md) · [Implementation notes](../../../libex2/exux/workmemo.en.md) · [Change history](../../refdoc/libextk.en.md)

Development notes record design reviews, performance measurements, and test results for the libraries and apps. The [index](README.md) groups notes by topic. Use the layout and naming conventions below when writing or revising a note.

---
## 1. What belongs in each document

| Document | Contents |
| --- | --- |
| Development notes ([Korean](../README.md) · [English](README.md)) | Design alternatives, measurements, test results, and reasons for accepting or rejecting a design |
| [API reference](../../refdoc/en/api/README.md) | Public function signatures, arguments, return values, and class hierarchies |
| [Implementation notes](../../../libex2/exux/workmemo.en.md) | What to check when changing the implementation and how to verify each change |
| [CHANGELOG](../../../libex2/exux/CHANGELOG.en.md) | Regression tests for each change |

---
## 2. File and figure names

- Keep Korean notes in `extk-1.2/docs/devnote/` and English notes in `extk-1.2/docs/devnote/en/`. Use the same filename for both versions.
- Join a two-digit number and an English title with underscores, as in `16_ExGate_Design.md`. Give each new note the next number in the sequence.
- Store Korean diagrams in `img/` and English diagrams in `en/img/`. Start figure names with the two-digit number of the original note and the two-digit figure number within that note, as in `04-01-render-canvas-path.svg`. Use SVG for diagrams and PNG for screenshots. When reusing a figure in another note, link to the original file.
- Store benchmark code and results in a subdirectory named after the topic, such as `callback/` or `gate/`. Link to the same files from the navigation line in both languages. English notes use paths such as `../callback/` and `../gate/`.

---
## 3. Structure of a note

1. Below the title, link to the same note in the other language. Use `[English](en/16_ExGate_Design.md)` in Korean and `[한국어](../16_ExGate_Design.md)` in English. On the next line, link to the [development notes index](README.md), related APIs, and the previous and next notes, separating the links with ` · `.
2. On the next line, give the date, source revision, and measurement environment.
3. State the conclusion immediately after the introduction under a heading such as **Design decision** or **Review findings**.
4. Number headings at every level, with a period after each number, as in `1.`, `1.1.`, and `1.1.1.`. Use the same numbers in the table of contents if the note has one.
5. Put a horizontal rule (`---`) immediately above every level-two heading (`##`), including the first. Leave a blank line only before the rule. The [development notes index](README.md) is exempt.

---
## 4. Links and command examples

- Use relative links to documents and source files in the repository. When a GitHub URL is necessary, link to the public repository's `main` branch using the prefix `https://github.com/execunix/extk/blob/main/`.
- Specify the working directory and environment for each command. For example, run the [dedicated canvas test](05_ExRender_Advanced_Guide.md) with `make -C libex2/exux CONF_X11=n test` from `extk-1.2/` on an x86-64 Linux host.
- Include the test conditions and units with every performance measurement.

---
## 5. Adding a note to the index

Add each new note under the same topic in the [Korean index](../README.md) and the [English index](README.md). In a table, put the question the note answers and the link to the note in one row. Elsewhere, summarize the conclusion in one or two sentences.
