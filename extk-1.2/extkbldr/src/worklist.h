/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __worklist_h__
#define __worklist_h__

#include "editorstyle.h"
#include "workfiles.h"

#include <algorithm>
#include <utility>

namespace EditorStyle {

// Display labels are independent of filenames. A literal '|' must not create
// another row or change which result is opened.
class WorkList final : public ExListBox {
public:
    static WorkList* create(ExPanel* parent) {
        auto* box = new WorkList;
        box->setFlags(Ex_FreeMemory);
        box->uiInit(parent);
        box->setFontSize(13);
        box->setBg(cPanel);
        return box;
    }

    // Sidebar lists fill the available space below the heading.
    static WorkList* create(ExPanel* parent, int32 top, int32 height) {
        auto* box = create(parent);
        box->setGeometry(0, top, kLeftW, std::max(1, parent->getH() - top));
        box->setAnchor(ExAnchorLeft | ExAnchorTop | ExAnchorBottom);
        box->setItemHeight(height);
        return box;
    }

    void populate(std::vector<std::string> names, std::vector<std::string> notes = {}, int32 folders = 0) {
        list = std::move(names);
        details = std::move(notes);
        folderCount = folders;
        setSelected(-1);
        scrollTo(0);
        changed();
    }

    void populateFiles(const std::vector<WorkEntry>& entries) {
        // listWorkFiles() orders directories first.
        std::vector<std::string> rows;
        rows.reserve(entries.size());
        int32 folders = 0;
        for (const auto& entry : entries) {
            rows.push_back(entry.name);
            if (entry.directory) ++folders;
        }
        populate(std::move(rows), {}, folders);
    }

private:
    int32 folderCount = 0;
    std::vector<std::string> details;

    void paint(Exgl& cr, const Exgl::Rect& rc) override {
        auto* c = cr.cr();
        paintFrame(cr, rc);
        const int32 h = rowHeight();
        for (int32 i = scroll / h; i < getItemCount(); ++i) {
            const double y = rc.y + i * h - scroll;
            if (y >= rc.y + rc.h) break;
            if (selected == i) fillRoundRect(c, {rc.x, y, rc.w, double(h)}, 0., 0xFF094771U);
            const bool folder = i < folderCount;
            const bool detail = i < static_cast<int32>(details.size());
            const double top = y + (detail ? 7. : (h - 12) * .5);
            source(c, folder ? 0xFFE7BC68U : 0xFF75BEFFU);
            exgl_set_line_width(c, 1.25);
            if (folder) {
                exgl_move_to(c, rc.x + 14., top + 1.); exgl_line_to(c, rc.x + 19., top + 1.);
                exgl_line_to(c, rc.x + 21., top + 3.); exgl_line_to(c, rc.x + 27., top + 3.);
                exgl_line_to(c, rc.x + 27., top + 12.); exgl_line_to(c, rc.x + 14., top + 12.);
                exgl_close_path(c);
            } else {
                exgl_rectangle(c, rc.x + 15., top, 10., 12.);
                exgl_move_to(c, rc.x + 18., top + 4.); exgl_line_to(c, rc.x + 22., top + 4.);
                exgl_move_to(c, rc.x + 18., top + 7.); exgl_line_to(c, rc.x + 22., top + 7.);
            }
            exgl_stroke(c);
            drawText(cr, list[i], {rc.x + 35., y, rc.w - 44., detail ? 26. : double(h)},
                     ExAlignLeft, ExAlignMiddle, selected == i ? 0xFFFFFFFFU : cText);
            if (detail) drawText(cr, details[i], {rc.x + 35., y + 24., rc.w - 44., 19.},
                                 ExAlignLeft, ExAlignMiddle, cDim, 12.);
        }
        if (maxScroll() > 0) {
            const double thumb = std::min(rc.h, std::max(14., rc.h * rc.h / (maxScroll() + rc.h)));
            fillRoundRect(c, {rc.x + rc.w - 5., rc.y + (rc.h - thumb) * scroll / maxScroll(), 5., thumb},
                          0., 0xFF565656U);
        }
    }
};

} // namespace EditorStyle

#endif//__worklist_h__
