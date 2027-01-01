/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "textsession.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>

namespace {
namespace fs = std::filesystem;
using Tab = TextSession::Tab;
int failures = 0;

void expect(bool value, const char* name) {
    if (value) return;
    std::fprintf(stderr, "textsession_test: FAILED: %s\n", name);
    ++failures;
}
}

int main(int argc, char** argv) {
    if (argc != 2) return EXIT_FAILURE;
    const auto base = fs::absolute(fs::u8path(argv[1]));
    fs::create_directories(base);
    auto dir = base / "session";
    for (size_t i = 1; !fs::create_directory(dir); ++i)
        dir = base / ("session-" + std::to_string(i));
#ifdef WIN32
    if (_wputenv_s(L"LOCALAPPDATA", dir.c_str())) return EXIT_FAILURE;
#else
    if (setenv("XDG_STATE_HOME", dir.c_str(), 1)) return EXIT_FAILURE;
#endif
    const auto original = dir / "original.txt";
#ifdef WIN32
    const auto other = dir / "clean file.txt";
#else
    const auto other = dir / "clean file\nwith \"quotes\".txt";
#endif
    std::ofstream(original, std::ios::binary) << "original";
    std::ofstream(other, std::ios::binary) << "0123456789";
    std::string err;
    Tab dirty{std::make_shared<ExTextDocument>(), {{8, 3}, 1, 2, 7, true}};
    Tab clean{std::make_shared<ExTextDocument>(), {{3, 8}, 0, 0, 2, false}};
    Tab empty{std::make_shared<ExTextDocument>(), {}};
    const std::string draft = u8"\ud55c\uae00\r\n0123";
    ExTextDocument::Cursor cursor;
    expect(dirty.doc->loadFile(original.u8string(), err) &&
           dirty.doc->replace(0, 8, draft, {}, cursor) && dirty.doc->isDirty(), "edit original");
    expect(empty.doc->loadFile(original.u8string(), err) &&
           empty.doc->replace(0, 8, "", {}, cursor), "erase entire file");
    expect(clean.doc->loadFile(other.u8string(), err), "open clean tab");
    std::vector<Tab> restored;
    TextSession active;
    expect(active.recent().empty(), "fresh state has no recent files");
    active.remember(other.u8string(), "UTF-8");
    active.remember(original.u8string(), "UTF-16LE");
    active.remember((dir / "." / other.filename()).u8string(), "UTF-8");
    active.remember("", "");
    const auto files = TextSession().recent();
    expect(files.size() == 2 && files[0].first == other.u8string() && files[1].second == "UTF-16LE",
           "persist paths and encodings with most recent file first");
    expect(active.checkpoint({clean}, err), "checkpoint a live instance");
    {
        TextSession crashed;
        expect(crashed.restore(restored, err) && restored.empty(), "skip an active session");
        expect(crashed.checkpoint({dirty, clean, empty}, err), "save dirty and clean tabs");
        dirty.view.left = 12;
        expect(crashed.checkpoint({dirty, clean, empty}, err), "update the scroll offset");
    }
    std::ofstream(original, std::ios::binary) << "external";
    {
        TextSession recovering;
        expect(recovering.restore(restored, err) && restored.size() == 3, "recover after interruption");
        if (restored.size() != 3) return EXIT_FAILURE;
        const auto& tab = restored[0];
        expect(tab.doc->text() == draft && tab.doc->isDirty() && tab.doc->path().empty() &&
               !tab.doc->canUndo() && !tab.doc->saveFile("", err), "recover an independent unnamed draft");
        expect(tab.view.cursor.anchor == 8 && tab.view.cursor.caret == 3 && tab.view.top == 1 &&
               tab.view.sub == 2 && tab.view.left == 12 && tab.view.trailing, "restore selection direction and scroll");
        expect(!restored[1].doc->isDirty() && restored[1].doc->path() == other.u8string(), "reload clean file");
        expect(restored[2].doc->text().empty() && restored[2].doc->isDirty(), "preserve deleted content as an empty draft");
        TextSession concurrent;
        std::vector<Tab> pending;
        expect(concurrent.restore(pending, err) && pending.empty(), "reserve a draft during recovery");
    }
    TextSession second;
    expect(second.restore(restored, err) && restored.size() == 3, "interrupt recovery before next checkpoint");
    expect(second.checkpoint(restored, err), "adopt recovered drafts");
    second.close();
    TextSession reopened;
    expect(reopened.restore(restored, err) && restored.size() == 1 && restored.front().doc->text() == "0123456789",
           "explicit close drops drafts and retains clean paths");
    ExTextDocument file;
    expect(file.loadFile(original.u8string(), err) && file.text() == "external", "never overwrite original");
    active.close();
    for (int i = 0; i < 12; ++i)
        active.remember((dir / std::to_string(i)).u8string(), "UTF-8");
    const auto history = reopened.recent();
    expect(history.size() == 10 && history.front().first == (dir / "11").u8string() &&
           history.back().first == (dir / "2").u8string(), "keep only ten recent files across sessions");
    std::printf("textsession_test: %s\n", failures ? "FAILED" : "ok");
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
