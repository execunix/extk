/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __excodegen_h__
#define __excodegen_h__

#include "exdoc.h"

// ExCodegen - C++ code generation from a UI document.
//
// For a document "demo.xml" it writes:
//   demo_ui.h / demo_ui.cpp   class DemoUi: widget members, build(), virtual event handlers.
//                             Regenerated only over matching generated outputs unless forced.
//   demo.h / demo.cpp         class Demo : public DemoUi with handler overrides (the stub).
//                             Written when missing (or with force): this is user code. When the
//                             files exist, handlers added to the document since are appended
//                             and generated override specifiers follow active handlers.
//   demo_main.cpp             (opt.mainFile) main() that opens an ExHost window and builds
//                             the UI. Written only when missing: user code.
//
struct ExCodegenOptions {
    std::string outDir = ".";
    std::string baseName;   // file stem only, defaults to the document stem
    std::string className;  // default: PascalCase(baseName)
    bool        stub = true;
    bool        force = false; // overwrite existing files even if the ownership check fails
    bool        mainFile = false; // also write <base>_main.cpp (once)
    std::string resDir;           // main(): resource directory (default: the document's, relative to outDir)
};

struct ExCodegenFile {
    enum Kind { Generated, StubHeader, StubSource, Main };
    std::string path;
    std::string content;
    bool        userCode;  // stub/main file: not overwritten unless forced
    Kind        kind = Generated;
    std::string className;             // stub: class to extend when merging
    std::vector<std::string> handlers; // stub: handlers the file must provide
};

struct ExCodegenResult {
    std::vector<std::string> written;  // created or overwritten
    std::vector<std::string> kept;     // user code left untouched
    std::vector<std::string> updated;  // user code with handler updates
    std::vector<std::string> added;    // names of the appended handlers
};

class ExCodegen {
public:
    // Produces the files in memory. Returns false (with err) if the model cannot be generated.
    static bool generate(const ExModel& model, const ExCodegenOptions& opt,
                         std::vector<ExCodegenFile>& files, std::string& err);
    // Check output ownership and stage all changes before replacing any file.
    static bool write(const std::vector<ExCodegenFile>& files, const ExCodegenOptions& opt,
                      ExCodegenResult& result, std::string& err);
    static bool write(const std::vector<ExCodegenFile>& files, const ExCodegenOptions& opt,
                      std::vector<std::string>& written, std::vector<std::string>& kept, std::string& err);
    // Sync generated overrides and append new handlers. Return the handlers added.
    static std::vector<std::string> mergeStub(const ExCodegenFile& file, std::string& existing);
    static std::string pascalCase(const std::string& s);
    static std::string includeGuard(const std::string& stem);
};

#endif//__excodegen_h__
