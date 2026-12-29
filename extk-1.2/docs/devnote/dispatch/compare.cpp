/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <extk2.h>
#include <glib.h>
#include <wayland-server-core.h>
#include <cstdio>
#include <cstdlib>
#include <string>

static void verify(bool value, int line) {
    if (!value) {
        std::fprintf(stderr, "Check failed at line %d\n", line);
        std::exit(1);
    }
}

#define check(expr) verify((expr), __LINE__)

struct ExtkCase {
    ExWidget widget;
    std::string log;
    bool first = true;
    ExCallback a{this, &ExtkCase::onA};
    ExCallback b{this, &ExtkCase::onB};
    ExCallback c{this, &ExtkCase::onC};

    void emit() { widget.invokeListener(Ex_CbActivate); }
    uint32 onA(ExWidget*, ExCbInfo*) {
        log += 'A';
        if (first) {
            first = false;
            check(b.unbind());
            check(b.pendingRemoval());
            check(widget.addListener(c, Ex_CbActivate, 6));
            log += '(';
            emit();
            log += ')';
        }
        return Ex_Continue;
    }
    uint32 onB(ExWidget*, ExCbInfo*) { log += 'B'; return Ex_Continue; }
    uint32 onC(ExWidget*, ExCbInfo*) { log += 'C'; return Ex_Continue; }

    void run() {
        check(widget.init(nullptr) == 0);
        check(widget.addListener(a, Ex_CbActivate, 4));
        check(widget.addListener(b, Ex_CbActivate, 5));
        emit();
        check(!b.registered());
        log += '/';
        emit();
        std::printf("libex2 nested    %s\n", log.c_str());
        check(log == "A(A)/AC");
        ExWidget other;
        check(other.init(nullptr) == 0);
        check(!other.addListener(a, Ex_CbActivate));
        ExCallbackPool<ExCallback, 2> pool;
        const auto old = other.tryAddListenerCopy(pool, a, Ex_CbActivate);
        check(old && old.unbind());
        const auto current = other.tryAddListenerCopy(pool, a, Ex_CbActivate);
        check(current && !old && !old.unbind());
        log.clear();
        other.invokeListener(Ex_CbActivate);
        check(log == "A" && current.unbind());
        ExLife life;
        const auto link = other.link(life.weak(), this, &ExtkCase::onB, Ex_CbActivate);
        check(link.linked());
        other.invokeListener(Ex_CbActivate);
        life.invalidate();
        check(!link.linked());
        other.invokeListener(Ex_CbActivate);
        check(log == "AB");
        std::puts("libex2 direct, pool reuse, link expiry: OK");
    }
};

struct WaylandCase {
    wl_signal signal{};
    wl_listener a{}, b{}, c{};
    std::string log;
    bool first = true;

    static void notify(wl_listener* listener, void* data) {
        auto& self = *static_cast<WaylandCase*>(data);
        self.log += listener == &self.a ? 'A' : listener == &self.b ? 'B' : 'C';
        if (listener == &self.a && self.first) {
            self.first = false;
            wl_list_remove(&self.b.link);
            wl_signal_add(&self.signal, &self.c);
            self.log += '(';
            wl_signal_emit_mutable(&self.signal, &self);
            self.log += ')';
        }
    }

    void run() {
        wl_signal_init(&signal);
        a.notify = b.notify = c.notify = notify;
        wl_signal_add(&signal, &a);
        wl_signal_add(&signal, &b);
        wl_signal_emit_mutable(&signal, this);
        log += '/';
        wl_signal_emit_mutable(&signal, this);
        wl_list_remove(&a.link);
        wl_list_remove(&c.link);
        std::printf("Wayland nested   %s\n", log.c_str());
        check(log == "A(AC)/AC");
    }
};

struct Chain {
    std::string log;
    uint32 result;
    uint32 onA(ExObject*, ExCbInfo*) { log += 'A'; return result; }
    uint32 onB(ExObject*, ExCbInfo*) { log += 'B'; return Ex_Continue; }
    uint32 onC(ExObject*, ExCbInfo*) { log += 'C'; return Ex_Continue; }

    void run(uint32 code, const char* expected) {
        log.clear();
        result = code;
        ExListenerList list;
        ExCbInfo info{1};
        ExCallback b{this, &Chain::onB}, a{this, &Chain::onA}, c{this, &Chain::onC};
        check(list.add(b, 1, 5));
        check(list.add(a, 1, 5));
        check(list.add(c, 1, 4));
        list.invoke(1, static_cast<ExObject*>(nullptr), &info);
        log += '/';
        list.invoke(1, static_cast<ExObject*>(nullptr), &info);
        std::printf("libex2 code %u    %s\n", unsigned(code), log.c_str());
        check(log == expected);
    }
};

static gboolean removeA(gpointer data) {
    *static_cast<std::string*>(data) += 'A';
    return FALSE;
}
static gboolean keepB(gpointer data) {
    *static_cast<std::string*>(data) += 'B';
    return TRUE;
}
static void glibCase() {
    std::string log;
    GHookList hooks{};
    g_hook_list_init(&hooks, sizeof(GHook));
    for (GHookCheckFunc fn : {removeA, keepB}) {
        GHook* const hook = g_hook_alloc(&hooks);
        hook->data = &log;
        hook->func = reinterpret_cast<gpointer>(fn);
        g_hook_append(&hooks, hook);
    }
    g_hook_list_invoke_check(&hooks, FALSE);
    log += '/';
    g_hook_list_invoke_check(&hooks, FALSE);
    g_hook_list_clear(&hooks);
    std::printf("GLib check       %s\n", log.c_str());
    check(log == "AB/B");
}

int main() {
    ExtkCase extk;
    extk.run();
    WaylandCase{}.run();
    Chain chain;
    chain.run(Ex_Continue, "CAB/CAB");
    chain.run(Ex_Remove, "CAB/CB");
    chain.run(Ex_Break, "CA/CA");
    chain.run(Ex_End, "CA/CB");
    glibCase();
}
