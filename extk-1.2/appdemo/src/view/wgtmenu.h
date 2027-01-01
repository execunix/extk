/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#ifndef __wgtmenu_h__
#define __wgtmenu_h__

#include "../../../appcommon/appgl.h"
#include <extk2.h>
#include <list>

class WndMain;

class Menu {
public:
    ExImage* icon;
    char text[256];
    char hkey[32];
    int flag;
    int id;
    enum {
        Separator = 1 << 0,
        Disabled  = 1 << 1,
    };
public:
    Menu* parent;
    Menu* child;
    Menu* next;
    Menu* prev;
    int size;
    void detach();
    void attach(Menu* menu);
public:
    ExWidget* view; // ref
    ExglTextMetrics extents{};
public:
    void measure(ExCanvas* canvas, double fontSize);
    ~Menu();
    Menu();
    Menu* add(const char* text, int id, int flag = 0);
};

class WgtMenu : public ExWidget {
    class Popup : public ExWidget {
    public:
        WndMain& owner;
        ExWidget* menuPop; // new
        Menu* link; // ref
        double opacity = 0.;
        uint64 fadeId = 0;
    public:
        ~Popup() noexcept override { clear(); }
        explicit Popup(WndMain& owner) : owner(owner), menuPop(nullptr), link(nullptr) {}
    public:
        void clear();
    };
    typedef std::list<Popup*> PopList;

    struct MoveTable {
        Menu* home;
        Menu* prev;
        Menu* next;
        Menu* end;

        void fill(Menu* menu);
    };

    const uint32 WM_APP_MENUPOPUP = ExRegAppMessage();
    const double fontSize = 12.f;
    const int menuHeight = 28;
protected:
    WndMain* window;
public:
    Menu rootMenu;
    PopList popList;
    ExWidget* menuBar; // new
    ExWidget* oldFocus;
    Menu* focused; // ref
public:
    ~WgtMenu() noexcept override { fini(); }
    WgtMenu() : ExWidget(), menuBar(NULL), oldFocus(NULL), focused(NULL) {}
public:
    void onDrawMenuPopBkgd(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
    void onDrawMenuPop(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
    void onDrawMenuBarBkgd(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
    void onDrawMenuBar(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
    //void onDrawMenu(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage);
    uint32 onLayoutHorz(ExWidget* widget, ExCbInfo* cbinfo);
    uint32 onLayoutVert(ExWidget* widget, ExCbInfo* cbinfo);
    uint32 onActivate(ExWidget* widget, ExCbInfo* cbinfo);
    uint32 onFocused(ExWidget* widget, ExCbInfo* cbinfo);
    uint32 onHandler(ExWidget* widget, ExCbInfo* cbinfo);
    uint32 onFilter(ExWidget* widget, ExCbInfo* cbinfo);
    uint32 onLayout(ExWidget* widget, ExCbInfo* cbinfo);
    void moveMenuFocus(int dir);
    Menu* findMenu(const ExPoint& pt);
    void menuFocus(Menu* menu);
    void showPopup(Menu* link);
    bool setPopupOpacity(uint64 id, double opacity);
    Popup* popup(int x, int y, Menu* link); // popup menu
    bool setup(); // root menu
    void fini();
    bool init(WndMain* window);
    void load(); // sample
};

#endif//__wgtmenu_h__
