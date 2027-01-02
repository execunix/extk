/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <exgl.h>
#include "osal/osal.h"
#include "wgtmenu.h"
#include "wndmain.h"
#include "message.h"
#include "watch.h"
#include "res.h"
#include <memory>

const uint32 IDM_EXIT = 100;

void Menu::detach() {
    if (parent == NULL)
        return;
    Menu* head = NULL;
    if (next != this) {
        next->prev = prev;
        prev->next = next;
        head = next;
    }
    if (parent->child == this) {
        parent->child = head;
    }
    parent->size--;
    parent = next = prev = NULL;
}

void Menu::attach(Menu* menu) {
    if (menu == NULL)
        return;
    if (child && child->prev == menu) // already attached to the tail
        return;

    menu->detach();

    if (child == NULL) {
        child = menu;
        menu->next = menu;
        menu->prev = menu;
    } else {
        menu->next = child;
        menu->prev = child->prev;
        child->prev->next = menu;
        child->prev = menu;
    }
    menu->parent = this;
    size++;
}

Menu::~Menu() {
    Menu* menu;
    while (child) {
        menu = child->prev;
        menu->detach();
        delete menu;
    }
}

Menu::Menu()
    : icon(NULL), flag(0), id(0)
    , parent(NULL), child(NULL), next(NULL), prev(NULL)
    , size(0), view(NULL) {
    text[0] = hkey[0] = 0;
}

Menu* Menu::add(const char* text, int id, int flag) {
    Menu* menu = new Menu;
    exstrncpy(menu->text, text, 255);
    menu->text[255] = 0;
    menu->flag = flag;
    menu->id = id;
    attach(menu);
    return menu;
}

void WgtMenu::Popup::clear() {
    if (fadeId) owner.stopFade(fadeId);
    fadeId = 0;
    destroy();
    if (menuPop)
        delete[] menuPop;
    menuPop = NULL;
    link = NULL;
}

void WgtMenu::onDrawMenuPopBkgd(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage) {
    const Popup* popup = (const Popup*)wgtres;
#if CONF_CAIRO
    if (!canvas->prepare<AppGl>()) return;
    AppGl& gl = canvas->gc<AppGl>();
    if (!gl.saveDraw()) return;
    cairo_identity_matrix(gl);
#else
    if (!canvas->isReady()) return;
    ExglCtx& gl = canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
#endif
    gl.clip(damage);
    ExglRect rc(popup->calcRect());
    ExglColor fc; // fill color
    fc.set(0.f, 0.f, 0.f, popup->opacity);
#if CONF_CAIRO
    cairo_set_source_rgba(gl, fc.r, fc.g, fc.b, fc.a);
    cairo_rectangle(gl, rc.x, rc.y, rc.w, rc.h);
    cairo_fill(gl);
#else
    gl.fill_rect_rgba(rc, fc);
#endif

    // tbd - border
    gl.restoreDraw();
}

void WgtMenu::onDrawMenuPop(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage) {
#if CONF_CAIRO
    if (!canvas->prepare<AppGl>()) return;
    AppGl& gl = canvas->gc<AppGl>();
    if (!gl.saveDraw()) return;
    cairo_identity_matrix(gl);
#else
    if (!canvas->isReady()) return;
    ExglCtx& gl = canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
#endif
    gl.clip(damage);
    ExglRect rc(wgtres->calcRect());
    ExglPoint p2(rc.p2());

    Menu* menu = (Menu*)wgtres->getData();
    bool isFocused = wgtres->getFlags(Ex_Focused);
    for (Menu* im = focused; im->parent; im = im->parent)
        if (im->view == wgtres) isFocused = true;
    if (menu->flag & Menu::Separator) {
        ExglPoint p1(rc.x + 36.f, rc.y + menuHeight + 1.5f);
#if CONF_CAIRO
        cairo_set_source_rgb(gl, 1.f, 1.f, 1.f);
        cairo_move_to(gl, p1.x, p1.y);
        cairo_line_to(gl, p2.x, p1.y);
        cairo_set_line_width(gl, .2f);
        cairo_stroke(gl);
#else
        gl.setSourceRgb(1.f, 1.f, 1.f);
        gl.moveTo(p1.x, p1.y);
        gl.lineTo(p2.x, p1.y);
        gl.setLineWidth(.2f);
        gl.stroke();
#endif
    }
    if (menu->child) {
        double h2, x1, x2, yc;
        h2 = menuHeight / 4.5f;
        x1 = p2.x - menuHeight * .7f;
        x2 = x1 + h2;
        yc = rc.y + menuHeight / 2.f;
#if CONF_CAIRO
        cairo_set_source_rgb(gl, 1.f, 1.f, 1.f);
        cairo_move_to(gl, x1, yc - h2 * .6f);
        cairo_line_to(gl, x1, yc + h2 * .6f);
        cairo_line_to(gl, x2, yc);
        cairo_close_path(gl);
        cairo_set_line_width(gl, 1.f);
        cairo_stroke(gl);
#else
        gl.setSourceRgb(1.f, 1.f, 1.f);
        gl.moveTo(x1, yc - h2 * .6f);
        gl.lineTo(x1, yc + h2 * .6f);
        gl.lineTo(x2, yc);
        gl.closePath();
        gl.setLineWidth(1.f);
        gl.stroke();
#endif
    }
    rc.h = (double)menuHeight;
    if (!(menu->flag & Menu::Disabled) &&
        isFocused) {
#if CONF_CAIRO
        cairo_set_source_rgba(gl, .5f, .5f, .5f, .5f);
        cairo_rectangle(gl, rc.x, rc.y, rc.w, rc.h);
        cairo_fill(gl);
#else
        gl.fill_rect_rgba(rc, ExglColor(.5f));
#endif
    }
    rc.x += 36.f;
    ExglColor tc;
    if (menu->flag & Menu::Disabled)
        tc.set(.5f, .5f, .5f);
    else
        tc.set(1.f, 1.f, 1.f);
#if CONF_CAIRO
    cairo_set_font_face(gl, res.f.gothic.crf);
    cairo_set_font_size(gl, fontSize);
#else
    gl.set_font(res.f.gothic.crf, fontSize);
#endif
    exDrawText(gl, menu->text, tc, ExglText::align(menu->extents, rc, ExglText::Left));
    gl.restoreDraw();
}

void WgtMenu::onDrawMenuBarBkgd(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage) {
#if CONF_CAIRO
    if (!canvas->prepare<AppGl>()) return;
    AppGl& gl = canvas->gc<AppGl>();
    if (!gl.saveDraw()) return;
    cairo_identity_matrix(gl);
#else
    if (!canvas->isReady()) return;
    ExglCtx& gl = canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
#endif
    gl.clip(damage);
    ExglRect rc(wgtres->calcRect());
    ExglColor fc; // fill color
    fc.set(0.f, 0.f, 0.f, .5f);
#if CONF_CAIRO
    cairo_set_source_rgba(gl, fc.r, fc.g, fc.b, fc.a);
    cairo_rectangle(gl, rc.x, rc.y, rc.w, rc.h);
    cairo_fill(gl);
#else
    gl.fill_rect_rgba(rc, fc);
#endif
    gl.restoreDraw();
}

void WgtMenu::onDrawMenuBar(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage) {
#if CONF_CAIRO
    if (!canvas->prepare<AppGl>()) return;
    AppGl& gl = canvas->gc<AppGl>();
    if (!gl.saveDraw()) return;
    cairo_identity_matrix(gl);
#else
    if (!canvas->isReady()) return;
    ExglCtx& gl = canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
#endif
    gl.clip(damage);
    ExglRect rc(wgtres->calcRect());
    Menu* menu = (Menu*)wgtres->getData();
    Popup* pop = popList.empty() ? NULL : popList.back();
    bool isPopFocused = pop && pop->link == menu;
    bool isPtrEntered = !pop && wgtres->getFlags(Ex_PtrEntered);
    if (isPopFocused || isPtrEntered) {
        ExglColor fc; // fill color
        if (isPopFocused)
            fc.set(0.f, 0.f, 0.f, .75f);
        else
            fc.set(.5f, .5f, .5f, 1.f);
#if CONF_CAIRO
        cairo_set_source_rgba(gl, fc.r, fc.g, fc.b, fc.a);
        cairo_rectangle(gl, rc.x, rc.y, rc.w, rc.h);
        cairo_fill(gl);
#else
        gl.fill_rect_rgba(rc, fc);
#endif
    }
#if CONF_CAIRO
    cairo_set_font_face(gl, res.f.gothic.crf);
    cairo_set_font_size(gl, fontSize);
#else
    gl.set_font(res.f.gothic.crf, fontSize);
#endif
    exDrawText(gl, menu->text, ExglColor(1.f), ExglText::align(menu->extents, rc));
    gl.restoreDraw();
}

void Menu::measure(ExCanvas* canvas, double fontSize) {
#if CONF_CAIRO
    if (!canvas->prepare<AppGl>()) return;
    AppGl& gl = canvas->gc<AppGl>();
    if (!gl.saveDraw()) return;
    cairo_identity_matrix(gl);
#else
    if (!canvas->isReady()) return;
    ExglCtx& gl = canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
#endif
    gl.clip(nullptr);
#if CONF_CAIRO
    cairo_set_font_face(gl, res.f.gothic.crf);
    cairo_set_font_size(gl, fontSize);
#else
    gl.set_font(res.f.gothic.crf, fontSize);
#endif
    extents = gl.textMetrics(text);
    gl.restoreDraw();
}

uint32 WgtMenu::onLayoutHorz(ExWidget* widget, ExCbInfo* cbinfo) {
    ExRect* horz = (ExRect*)cbinfo->data;
    Menu* menu = (Menu*)widget->getData();
    menu->measure(window->canvas, fontSize);
    int menu_width = (int)menu->extents.width + 36;
    widget->area.set(horz->x, horz->y, menu_width, horz->h);
    horz->x += menu_width + 1;
    cbinfo->subtype = Ex_LayoutDone;
    return Ex_Continue;
}

uint32 WgtMenu::onLayoutVert(ExWidget* widget, ExCbInfo* cbinfo) {
    ExRect* vert = (ExRect*)cbinfo->data;
    Menu* menu = (Menu*)widget->getData();
    menu->measure(window->canvas, fontSize);
    int menu_width = (int)menu->extents.width + 120;
    int separator = menu->flag & Menu::Separator ? 3 : 0;
    if (vert->w < menu_width) vert->w = menu_width; // save max width
    widget->area.set(vert->x, vert->y, vert->w, menuHeight + separator);
    vert->y += menuHeight + separator;
    cbinfo->subtype = Ex_LayoutDone;
    return Ex_Continue;
}

uint32 WgtMenu::onActivate(ExWidget* widget, ExCbInfo* cbinfo) {
    return Ex_Continue;
}

uint32 WgtMenu::onFocused(ExWidget* widget, ExCbInfo* cbinfo) {
    return Ex_Continue;
}

uint32 WgtMenu::onHandler(ExWidget* widget, ExCbInfo* cbinfo) {
    if (cbinfo->exmsg->message == WM_COMMAND) {
        dprint("WM_COMMAND: %d\n", cbinfo->exmsg->wParam);
        if (cbinfo->exmsg->wParam == IDM_EXIT) {
            return Ex_Halt;
        }
        return Ex_Continue;
    }
    return Ex_Continue;
}

uint32 WgtMenu::onFilter(ExWidget* widget, ExCbInfo* cbinfo) {
    // findMenu() searches the menu tree directly, bypassing modal hit testing.
    if (window->wgtSetup.isFlagVisible()) return Ex_Continue;
    if (cbinfo->exmsg->message == WM_MOUSEMOVE) {
        if (popList.empty())
            return Ex_Continue;
        Menu* menu = findMenu(cbinfo->exmsg->pt);
        if (menu) {
            if (window->getEntered() != menu->view) {
                showPopup(menu);
            }
        }
#if 1 // like modal loop
        if (menu) {
            if (window->getEntered() != menu->view) {
                if (window->getEntered()) {
                    window->getEntered()->setFlags(Ex_PtrEntered, Ex_BitFalse);
                    window->getEntered()->damage();
                }
                window->setEntered(menu->view);
                menu->view->setFlags(Ex_PtrEntered, Ex_BitTrue);
                menu->view->damage();
            }
        }
        return Ex_Break;
#else
        return Ex_Continue;
#endif
    }
    if (cbinfo->exmsg->message == WM_LBUTTONDOWN) {
        Menu* menu = findMenu(cbinfo->exmsg->pt);
        int popcnt = (int)popList.size();
        showPopup(menu);
        if (menu) {
            //menu->view->setFlags(Ex_PtrEntered, Ex_BitFalse);
            //menu->view->damage();
            if (menu->view->getParent() == this) {
                menu->view->damage();
                if (popcnt > 0) {
                    showPopup(NULL); // hide
                    return Ex_Break; // toggle
                }
            }
            if (menu->size == 0) {
                showPopup(NULL); // hide
                HWND hwnd = window->getHwnd();
                PostMessage(hwnd, WM_COMMAND, menu->id, (LPARAM)menu);
            }
            return Ex_Break;
        }
        return Ex_Continue;
    }
    if (cbinfo->exmsg->message == WM_KEYDOWN) {
        if (focused == NULL)
            return Ex_Continue;
        Menu* menu = focused;
        switch (cbinfo->exmsg->wParam) {
            case VK_UP:
                moveMenuFocus(Ex_DirUp);
                break;
            case VK_DOWN:
                moveMenuFocus(Ex_DirDown);
                break;
            case VK_LEFT:
                moveMenuFocus(Ex_DirLeft);
                break;
            case VK_RIGHT:
                moveMenuFocus(Ex_DirRight);
                break;
            case VK_HOME:
                moveMenuFocus(Ex_DirHome);
                break;
            case VK_END:
                moveMenuFocus(Ex_DirEnd);
                break;
            case VK_SPACE:
            case VK_RETURN: {
                showPopup(NULL); // hide
                HWND hwnd = window->getHwnd();
                PostMessage(hwnd, WM_COMMAND, menu->id, (LPARAM)menu);
                break;
            }
            case VK_ESCAPE: {
                if (popList.empty())
                    return Ex_Continue;
                //Popup* pop = popList.back();
                //showPopup(pop->link);
                showPopup(NULL);
                break;
            }
            case VK_TAB: {
                #ifdef WIN32
                const bool reverse = GetKeyState(VK_SHIFT) < 0;
                #else
                const bool reverse = (cbinfo->exmsg->lParam & Ex_KeyModShift) != 0;
                #endif
                moveMenuFocus(reverse ? Ex_DirTabPrev : Ex_DirTabNext);
                break;
            }
        }
        return Ex_Break;
    }
    return Ex_Continue;
}

uint32 WgtMenu::onLayout(ExWidget* widget, ExCbInfo* cbinfo) {
    ExRect* expand = (ExRect*)cbinfo->data;
    ExRect horz(1, 1, area.w - 2, area.h - 2);
    for (int n = 0; n < rootMenu.size; n++) {
        menuBar[n].layout(horz);
    }
    *expand = horz;
    //layout(horz);
    cbinfo->subtype = Ex_LayoutDone;
    return Ex_Continue;
}

void WgtMenu::MoveTable::fill(Menu* menu) {
    home = prev = next = end = NULL;
    Menu* im = menu->parent->child; // iter
    Menu* tail = im->prev;
    bool found = false;
    while (im) {
        if (!(im->flag & Menu::Disabled)) {
            if (found && !next) next = im;
            if (im == menu) found = true;
            if (!found) prev = im;
            if (!home) home = im;
            end = im;
        }
        im = im != tail ? im->next : NULL;
    }
    if (!prev) prev = end;
    if (!next) next = home;
}

void WgtMenu::moveMenuFocus(int dir) {
    Menu* up = NULL;
    Menu* down = NULL;
    Menu* left = NULL;
    Menu* right = NULL;
    Menu* home = NULL;
    Menu* end = NULL;
    MoveTable mtBar, mtPop;
    if (focused->parent == &rootMenu) {
        mtBar.fill(focused);
        left = mtBar.prev;
        right = mtBar.next;
        mtPop.fill(focused->child);
        up = mtPop.home;
        down = mtPop.home;
        home = mtPop.home;
        end = mtPop.end;
    } else { // focus has popup
        mtPop.fill(focused);
        up = mtPop.prev;
        down = mtPop.next;
        home = mtPop.home;
        end = mtPop.end;
        Menu* bar = focused;
        while (bar->parent != &rootMenu)
            bar = bar->parent;
        mtBar.fill(bar);
        if (focused->parent->parent == &rootMenu) {
            left = mtBar.prev;
        } else {
            left = focused->parent;
        }
        if (!focused->child) {
            right = mtBar.next;
        } else {
            mtPop.fill(focused->child);
            right = mtPop.home;
        }
    }

    switch (dir) {
        case Ex_DirHome: showPopup(home); break;
        case Ex_DirEnd: showPopup(end); break;
        case Ex_DirUp: showPopup(up); break;
        case Ex_DirDown: showPopup(down); break;
        case Ex_DirLeft: showPopup(left); break;
        case Ex_DirRight: showPopup(right); break;
        case Ex_DirTabPrev: showPopup(left); break;
        case Ex_DirTabNext: showPopup(right); break;
    }
}

Menu* WgtMenu::findMenu(const ExPoint& pt) {
    ExWidget* w = getPointOwner(pt);
    Menu* menu = w ? (Menu*)w->getData() : NULL;
    if (!menu) {
        PopList::iterator i = popList.begin();
        while (i != popList.end() && !menu) {
            Popup* pop = *i++;
            w = pop->getPointOwner(pt);
            menu = w ? (Menu*)w->getData() : NULL;
        }
    }
    return menu;
}

void WgtMenu::menuFocus(Menu* menu) {
    if (menu != NULL) {
        if (oldFocus == NULL)
            oldFocus = window->getFocused();
        window->giveFocus(menu->view);
    } else {
        window->giveFocus(oldFocus);
        oldFocus = NULL;
    }
    focused = menu;
}

void WgtMenu::showPopup(Menu* link) {
    while (!popList.empty()) {
        Popup* pop = popList.front();
        if (pop->link == link) {
            menuFocus(link);
            return; // already poped
        }
        if (link && link->view->getParent() == pop)
            break;
        pop->link->view->damage();
        popList.pop_front();
        delete pop;
    }
    if (link && link->size != 0) {
        const ExBox& bx = link->view->calcBox();
        std::unique_ptr<Popup> pop(popList.empty() ? popup(bx.l, bx.b, link) : popup(bx.r, bx.t, link));
        if (!pop) {
            // No child views exist when the batch failed. Keep navigation
            // on the last successfully opened level.
            menuFocus(popList.empty() ? nullptr : popList.front()->link);
            return;
        }
        popList.push_front(pop.get());
        (void)pop.release();
    }
    menuFocus(link);
}

bool WgtMenu::setPopupOpacity(uint64 id, double opacity) {
    for (Popup* pop : popList) {
        if (pop->fadeId != id || pop->getFlags(Ex_Destroyed) || pop->opacity == opacity) continue;
        pop->opacity = opacity;
        pop->damage();
        return true;
    }
    return false;
}

WgtMenu::Popup* WgtMenu::popup(int x, int y, Menu* link) {
    auto owner = std::make_unique<Popup>(*window);
    Popup* const pop = owner.get();
    ExRect rc;
    pop->init(window);
    pop->link = link;
    pop->layout(rc.set(x, y, 100, 30));
    pop->menuPop = new ExWidget[link->size];
    auto& pool = gWatchGui.cbpool;
    // Limit this batch to 16 items with three registrations each.
    ExCallbackBatch<16 * 3> batch;
    const ExCallback layout(this, &WgtMenu::onLayoutVert);
    const ExCallback activate(this, &WgtMenu::onActivate);
    const ExCallback focus(this, &WgtMenu::onFocused);
    for (int n = 0; n < link->size; ++n) {
        ExWidget& item = pop->menuPop[n];
        if (!batch.add(item.tryAddListenerCopy(pool, layout, Ex_CbLayout)) ||
            !batch.add(item.tryAddListenerCopy(pool, activate, Ex_CbActivate)) ||
            !batch.add(item.tryAddListenerCopy(pool, focus, Ex_CbGotFocus))) {
            return nullptr;
        }
    }
    (void)batch.commit();
    Menu* menu = link->child;
    ExRect vert(1, 1, 1, 1);
    for (int n = 0; n < link->size; n++) {
        menu->view = &pop->menuPop[n];
        pop->menuPop[n].setData(menu);
        pop->menuPop[n].init(pop, menu->text);
        pop->menuPop[n].setFlags(Ex_Selectable | Ex_FocusRender);
        pop->menuPop[n].drawFunc = ExDrawFunc(this, &WgtMenu::onDrawMenuPop);
        pop->menuPop[n].layout(vert);
        menu = menu->next;
    }
    pop->drawFunc = ExDrawFunc(this, &WgtMenu::onDrawMenuPopBkgd);
    pop->area.w = vert.w + 2;
    pop->area.h = vert.y + 2;
    // tbd - Adjust the position to fit the window size.
    for (int n = 0; n < link->size; n++) {
        pop->menuPop[n].area.w = vert.w; // expand max width
    }
    pop->fadeId = window->startFade();
    if (!pop->fadeId) pop->opacity = DemoAnimation::menuOpacity;
    return owner.release();
}

bool WgtMenu::setup() {
    auto& pool = gWatchGui.cbpool;
    const ExCallback layout(this, &WgtMenu::onLayoutHorz);
    const ExCallback activate(this, &WgtMenu::onActivate);
    const ExCallback focus(this, &WgtMenu::onFocused);
    menuBar = new ExWidget[rootMenu.size];
    Menu* menu = rootMenu.child;
    for (int n = 0; n < rootMenu.size; n++) {
        menu->view = &menuBar[n];
        menuBar[n].setData(menu);
        menuBar[n].init(this, menu->text);
        menuBar[n].setFlags(Ex_Selectable | Ex_AutoHighlight | Ex_FocusRender);
        if (!menuBar[n].tryAddListenerCopy(pool, layout, Ex_CbLayout) ||
            !menuBar[n].tryAddListenerCopy(pool, activate, Ex_CbActivate) ||
            !menuBar[n].tryAddListenerCopy(pool, focus, Ex_CbGotFocus)) return false;
        menuBar[n].drawFunc = ExDrawFunc(this, &WgtMenu::onDrawMenuBar);
        menu = menu->next;
    }
    drawFunc = ExDrawFunc(this, &WgtMenu::onDrawMenuBarBkgd);
    return true;
}

void WgtMenu::fini() {
    while (!popList.empty()) {
        Popup* pop = popList.front();
        popList.pop_front();
        delete pop;
    }
    destroy();
    if (menuBar)
        delete[] menuBar;
    menuBar = NULL;
}

bool WgtMenu::init(WndMain* window) {
    ExWidget::init(window, "WgtMenu");
    this->window = window;
    ExCallbackBatch<3> batch;
    if (!batch.add(window->tryAddFilterCopy(gWatchGui.cbpool, ExCallback(this, &WgtMenu::onFilter), 0)) ||
        !batch.add(window->tryAddHandlerCopy(gWatchGui.cbpool, ExCallback(this, &WgtMenu::onHandler))) ||
        !batch.add(tryAddListenerCopy(gWatchGui.cbpool, ExCallback(this, &WgtMenu::onLayout),
                                      Ex_CbLayout))) return false;
    load();
    return setup() && batch.commit();
}

void WgtMenu::load() {
    Menu* const fileMenu = rootMenu.add("File", 1000);
    fileMenu->add("New Project...", 1001);
    fileMenu->add("New File...", 1002, Menu::Separator);
    fileMenu->add("Open Project...", 1003);
    fileMenu->add("Open File...", 1004);
    fileMenu->add("Start Page", 1005, Menu::Separator);
    fileMenu->add("Open from Source Control", 1006);
    fileMenu->add("Exit", IDM_EXIT);

    Menu* const editMenu = rootMenu.add("Edit", 2000);
    Menu* const goTo = editMenu->add("Go To", 2001);
    goTo->add("Go To Line...", 2002);
    goTo->add("Go To All...", 2003);
    goTo->add("Go To File...", 2004);
    Menu* const find = editMenu->add("Find and Replace", 2005, Menu::Separator);
    find->add("Quick Find", 2006);
    find->add("Quick Replace", 2007);
    find->add("Find In Files", 2008);
    find->add("Replace In Files", 2009);
    editMenu->add("Undo", 2010);
    editMenu->add("Redo", 2011, Menu::Separator);
    editMenu->add("Cut", 2012);
    editMenu->add("Copy", 2013);
    editMenu->add("Paste", 2014);

    Menu* const viewMenu = rootMenu.add("View", 3000);
    viewMenu->add("Code", 3001, Menu::Separator);
    viewMenu->add("Start Page", 3002, Menu::Separator);
    viewMenu->add("Solution Explorer", 3003);
    viewMenu->add("Team Explorer", 3004);
    viewMenu->add("Server Explorer", 3005);
    viewMenu->add("SQL Server Object Explorer", 3006, Menu::Separator);
    viewMenu->add("Call Hierarchy", 3007);

    Menu* const windowMenu = rootMenu.add("Window", 4000);
    windowMenu->add("New Window", 4001);
    windowMenu->add("Split", 4002, Menu::Separator);
    windowMenu->add("Float", 4003);
    windowMenu->add("Float All", 4004);
    windowMenu->add("Dock", 4005, Menu::Disabled);
    windowMenu->add("Auto Hide", 4006, Menu::Disabled);
    windowMenu->add("Hide", 4007, Menu::Separator | Menu::Disabled);
    windowMenu->add("Pin Tab", 4008, Menu::Separator);

    Menu* const helpMenu = rootMenu.add("Help", 5000);
    helpMenu->add("View Help", 5001);
    helpMenu->add("Add and Remove Help Content", 5002);
    helpMenu->add("Set Help Preference", 5003, Menu::Separator);
    helpMenu->add("Send Feedback", 5004, Menu::Separator);
    helpMenu->add("Register Product", 5005);
    helpMenu->add("Technical Support", 5006);
    helpMenu->add("Online Privacy Statement...", 5007);
    helpMenu->add("Manage Visual Studio Performance", 5008);
    helpMenu->add("Check for Updates", 5009);
}
