/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

// Link this console test against the toolkit archives before the IMM32 import
// library. The six entry points below supply deterministic composition data.
#include <ettextinput.h>
#include <imm.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace {

struct Context {
    std::wstring result;
    std::wstring preedit;
    LONG cursor = 0;
    int acquired = 0;
    int cancelled = 0;
    CANDIDATEFORM candidate{};
    COMPOSITIONFORM composition{};
} context;

struct Editor : EtTextInputTarget {
    std::vector<EtTextInput> received;
    bool textInput(const EtTextInput& input) override {
        received.push_back(input);
        return true;
    }
    ExRect textCursorRect() const override { return ExRect(12, 23, 1, 19); }
};

bool exercise() {
    ExWindow window;
    window.init("test", 320, 200);
    Editor first, second;
    Editor* focused = &first;
    EtInputMethod input;
    input.target = [&focused] { return focused; };
    input.open(window);
    const auto send = [&input](UINT message, LPARAM lp = 0) {
        return input.filterWin32(message, 0, lp);
    };

    LPARAM flags = ISC_SHOWUICOMPOSITIONWINDOW | ISC_SHOWUICANDIDATEWINDOW;
    if (input.filterWin32(WM_IME_SETCONTEXT, TRUE, flags) || flags != ISC_SHOWUICANDIDATEWINDOW) return false;
    if (!send(WM_IME_STARTCOMPOSITION) || context.composition.ptCurrentPos.x != 12 ||
        context.candidate.dwStyle != CFS_EXCLUDE || context.candidate.ptCurrentPos.y != 42) return false;
    context.preedit = L"한";
    context.cursor = 1;
    if (!send(WM_IME_COMPOSITION, GCS_COMPSTR | GCS_CURSORPOS) || first.received.size() != 1 ||
        first.received[0].type != EtTextInput::Preedit || first.received[0].text != "한" ||
        first.received[0].cursor != 3) return false;

    // The previous syllable can finish on the first stroke of the next.
    context.result = context.preedit;
    context.preedit = L"ㄱ";
    if (!send(WM_IME_COMPOSITION, GCS_RESULTSTR | GCS_COMPSTR) || first.received.size() != 3 ||
        first.received[1].type != EtTextInput::Commit || first.received[1].text != "한" ||
        first.received[2].type != EtTextInput::Preedit || first.received[2].text != "ㄱ") return false;
    context.result = L"글";
    if (!send(WM_IME_COMPOSITION, GCS_RESULTSTR) || !send(WM_IME_ENDCOMPOSITION) ||
        first.received.size() != 4 || first.received.back().type != EtTextInput::Commit ||
        first.received.back().text != "글") return false;

    if (!send(WM_IME_STARTCOMPOSITION) || !send(WM_IME_COMPOSITION, GCS_COMPSTR)) return false;
    focused = &second;
    input.update();
    if (context.cancelled != 1 || first.received.back().type != EtTextInput::Cancel ||
        !second.received.empty()) return false;
    if (!input.character(0xD83D).empty() || input.character(0xDE42) != "🙂" ||
        !input.character(0xDE42).empty() || !input.character(0xD83D).empty()) return false;
    (void)send(WM_KILLFOCUS);
    if (!input.character(0xDE42).empty() || input.character(0xAC00) != "가") return false;
    focused = nullptr;
    if (send(WM_IME_COMPOSITION, GCS_RESULTSTR)) return false; // legacy WM_CHAR path
    input.close();
    return context.acquired == 0;
}

} // namespace

extern "C" HIMC WINAPI ImmGetContext(HWND) {
    ++context.acquired;
    return reinterpret_cast<HIMC>(&context);
}

extern "C" BOOL WINAPI ImmReleaseContext(HWND, HIMC) {
    --context.acquired;
    return TRUE;
}

extern "C" LONG WINAPI ImmGetCompositionStringW(HIMC, DWORD kind, LPVOID buffer, DWORD capacity) {
    if (kind == GCS_CURSORPOS) return context.cursor;
    const auto& text = kind == GCS_RESULTSTR ? context.result : context.preedit;
    const auto bytes = static_cast<DWORD>(text.size() * sizeof(wchar_t));
    if (buffer && capacity >= bytes) std::memcpy(buffer, text.data(), bytes);
    return static_cast<LONG>(bytes);
}

extern "C" BOOL WINAPI ImmNotifyIME(HIMC, DWORD action, DWORD index, DWORD) {
    if (action == NI_COMPOSITIONSTR && index == CPS_CANCEL) ++context.cancelled;
    return TRUE;
}

extern "C" BOOL WINAPI ImmSetCompositionWindow(HIMC, LPCOMPOSITIONFORM position) {
    context.composition = *position;
    return TRUE;
}

extern "C" BOOL WINAPI ImmSetCandidateWindow(HIMC, LPCANDIDATEFORM position) {
    context.candidate = *position;
    return TRUE;
}

int main() {
    if (!exercise()) {
        std::fprintf(stderr, "ime: Windows input checks failed\n");
        return EXIT_FAILURE;
    }
    std::puts("ime: Windows composition, focus, cursor and UTF-16 passed");
    return EXIT_SUCCESS;
}
