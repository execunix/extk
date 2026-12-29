/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exdoc_p_h__
#define __exdoc_p_h__

#include "exdoc.h"
#include <cstring>

// Runtime and generated widgets must see the same model order. Defer the
// first layout until setters such as fontSize and selected have all run.
template <typename Set, typename Layout>
bool exApplyWidgetProps(const ExModelNode& node, Set set, Layout layout) {
    const ExValue* x = nullptr;
    const ExValue* y = nullptr;
    const ExValue* w = nullptr;
    const ExValue* h = nullptr;
    for (const auto& p : node.props) {
        const char* name = p.first->name;
        if (strcmp(name, "x") == 0) x = &p.second;
        else if (strcmp(name, "y") == 0) y = &p.second;
        else if (strcmp(name, "w") == 0) w = &p.second;
        else if (strcmp(name, "h") == 0) h = &p.second;
        else if (!set(*p.first, p.second)) return false;
    }
    return layout(x, y, w, h);
}

#endif//__exdoc_p_h__
