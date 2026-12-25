/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __etlayout_h__
#define __etlayout_h__

#include <exwidget.h>
#include <algorithm>
#include <vector>

// Use during Ex_CbLayout. Widgets are borrowed and must outlive the layout.
class EtLayout {
protected:
    struct Item { ExWidget* widget; int32 stretch; int32 minimum; };
    std::vector<Item> items;
    int32 margin = 0;
    int32 spacing = 0;
    ExRect inner(ExRect bounds) const noexcept;
    void distribute(ExRect bounds, bool vertical) const;
public:
    void setMargin(int32 value) noexcept { margin = std::max(0, value); }
    void setSpacing(int32 value) noexcept { spacing = std::max(0, value); }
    // Box layouts allocate minimum pixels first, then share the extra by weight.
    // A zero stretch reserves a fixed size. Grid and stack use uniform cells.
    void addWidget(ExWidget* widget, int32 stretch = 1, int32 minimum = 0);
};

class EtHBoxLayout : public EtLayout {
public:
    void apply(ExRect bounds) const { distribute(bounds, false); }
};

class EtVBoxLayout : public EtLayout {
public:
    void apply(ExRect bounds) const { distribute(bounds, true); }
};

class EtGridLayout : public EtLayout {
    int32 columns;
    int32 rowGap = -1;
public:
    explicit EtGridLayout(int32 columns) noexcept : columns(std::max(1, columns)) {}
    void setRowSpacing(int32 value) noexcept { rowGap = std::max(0, value); }
    void apply(ExRect bounds) const;
};

class EtStackLayout : public EtLayout {
public:
    // Applying geometry preserves visibility for callers managing their own pages.
    void apply(ExRect bounds) const;
    bool setCurrentIndex(int32 index) const;
};

#endif//__etlayout_h__
