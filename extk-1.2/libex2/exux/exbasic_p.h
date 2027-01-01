/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exbasic_p_h__
#define __exbasic_p_h__

#include "exxmldialog.h"
#include <type_traits>

// Modal presentation temporarily inserts an ExDialog between the document
// parent and its XML child. Keep layout, ID lookup and event binding in sync.
template <typename Widget>
inline auto exDocumentChild(Widget* raw) {
    using Child = std::conditional_t<std::is_const_v<Widget>, const ExBasic, ExBasic>;
    if (ExIsBase<ExDialog>(raw)) {
        auto* content = raw->getChildHead();
        return content && ExIsBase<ExXmlDialog>(content) ? static_cast<Child*>(content) : nullptr;
    }
    return ExIsBase<ExBasic>(raw) ? static_cast<Child*>(raw) : nullptr;
}

#endif//__exbasic_p_h__
