/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __etcodegen_h__
#define __etcodegen_h__

#include "etdoc.h"

// EtCodegen - C++ code generation from a UI document.
//
// For a document "demo.xml" it writes:
//   demo_ui.h / demo_ui.cpp   class DemoUi: widget members, build(), virtual event handlers.
//                             Always regenerated: never edit these files.
//   demo.h / demo.cpp         class Demo : public DemoUi with handler overrides (the stub).
//                             Written when missing (or with force): this is user code. When the
//                             files exist, handlers added to the document since are appended
//                             (declaration before the class end, empty definition at the end).
//   demo_main.cpp             (opt.mainFile) main() that opens an EtHost window and builds
//                             the UI. Written only when missing: user code.
//
struct EtCodegenOptions {
    std::string outDir = ".";
    std::string baseName;   // file stem only, defaults to the document stem
    std::string className;  // default: PascalCase(baseName)
    bool        stub = true;
    bool        force = false; // overwrite existing stub files
    bool        mainFile = false; // also write <base>_main.cpp (once)
    std::string resDir;           // main(): resource directory (default: the document's, relative to outDir)
};

struct EtCodegenFile {
    enum Kind { Generated, StubHeader, StubSource, Main };
    std::string path;
    std::string content;
    bool        userCode;  // stub/main file: not overwritten unless forced
    Kind        kind = Generated;
    std::string className;             // stub: class to extend when merging
    std::vector<std::string> handlers; // stub: handlers the file must provide
};

struct EtCodegenResult {
    std::vector<std::string> written;  // created or overwritten
    std::vector<std::string> kept;     // user code left untouched
    std::vector<std::string> updated;  // user code with appended handlers
    std::vector<std::string> added;    // names of the appended handlers
};

class EtCodegen {
public:
    // Produces the files in memory. Returns false (with err) if the model cannot be generated.
    static bool generate(const EtModel& model, const EtCodegenOptions& opt,
                         std::vector<EtCodegenFile>& files, std::string& err);
    // Writes the files; stub files that already exist are kept unless opt.force.
    static bool write(const std::vector<EtCodegenFile>& files, const EtCodegenOptions& opt,
                      EtCodegenResult& result, std::string& err);
    static bool write(const std::vector<EtCodegenFile>& files, const EtCodegenOptions& opt,
                      std::vector<std::string>& written, std::vector<std::string>& kept, std::string& err);
    // Appends what 'file' (a stub) needs to 'existing'. Returns the handlers added.
    static std::vector<std::string> mergeStub(const EtCodegenFile& file, std::string& existing);
    static std::string pascalCase(const std::string& s);
    static std::string includeGuard(const std::string& stem);
};

#endif//__etcodegen_h__
