# Korean and English EXTK reference for GnuBoard

[한국어](README.md)

Extract `extk-refdoc-web.zip` and open `refdoc/index.html` in a browser. The API reference and app manuals in both languages include code and illustrations you can view offline. Links to the discussion board and GitHub require an internet connection.

| Item | Korean entry point | English entry point |
| --- | --- | --- |
| API reference | `refdoc/ko/index-api.html` | `refdoc/en/index-api.html` |
| APP Examples | `refdoc/ko/index-app.html` | `refdoc/en/index-app.html` |

The **API 레퍼런스** and **APP 예제** links on the board open the Korean document lists.
Select a title to open the corresponding document.
Select a widget in the inheritance diagram at the end of the API index to open its class reference.
Narrow screens show one column with indentation for each level of inheritance.
The detailed indexes remain available at `api/index.html` and `app/index.html` in each language.

Links in published articles that use an old API name such as `EtButton.html` open the new document
in the same language.
The generator uses the API rename list in `docs/refdoc/web/redirects.py` to create redirects at the
old addresses.

- Permanent links open in Korean. The language switcher at the upper right takes you to the corresponding section in the other language. Switching between API and APP preserves your language choice.
- In the API menu, `libec2 / libex2` groups the API documents shared by console and UX apps. In these documents, check each entry’s **Library** field for UX-only features such as the `ExWatch` modal loop. The `libex2 · UX` group covers UX features such as widgets and display handling, and `libexux` covers common widgets and the builder runtime.
- The arrows above and below the text open adjacent documents in the same category. Use **Bottom** and **Top** to jump between the ends of a long document.
- On desktop, the navigation and search field occupy the left 20% and the article occupies the middle 60%. The right 20% is reserved for advertising in `#extk-ad-right`.
- At 849 px or narrower, use the menu button on the left to open the navigation links. The ad column disappears and the article fills the screen. Long code blocks and tables scroll horizontally.
- Press `/` to search for a class, function, application, or section. Select an illustration to see the original.

## Code walkthroughs by application

In APP Examples, select an app to open its manual and walkthrough index. Choose an installment from the left menu or enter an app name or topic in the search field. To return to the index, select the app name in the breadcrumb above the article.

Store each walkthrough under `refdoc/ko/app/` and `refdoc/en/app/` with the app name and a two-digit number, as in `appdemo-01.md`. Use a title such as `# appdemo 01 · 실행 준비와 첫 화면` in Korean and its English counterpart. Add the link to each manual and keep heading levels and order in sync. End each chapter with links to the previous chapter, the app manual, and the next chapter. At either end of the series, link to the app index (`README.md`). The generator checks numbering, contents, and navigation, then places the chapters in order after their manual.

## Publishing on GnuBoard

Only `refdoc/` contains the static website. The patch in `theme/refdoc-links.patch` updates the GnuBoard `theme/basic` theme used by EXTK.API. Existing posts, menu settings, and the database remain unchanged.

1. Back up `theme/basic/head.php`, `theme/basic/extk-layout.lib.php`, `theme/basic/css/extk-layout.css`, and any existing `refdoc/` directory outside the web root.
2. On Linux, change to the GnuBoard installation directory containing `theme/basic/`.
   On first installation only, set `bundle` to the absolute path of the extracted archive and test
   the patch.
   If it conflicts, compare the live theme with the original files first.

   ```sh
   bundle=/srv/releases/extk-refdoc-web
   patch --dry-run --fuzz=0 -p1 < "$bundle/theme/refdoc-links.patch"
   ```

3. Place the extracted `refdoc/` directory directly under the GnuBoard installation directory.
   For upgrades, replace the entire directory.
   First check `/board/refdoc/ko/index-api.html` and `/board/refdoc/ko/index-app.html`.
4. Run the `patch` command below only on first installation.
   To update existing links, edit `extk_refdoc_links()` in `theme/basic/extk-layout.lib.php`.
   Change `api/index.html` to `index-api.html` and `app/index.html` to `index-app.html`.
   In either case, check the syntax with `php -l`.

   ```sh
   patch --fuzz=0 -p1 < "$bundle/theme/refdoc-links.patch"
   php -l theme/basic/extk-layout.lib.php
   php -l theme/basic/head.php
   ```

5. Reload the board home page. On desktop, both links should appear under the board list on the left. On mobile, look below the notices or, if notices are hidden, at the end of the board list. Open both links, navigate to individual pages, switch languages, and use the EXTK.API logo to return to the board.

To undo a link update, restore `extk-layout.lib.php` and the documentation folder from the backup.
To undo a first installation, reverse the patch from the same directory and restore the backed-up
documentation.
If the patch changed only some of the files, restore the original files from the backup.

```sh
patch --dry-run -R --fuzz=0 -p1 < "$bundle/theme/refdoc-links.patch"
patch -R --fuzz=0 -p1 < "$bundle/theme/refdoc-links.patch"
```

## Rebuilding from the repository

On Linux, start in `extk-1.2/` with Python 3.10 or later. Only the build step needs the Python packages.

```sh
python3 -m venv out/refdoc-venv
out/refdoc-venv/bin/python -m pip install -r docs/refdoc/web/requirements.txt
out/refdoc-venv/bin/python docs/refdoc/web/build.py --zip
```

The generator updates both editions of `index-api.md` and `index-app.md` from the first heading
of each document.
To change the link text, edit that heading and run the build command above.
When adding a widget, write the class reference in both languages and update the inheritance
relationships and layout in `widget_tree.py`.
The generator links each language's `api/img/WidgetHierarchy.svg` to Markdown sources in the
repository and to HTML pages in the same language in the web edition.

The generator reads the Markdown files and images in `api/` and `app/` under `docs/refdoc/ko/` and `docs/refdoc/en/`. It checks file pairs, heading structure, internal links, images, and matching section positions before replacing `out/refdoc/`. The `--zip` option also creates `out/extk-refdoc-web.zip`. Run `python3 docs/refdoc/web/check.py` for a separate check.

For board publication, the shared `page.html` template inserts the following line verbatim
exactly once, immediately before `</body>` in each manual page and index in both languages.
Pages that redirect with `meta refresh` or `location.replace` omit the script.

```html
<script src="/board/extlog/extlog.js" async></script>
```

After generation, `check.py` checks the exact line, position, and count in every HTML file.
It flags duplicate references to the same script even when they use absolute or relative URLs.
Redirects consist of the root `index.html` and the old API paths listed in `redirects.py`.
The check fails if a redirect includes the script or a manual page or index omits it.
The board server provides the script, so the bundle omits the script file.

On Linux, run `python3 -B docs/refdoc/web/test_check.py` from `extk-1.2/`
to run the regression tests for the access log script checks.

Links to introductory articles use the board URL listed for the language of the reference page. The [Korean index](../../extk.api/intro/README.md) and [English index](../../extk.api/intro/en/README.md) track publication separately.
Entries 01–30 follow publication order. The generator looks up each article by filename.
For entries 01–28 it checks each published board URL against the navigation links in the article.
For entry 29, `ref-api.md`, and entry 30, `ref-app.md`, only the index records the board URL.
Links to unpublished articles and individual sections point to `main` in the public repository.

The selection example in both `extkbldr` manuals opens the bundled `refdoc/examples/selection.xml`.
The checker verifies both links and compares the copy with `extk-1.2/extkbldr/test/selection.xml`.

Links to other source files and directories point to `main` in the public repository.
The generator uses `blob/main/` for files and `tree/main/` for directories.
The checker verifies the URL format without contacting external sites.

Keep filenames, heading order, and heading levels in sync between editions. When adding an app, update the table in each app index and register the preview image in the `APPS` mapping in `build.py`.
