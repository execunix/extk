/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __etwidget_p_h__
#define __etwidget_p_h__

#include "etxmldialog.h"
#include <type_traits>

// Modal presentation temporarily inserts an EtDialog between the document
// parent and its XML child. Keep layout, ID lookup and event binding in sync.
template <typename Widget>
inline auto etDocumentChild(Widget* raw) {
    using Child = std::conditional_t<std::is_const_v<Widget>, const EtWidget, EtWidget>;
    if (ExIsBase<EtDialog>(raw)) {
        auto* content = raw->getChildHead();
        return content && ExIsBase<EtXmlDialog>(content) ? static_cast<Child*>(content) : nullptr;
    }
    return ExIsBase<EtWidget>(raw) ? static_cast<Child*>(raw) : nullptr;
}

#endif//__etwidget_p_h__
