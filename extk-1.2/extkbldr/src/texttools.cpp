/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "editwin.h"
#include <algorithm>
#include <filesystem>
#include <extextlayout.h>
#if defined(_MSC_VER) && !EXTK_USE_EXTERNAL_ICU
#include <icu.h>
#else
#include <unicode/ubrk.h>
#include <unicode/utext.h>
#endif

namespace {
using Stamp = std::pair<int64, uint64>;
Stamp stamp(const std::string& path) {
    const auto file = std::filesystem::u8path(path);
    std::error_code ec;
    const auto modified = std::filesystem::last_write_time(file, ec);
    if (ec) return {};
    const auto size = std::filesystem::file_size(file, ec);
    return ec ? Stamp{} : Stamp{modified.time_since_epoch().count(), size};
}
} // namespace

size_t EditorView::tabFor(const std::string& path) const {
    if (!path.empty()) {
        for (size_t index = 0; index < tabs.size(); ++index)
            if (sameWorkFile(tabs[index].doc->path(), path)) return index;
    }
    return tabs.size();
}

bool EditorView::dirtyTabs() const {
    return std::any_of(tabs.begin(), tabs.end(), [](const auto& tab) { return tab.doc->isDirty(); });
}

void EditorView::addTextTab(TextSession::Tab tab) {
    if (hasText) tabs[currentTab].view = textEditor->view();
    currentTab = tabs.size();
    tabs.push_back(std::move(tab));
    textEditor->setDocument(tabs.back().doc);
    textEditor->restoreView(tabs.back().view);
    confirmPending.clear();
    watchText();
    activateText();
}

bool EditorView::selectTextTab(size_t index) {
    if (index >= tabs.size() || dialogOpen() || !commitFocused()) return false;
    const auto& doc = tabs[index].doc;
    if (ownsDesignPath(doc->path()) && isDirty()) {
        status("\uc124\uacc4\ub97c \uba3c\uc800 \uc800\uc7a5\ud574\uc8fc\uc138\uc694.", true);
        return false;
    }
    if (!doc->path().empty() && !doc->isDirty()) {
        std::string error;
        if (index == currentTab ? !textEditor->loadFile(doc->path(), error, doc->encoding())
                                : !doc->loadFile(doc->path(), error, doc->encoding())) {
            status(error, true);
            return false;
        }
    }
    if (index != currentTab) {
        tabs[currentTab].view = textEditor->view();
        currentTab = index;
        textEditor->setDocument(doc);
        textEditor->restoreView(tabs[index].view);
    }
    confirmPending.clear();
    if (!doc->isDirty()) watchText();
    activateText();
    return true;
}

void EditorView::checkpointText() {
    if (!host.hasDisplay()) return;
    if (hasText) tabs[currentTab].view = textEditor->view();
    std::string err;
    if (!session.checkpoint(tabs, err)) status(err, true);
}

void EditorView::restoreText() {
    if (dialogOpen() || !commitFocused()) return;
    std::vector<TextSession::Tab> recovered;
    std::string err;
    if (!session.restore(recovered, err)) {
        status(err, true);
        return;
    }
    const auto before = tabs.size();
    for (auto& tab : recovered) {
        const auto& path = tab.doc->path();
        if (tabFor(path) == tabs.size() && !(isDirty() && ownsDesignPath(path))) addTextTab(std::move(tab));
    }
    status("\ubcf5\uc6d0\ud55c \ubb38\uc11c " + std::to_string(tabs.size() - before) + "\uac1c");
    checkpointText();
}

void EditorView::watchText() {
    const auto& path = textEditor->path();
    if (path.empty()) return;
    fileStamps[path] = stamp(path);
    if (host.hasDisplay()) {
        session.remember(path, textEditor->document()->encoding());
        recentChanged = true;
    }
}

uint32 EditorView::pollText(ExTimer*, ExCbInfo*) {
    if (dialogOpen() || !hasText) return Ex_Continue;
    for (auto& tab : tabs) {
        auto& doc = *tab.doc;
        const auto& path = doc.path();
        if (path.empty()) continue;
        const auto disk = stamp(path);
        if (fileStamps[path] == disk) continue;
        fileStamps[path] = disk;
        if (doc.isDirty() || (isDirty() && ownsDesignPath(path))) {
            status("\uc678\ubd80 \ubcc0\uacbd\uc744 \uac10\uc9c0\ud588\uc2b5\ub2c8\ub2e4. \ub2e4\ub978 \uc774\ub984\uc73c\ub85c \uc800\uc7a5\ud574\uc8fc\uc138\uc694. " + path, true);
            continue;
        }
        std::string err;
        if (tab.doc == textEditor->document() ? textEditor->loadFile(path, err, doc.encoding())
                                              : doc.loadFile(path, err, doc.encoding()))
            status("\uc678\ubd80 \ubcc0\uacbd\uc744 \ub2e4\uc2dc \uc77d\uc5c8\uc2b5\ub2c8\ub2e4. " + path);
        else status(err, true);
    }
    checkpointText();
    return Ex_Continue;
}

namespace {
// Dictionaries contain one UTF-8 word per line. Use ICU's original offsets
// for navigation and a separate NFC key for lookup.
std::string wordKey(std::string_view word) {
    std::string key;
    if (!exNormalizeNfc(word, key)) return {};
    for (auto& ch : key) if (ch >= 'A' && ch <= 'Z') ch += 'a' - 'A';
    return key;
}
} // namespace

void EditorView::openDictionary() {
    if (dialogOpen() || !commitFocused()) return;
    if (!fileDlg.start(false, workDir, [this](FileDialog::Result result, const std::string& path) {
        if (result == FileDialog::Result::Cancel) return;
        ExTextDocument words;
        words.setByteLimit(textFileLimit);
        std::string err;
        if (!words.loadFile(path, err, "UTF-8")) {
            status(err, true);
            return;
        }
        std::unordered_set<std::string> keys;
        for (size_t i = 0; i < words.lineCount(); ++i) {
            const auto a = words.lineStart(i), b = words.lineEnd(i);
            if (a < b) keys.insert(wordKey(std::string_view(words.text()).substr(a, b - a)));
        }
        dictionary.swap(keys);
        nextUnknownWord();
    }, "")) status("Cannot open the dictionary dialog.", true);
}

void EditorView::nextUnknownWord() {
    if (!textMode || dictionary.empty()) return;
    const auto& s = textEditor->text();
    UErrorCode err = U_ZERO_ERROR;
    std::unique_ptr<UBreakIterator, decltype(&ubrk_close)> it(
        ubrk_open(UBRK_WORD, "root", nullptr, 0, &err), ubrk_close);
    UText input = UTEXT_INITIALIZER;
    utext_openUTF8(&input, s.data(), static_cast<int64>(s.size()), &err);
    if (U_SUCCESS(err)) ubrk_setUText(it.get(), &input, &err);
    utext_close(&input);
    if (U_FAILURE(err)) { status(u_errorName(err), true); return; }
    const auto cursor = textEditor->selection();
    const auto from = int32(std::max(cursor.anchor, cursor.caret));
    for (int pass = 0; pass < 2; ++pass) {
        int32 begin = pass ? 0 : from;
        while (begin < (pass ? from : int32(s.size()))) {
            const auto end = ubrk_following(it.get(), begin);
            if (end == UBRK_DONE) break;
            if (ubrk_getRuleStatus(it.get()) >= UBRK_WORD_LETTER &&
                ubrk_preceding(it.get(), end) == begin &&
                !dictionary.count(wordKey(std::string_view(s).substr(begin, end - begin)))) {
                textEditor->setSelection(begin, end);
                host.window()->giveFocus(textEditor);
                status(s.substr(begin, end - begin));
                return;
            }
            begin = end;
        }
    }
    status("No unknown words.");
}
