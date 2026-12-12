//
// Copyright (C) 2025 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//

#ifndef _wgtlist_h_
#define _wgtlist_h_

#include <ex.h>
#include "wgtbutton.h"

namespace demo2 {

// The thumb of a vertical scroll bar, in the coordinates of the track rect.
// WgtList - a scrollable list of text items.
//
// The list never holds one widget per item. It owns a fixed set of row
// widgets, one per visible line, and draws the item at (offset + row id) in
// each of them; scrolling only moves offset and repairs the rows. That is
// what keeps a long list cheap on a small device, and it is the same shape
// the production application uses for its file and log lists.
//
// Widget tree:
//   WgtList           the pane, draws the background and the empty message
//     rows[]          one per visible line, Ex_Ghost while past the end
//     track           the scroll bar, drag with the left button held
//     btn_up/btn_down scroll by one line, auto repeat while held. Down also starts a drag.
//
// The items are not copied. The caller keeps the table alive for as long as
// the list shows it.
/** @brief 보이는 행을 재사용해 호출자가 제공한 문자열 목록을 스크롤한다. */
class WgtList : public ExWidget {
public:
    static constexpr int32 visible_rows = 7;

    // Invoked on this widget when the selected item changes. cbinfo->subtype
    // carries the new index, so a listener needs no call back into the list.
    //   list.addListener(this, &Owner::onSelect, WgtList::CbSelect);
    static constexpr uint32 CbSelect = (Ex_CbUser + 0x21U);
private:
    ExWidget            rows[visible_rows];
    ExWidget            track;
    WgtButton           btn_up;
    WgtButton           btn_down;
    const char* const*  items;      // not owned, may be null
    int32               item_count;
    int32               offset;     // first item shown, 0..maxOffset()
    int32               select;     // selected item, -1 when none
    int32               row_h;      // pixels, from the last layout
    int32               drag_y;     // window y of the press that started a drag
    int32               drag_offset;// offset when the drag started
    bool                drag_moved; // the gesture scrolled, so it is no tap
    int32               thumb_grip; // pointer distance from the top of the thumb
    int32               thumb_y;    // last pointer y while dragging the thumb
    int32               down_press_y = 0;
    bool                down_dragged = false;
#ifdef WIN32
    int32               wheel_delta = 0;
#endif

    void onDrawSelf(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
    void onDrawRow(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
    void onDrawTrack(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
    uint32 onLayout(ExWidget* widget, ExCbInfo* cbinfo);
    uint32 onRow(ExWidget* widget, ExCbInfo* cbinfo);
    uint32 onTrack(ExWidget* widget, ExCbInfo* cbinfo);
    uint32 onButton(ExWidget* widget, ExCbInfo* cbinfo);
    void updateDownDrag(const ExMsg& message);
    void updateRows();
    void notifySelect();
public:
    virtual ~WgtList() noexcept {}
    explicit WgtList() noexcept : ExWidget()
        , items(nullptr), item_count(0), offset(0), select(-1), row_h(30)
        , drag_y(0), drag_offset(0), drag_moved(false), thumb_grip(0), thumb_y(0) {}
public:
    void init(ExWidget* const parent);

    void setItems(const char* const* const items, const int32 count);
    const char* getItemText(const int32 index) const;
    int32 getCount() const { return item_count; }

    int32 maxOffset() const {
        return ((item_count > visible_rows) ? (item_count - visible_rows) : 0);
    }
    int32 getOffset() const { return offset; }
    void setOffset(const int32 off);
    void scrollBy(const int32 delta) { setOffset(offset + delta); }
    bool scrollWheel(const ExMsg& message);

    int32 getSelect() const { return select; }
    // Select an item and scroll the view until that item is on screen.
    void setSelect(const int32 index);
    void moveSelect(const int32 delta);

    // Called by the dialog while the list has the keys. Returns Ex_Break when
    // the key was consumed.
    uint32 onKeyDown(const uint32 vkey);
};

} // namespace demo2

#endif // _wgtlist_h_
