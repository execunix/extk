/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __builder_h__
#define __builder_h__

#include <etbuilder.h>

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
bool applyOverrides(EtDoc& doc, const std::vector<PropOverride>& sets, std::string& err);

int cmdPreview(const std::string& file, bool outline, const std::vector<PropOverride>& sets);

// The editor and project generator share the same toolkit paths and build settings.
std::string etBuilderSourceDir();
bool generateScreen(const EtModel& model, const EtCodegenOptions& opt, EtCodegenResult& result,
                    std::string& err);

struct ProjectCodegenNames {
    std::string base;
    std::string type;
};
bool resolveProjectCodegenNames(const EtProject& project, const EtCodegenOptions& opt,
                                ProjectCodegenNames& names, std::string& err);
bool generateProject(const EtProject& project, const EtCodegenOptions& opt, EtCodegenResult& result,
                     std::string& err);

#endif//__builder_h__
