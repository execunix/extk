/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __builder_h__
#define __builder_h__

#include <exbuilder.h>

#include <string>
#include <vector>

// "--set id.prop=value" overrides applied after the document is built.
//
struct PropOverride {
    std::string id;
    std::string prop;
    std::string value;
};

bool parseOverride(const std::string& arg, PropOverride& out);
bool applyOverrides(ExDoc& doc, const std::vector<PropOverride>& sets, std::string& err);

int cmdPreview(const std::string& file, bool outline, const std::vector<PropOverride>& sets);

// The editor and project generator share the same toolkit paths and build settings.
std::string exBuilderSourceDir();
bool generateScreen(const ExModel& model, const ExCodegenOptions& opt, ExCodegenResult& result,
                    std::string& err);

struct ProjectCodegenNames {
    std::string base;
    std::string type;
};
bool resolveProjectCodegenNames(const ExProject& project, const ExCodegenOptions& opt,
                                ProjectCodegenNames& names, std::string& err);
bool generateProject(const ExProject& project, const ExCodegenOptions& opt, ExCodegenResult& result,
                     std::string& err);

#endif//__builder_h__
