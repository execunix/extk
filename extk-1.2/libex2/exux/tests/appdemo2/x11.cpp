/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "demo_gl.h"
#include "osal/osal.h"
#if !CONF_CAIRO
#include <excore.h>
#include <explat.h>
#endif
#include <algorithm>
#include <exapp.h>
#include <exgl.h>
#include <exmodule.h>
#include <exwproc.h>
#include "res.h"
#include "watch.h"
#include "view/drawing.h"
#include "view/wgtmenu.h"
#include "view/wgtuseredit.h"
#include <X11/keysym.h>
#include <cassert>
#include <cmath>
#include <cstring>
#include <limits>
#include <vector>

static void testSquarePane()
{
    // The title and status bar use a zero corner radius. Both backends
    // must fill the pane and leave pixels outside the damage untouched.
    ExCanvas canvas;
    assert(canvas.init(48, 24));
    const ExRegion damage(ExBox(8, 4, 40, 20));
    {
        demo2::DemoGl gl(&canvas, &damage);
        demo2::drawPane(gl, ExglRect(0, 0, 48, 24), 0.,
                        ExglColor(1., 0., 0.), ExglColor(0., 0., 1.));
#if CONF_CAIRO
        assert(cairo_status(gl) == CAIRO_STATUS_SUCCESS);
#else
        assert(gl.status() == ExglStatus::Ok);
#endif
    }
    uint32 pixel = 0;
    assert(canvas.fbo.getPixel(24, 12, pixel) && pixel == 0xffff0000U);
    assert(canvas.fbo.getPixel(7, 12, pixel) && pixel == 0U);
    assert(canvas.fbo.getPixel(24, 20, pixel) && pixel == 0U);
}

static void testTextAlignment()
{
    ExCanvas canvas;
    assert(canvas.init(320, 42));
    demo2::DemoGl gl(&canvas, nullptr);
#if CONF_CAIRO
    cairo_set_font_face(gl, demo2::res.f.gothic.crf);
    cairo_set_font_size(gl, 16.);
#else
    gl.set_font(demo2::res.f.gothic.crf, 16.);
#endif
    const ExglRect box(0, 0, 320, 42);
    const auto metrics = gl.textMetrics("A");
    const auto direct = ExglText::align(metrics, box, ExglText::Right);
    assert(std::abs(direct.x + metrics.xBearing + metrics.width - box.w) < 1e-6);
    assert(std::abs(direct.y + metrics.descent - (box.h + metrics.height) * .5) < 1e-6);

    demo2::AppTextLayout line;
#if CONF_CAIRO
    // Cairo keeps the ink edge for padded labels and fixed cells.
    const auto checkInk = [&](const char* text, size_t first, double tab, double cell) {
        assert(line.shape(gl.gc(), text, tab, cell));
        const auto at = line.align(gl.gc(), box, ExglText::Right);
        assert(std::abs(at.x + line.xAt(first) - direct.x) < 1e-6);
    };
    checkInk(" A", 1, 0., 0.);
    checkInk("A ", 0, 0., 0.);
    checkInk(u8"\u00a0A", 2, 0., 0.);
    checkInk(u8"\u3000A", 3, 0., 0.);
    checkInk("\tA", 1, 0., 0.);
    checkInk("A\t", 0, 0., 0.);
    checkInk("A", 0, 40., 0.);
    checkInk("A", 0, 0., 40.);
#endif
    // Reusing a line must reset the alignment policy for plain labels.
    assert(line.shape(gl.gc(), "Move Left"));
    assert(line.align(gl.gc(), box, ExglText::Left).x == 0.);
    assert(line.align(gl.gc(), box, ExglText::Right).x == box.w - line.width());
    assert(line.shape(gl.gc(), {}) && line.align(gl.gc(), box).x == box.w * .5);
    assert(line.shape(gl.gc(), u8"\u1112\u1161") && line.xAt(3) == 0.);
    assert(line.xAfter(3) == line.width() && line.xAfter(0) == 0. && line.xAfter(9) == line.width());
    assert(!line.shape(gl.gc(), "A\tB", std::numeric_limits<double>::quiet_NaN()));
    assert(!line.shape(gl.gc(), "ABC", 0., std::numeric_limits<double>::infinity()));
    assert(line.width() == 0. && line.xAfter(1) == 0.);
}

static void testTextCache()
{
    struct CountedLine : demo2::AppTextLayout {
        int shapes = 0;
        bool shape(demo2::DemoGl::Context* cr, std::string_view text) {
            ++shapes;
            return demo2::AppTextLayout::shape(cr, text);
        }
    };
    ExCanvas canvas;
    assert(canvas.init(240, 60));
    demo2::DemoGl gl(&canvas, nullptr);
    auto* const face = demo2::res.f.gothic.crf;
#if CONF_CAIRO
    cairo_set_font_face(gl, face);
    cairo_set_font_size(gl, 16.);
#else
    gl.set_font(face, 16.);
#endif
    ExTextLineCache<CountedLine> cache;
    const auto draw = [&](double x, double color, uint32 flags) {
#if CONF_CAIRO
        exDrawText<CountedLine>(gl.gc(), "Label", {x, 0., 100., 40.}, flags,
                                [&] { cairo_set_source_rgb(gl, color, color, color); }, &cache, face, 16.);
#else
        exDrawText<CountedLine>(gl.gc(), "Label", {x, 0., 100., 40.}, flags,
                                [&] { gl.setSourceRgb(color, color, color); }, &cache, face, 16.);
#endif
    };
    draw(0., 1., ExglText::Left);
    draw(100., .5, ExglText::Right);
    const auto* line = cache.shape(gl.gc(), "Label", face, 16.);
    assert(line && line->shapes == 1);
    assert(cache.shape(gl.gc(), "New", face, 16.) && line->shapes == 2);
#if CONF_CAIRO
    cairo_set_font_face(gl, face);
    cairo_set_font_size(gl, 18.);
#else
    gl.set_font(face, 18.);
#endif
    assert(cache.shape(gl.gc(), "New", face, 18.) && line->shapes == 3);
    assert(!cache.shape(gl.gc(), "\xff", face, 18.));
    assert(cache.shape(gl.gc(), "New", face, 18.) && line->shapes == 5);
}

static void testTextOutput()
{
    const auto render = [](const char* text, uint32 flags, const ExglColor& color, int variant) {
        constexpr int width = 140, height = 44;
        std::vector<uint32> pixels(width * height, 0xffffffffU);
        ExCanvas canvas;
        assert(canvas.init(width, height, {pixels.data(), pixels.size() * sizeof(uint32)}));
        {
            demo2::DemoGl gl(&canvas, nullptr);
#if CONF_CAIRO
            cairo_set_font_face(gl, demo2::res.f.gothic.crf);
            cairo_set_font_size(gl, 16.);
#else
            gl.set_font(demo2::res.f.gothic.crf, 16.);
#endif
            const ExglRect box(3, 2, width - 6, height - 4);
            const auto point = ExglText::align(gl.textMetrics(text), box, flags);
#if CONF_CAIRO
            cairo_move_to(gl, 1., 2.);
#else
            gl.moveTo(1., 2.);
#endif
            if (variant == 0) exDrawText(gl, text, color, box, flags);
            if (variant == 1) exDrawText(gl, text, color, point);
            if (variant == 2) {
#if CONF_CAIRO
                cairo_set_source_rgb(gl, color.r, color.g, color.b);
                cairo_move_to(gl, point.x, point.y);
                cairo_show_text(gl, text);
#else
                gl.setSourceRgb(color.r, color.g, color.b);
                gl.drawText(text, point.x, point.y);
#endif
            }
            double x, y;
#if CONF_CAIRO
            cairo_get_current_point(gl, &x, &y);
            cairo_text_extents_t ext{};
            cairo_text_extents(gl, text, &ext);
            assert(std::abs(x - point.x - ext.x_advance) < .01 && std::abs(y - point.y) < .01);
#else
            gl.gc()->getCurrentPoint(x, y);
            assert(x == 1. && y == 2.);
#endif
        }
        const bool visible = std::any_of(pixels.begin(), pixels.end(), [](uint32 p) { return p != 0xffffffffU; });
        assert(visible == (*text != 0));
        return pixels;
    };
    for (const char* text : {"Move Left", "  Test  ", "A", "123.45", ""}) {
        for (const auto h : {ExglText::Left, ExglText::Center, ExglText::Right}) {
            for (const auto v : {ExglText::Top, ExglText::VCenter, ExglText::Bottom}) {
                for (const auto& color : {ExglColor(0.), ExglColor(.25, .1, .4, .5)}) {
                    const auto reference = render(text, h | v, color, 2);
                    assert(render(text, h | v, color, 0) == reference);
                    assert(render(text, h | v, color, 1) == reference);
                }
            }
        }
    }
}

static void testTextBlock()
{
    using Direction = ExTextLayout::Block::Direction;
    const auto render = [](const char* text, Direction direction = Direction::Auto) {
        constexpr int width = 96, height = 100;
        std::vector<uint32> pixels(width * height);
        ExCanvas canvas;
        assert(canvas.init(width, height, {pixels.data(), pixels.size() * sizeof(uint32)}));
        demo2::AppTextBlock block;
        const ExglRect area(0, 0, 26, 96);
        ExTextLayout::Block::Options options;
        options.cellWidth = 12.;
        options.direction = direction;
        options.lineGap = 2.;
        options.align = ExglText::Left | ExglText::VCenter;
        {
            demo2::DemoGl gl(&canvas, nullptr);
#if CONF_CAIRO
            cairo_set_font_face(gl, demo2::res.f.gothic.crf);
            cairo_set_font_size(gl, 16.);
#else
            gl.set_font(demo2::res.f.gothic.crf, 16.);
#endif
            assert(block.layout(gl.gc(), "A", area, options));
            const double row = block.height();
            assert(row > 0. && block.layout(gl.gc(), text, area, options));
            assert(std::abs(block.height() - (3. * row + 4.)) < 1e-6);
        }
        // A dragged popup reuses the paragraph with a new drawing context.
        {
            demo2::DemoGl gl(&canvas, nullptr);
#if CONF_CAIRO
            cairo_set_font_face(gl, demo2::res.f.gothic.crf);
            cairo_set_font_size(gl, 16.);
            cairo_set_source_rgb(gl, 1., 1., 1.);
#else
            gl.set_font(demo2::res.f.gothic.crf, 16.);
            gl.setSourceRgb(1., 1., 1.);
#endif
            block.draw(gl.gc(), 6., 2.);
            block.draw(gl.gc(), 54., 2.);
#if CONF_CAIRO
            assert(cairo_status(gl) == CAIRO_STATUS_SUCCESS);
#else
            assert(gl.status() == ExglStatus::Ok);
#endif
        }
        assert(std::any_of(pixels.begin(), pixels.end(), [](uint32 p) { return p != 0; }));
        for (int y = 0; y < height; ++y) {
            const auto first = pixels.begin() + y * width;
            assert(std::equal(first, first + 48, first + 48));
        }
        return pixels;
    };
    assert(render("ABCDE") == render("AB\r\nCD\nE"));
    assert(render(u8"A\n\n\u1112\u1161") == render(u8"A\r\n\r\n\ud558"));
    assert(render("A\n([\nB", Direction::Rtl) == render("A\n])\nB"));
}

static void testFontFallback()
{
    // The bundled Myeongjo lacks U+00E9. Only the middle grapheme needs Gothic.
    auto* const gothic = demo2::res.f.gothic.crf;
#if CONF_CAIRO
    AppGl::Face face;
    assert(face.load(demo2::res.path, "font/NanumMyeongjo.ttf"));
    auto* const serif = face.crf;
#else
    const auto& fonts = demo2::res.f.resources;
    const auto file = ExPath::join(demo2::res.path, "font/NanumMyeongjo.ttf");
    std::string error;
    assert(fonts && fonts->font("") == gothic && fonts->loadFont("serif", file, error));
    auto* const serif = fonts->font("serif");
#endif
    assert(gothic && serif && gothic != serif);
    const auto render = [&](bool reference) {
        constexpr int width = 160, height = 56;
        std::vector<uint32> pixels(width * height);
        ExCanvas canvas;
        assert(canvas.init(width, height, {pixels.data(), pixels.size() * sizeof(uint32)}));
        {
            demo2::DemoGl gl(&canvas, nullptr);
#if CONF_CAIRO
            cairo_set_font_face(gl, serif);
            cairo_set_font_size(gl, 32.);
            cairo_set_source_rgb(gl, 1., 1., 1.);
#else
            gl.set_font(serif, 32.);
            gl.setSourceRgb(1., 1., 1.);
#endif
            if (reference) {
                exDrawText(gl, "A", ExglColor(1.), ExglPoint(8., 40.));
#if CONF_CAIRO
                cairo_set_font_face(gl, gothic);
                cairo_set_font_size(gl, 32.);
#else
                gl.set_font(gothic, 32.);
#endif
                exDrawText(gl, u8"\u00e9", ExglColor(1.), ExglPoint(48., 40.));
#if CONF_CAIRO
                cairo_set_font_face(gl, serif);
                cairo_set_font_size(gl, 32.);
#else
                gl.set_font(serif, 32.);
#endif
                exDrawText(gl, "B", ExglColor(1.), ExglPoint(88., 40.));
            } else {
                demo2::AppTextLayout line;
                assert(line.shape(gl.gc(), u8"Ae\u0301B", 0., 40.));
                assert(line.width() == 120. && line.xAt(2) == 40. && line.byteAt(80.) == 4);
                line.draw(gl.gc(), 8., 40.);
#if CONF_CAIRO
                assert(cairo_get_font_face(gl) == serif);
                // The last run starts at B, after the fallback glyph.
                assert(line.shape(gl.gc(), u8"A\u00e9B"));
                const ExglRect bounds(0, 0, width, height);
                const auto right = line.align(gl.gc(), bounds, ExglText::Right);
                const auto b = ExglText::align(gl.textMetrics("B"), bounds, ExglText::Right);
                assert(std::abs(right.x + line.xAt(3) - b.x) < 1e-6);
#else
                assert(gl.gc()->font == serif);
#endif
                assert(line.shape(gl.gc(), u8"\u00e9"));
                const ExglRect box(0, 0, width, height);
                const auto flags = ExglText::Center | ExglText::VCenter;
                const auto at = line.align(gl.gc(), box, flags);
                const auto advance = line.width();
#if CONF_CAIRO
                cairo_set_font_face(gl, gothic);
                cairo_set_font_size(gl, 32.);
#else
                gl.set_font(gothic, 32.);
#endif
                assert(line.shape(gl.gc(), u8"\u00e9"));
                const auto expected = line.align(gl.gc(), box, flags);
                assert(at.x == expected.x && at.y == expected.y);
                assert(std::fabs(line.width() - advance) < 1e-6);
            }
#if CONF_CAIRO
            assert(cairo_status(gl) == CAIRO_STATUS_SUCCESS);
#else
            assert(gl.status() == ExglStatus::Ok);
#endif
        }
        assert(std::any_of(pixels.begin(), pixels.end(), [](uint32 p) { return p != 0; }));
        return pixels;
    };
    assert(render(false) == render(true));
#if CONF_CAIRO
    face.destroy();
#endif
}

static void testJoinedJamo()
{
    ExWindow win;
    win.init("joined-jamo", 800, 480);
    win.canvas = new ExCanvas;
    assert(win.canvas->init(&win));
    demo2::WgtUserEdit edit;
    assert(edit.init(&win));
    auto* const field = edit.getChildHead();
    auto* save = field;
    while (save && std::strcmp(save->getName(), "user_save")) save = save->getBroNext();
    assert(field && save && edit.open(field) && win.getFocused() == field);
    const auto key = [&](uint32 value) {
        ExMsg event(None, WM_KEYDOWN, value);
        edit.onKeyDown(event, false);
    };
    for (const auto remove : {VK_BACK, VK_DELETE}) {
        edit.onChar(U'\u1100');
        edit.onChar(U'a');
        edit.onChar(U'\u1161');
        key(VK_LEFT);
        if (remove == VK_DELETE) key(VK_LEFT);
        key(remove);
        assert(!save->getFlags(Ex_Ghost));
        // Removing the separator joins both jamo. Backspace must erase them together.
        key(VK_BACK);
        assert(save->getFlags(Ex_Ghost));
    }
#if defined(__cpp_rtti) || defined(_CPPRTTI)
    auto* const target = ExTextInputTarget::focused(win);
    assert(target);
    const int32 left = field->getRect().x + 10;
    assert(target->textInput({ExTextInput::Commit, "   A"}));
    ExMsg click(None, WM_LBUTTONUP);
    click.pt.set(left, target->textCursorRect().y);
    ExCbInfo info(Ex_CbActivate, 0U, &click);
    field->invokeListener(Ex_CbActivate, &info);
    assert(target->textCursorRect().x == left);
    key(VK_RIGHT);
    assert(target->textCursorRect().x > left);
    key(VK_HOME);
    for (int i = 0; i < 4; ++i) key(VK_DELETE);
    assert(save->getFlags(Ex_Ghost));
    assert(target->textInput({ExTextInput::Commit, u8"\u1161"}));
    key(VK_HOME);
    assert(target->textInput({ExTextInput::Preedit, u8"\u1112", 3}));
    const int32 preview = target->textCursorRect().x;
    assert(preview > left);
    assert(target->textInput({ExTextInput::Commit, u8"\u1112"}));
    assert(target->textCursorRect().x == preview);
#endif
    edit.reject();
    win.destroy();
    ExApp::collect();
}

static void background(void*, ExCanvas* canvas, const ExWgtRes*, const ExRegion* damage)
{
    ExglCtx& gl = canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
    gl.clip(damage);
    gl.set_source_rgb(.2, .3, .4);
    gl.paint();
    gl.restoreDraw();
}

static void testDamage(int32 width, const ExPoint& delta, const ExPoint& intermediate = ExPoint(0))
{
    ExWindow win;
    win.init("damage", width, 480);
    win.canvas = new ExCanvas;
    assert(win.canvas->init(&win));
    win.drawFunc = ExDrawFunc(background, static_cast<void*>(nullptr));
    demo2::WgtMenu menu;
    assert(menu.init(&win));
    ExRect bounds(8, 8, 184, 440);
    menu.layout(bounds);
    assert(win.render() == 0U);
    ExRegion painted;
    menu.setCurrentPage(1);
    assert(win.render(painted) == 0U);
    assert(painted.contain(menu.getPageItem(0)->getBox()) == Ex_OverlapIn);
    assert(painted.contain(menu.getPageItem(1)->getBox()) == Ex_OverlapIn);
    assert(painted.contain(menu.getPageItem(2)->getBox()) == Ex_OverlapOut);
    menu.setCurrentPage(1);
    assert(win.render(painted) == 0U && painted.empty());
    menu.setExpanded(true);
    assert(win.render(painted) == 0U && !painted.empty());
    assert(painted.contain(menu.getPageItem(0)->getBox()) == Ex_OverlapOut);

    menu.setVisible(false);
    demo2::WgtUserEdit edit;
    assert(edit.init(&win) && edit.open());
    assert(win.render(painted) == 0U && painted.contain(0, 0));
    assert(win.getSelectable(ExPoint(12, 12)) == &edit);
    const auto* field = edit.getChildHead();
    const ExPoint start = field->area.u.pt;
    const ExRect panel((width - 600) / 2, 72, 600, 336);
    const ExPoint title(panel.x + 10, panel.y + 10);
    uint32 stamp = 1000;
    const auto pointer = [&](int type, const ExPoint& offset) {
        ExMsg msg(None, type);
        msg.pt = title + offset;
        msg.time = ++stamp;
        ExCbInfo info(Ex_CbUnknown, 0U, &msg);
        ProcWndEvent(&win, &info);
    };
    pointer(WM_LBUTTONDOWN, ExPoint(0));
    assert(win.getCapture() == &edit);
    if (intermediate != ExPoint(0)) pointer(WM_MOUSEMOVE, intermediate);
    pointer(WM_LBUTTONUP, delta);
    assert(!win.getCapture() && field->area.u.pt == start + delta);
    assert(win.render(painted) == 0U && !painted.contain(0, 0));
    ExBox previous(panel);
    previous.inset(-1, -1);
    ExBox current(previous);
    current.move(delta);
    assert(painted.contain(previous) == Ex_OverlapIn && painted.contain(current) == Ex_OverlapIn);
    if (!ExBox::isIntersect(previous, current)) {
        ExRegion expected(previous);
        expected.combine(current);
        assert(painted == expected); // Leave the gap between disjoint panels untouched.
    } else if (intermediate == ExPoint(0)) {
        assert(painted.n_boxes == 1);
    }
    assert(win.getSelectable(field->getRect().center()) == field);

    // The translucent panel and its outer stroke must match a full redraw.
    const auto& fbo = win.canvas->fbo;
    const std::vector<uint8> partial(fbo.bits, fbo.bits + fbo.getBitsSize());
    win.damage(ExBox(win.area));
    assert(win.render() == 0U && !std::memcmp(partial.data(), fbo.bits, partial.size()));
    // Damage beside the title must not draw text again outside the requested clips.
    win.damage(ExBox(current.l + 2, current.t + 2, current.l + 8, current.t + 8));
    win.damage(ExBox(current.l + 2, current.t + 20, current.l + 8, current.t + 26));
    assert(win.render(painted) == 0U && painted.n_boxes == 2);
    assert(!std::memcmp(partial.data(), fbo.bits, partial.size()));

    // Switching keypads must not invalidate the entire scrim.
    for (const char* mode : {"user_mode_cheonjiin", "user_mode_dubeolsik"}) {
        auto* button = edit.getChildHead();
        while (button && std::strcmp(button->getName(), mode)) button = button->getBroNext();
        assert(button);
        button->invokeListener(Ex_CbActivate);
        assert(button->getFlags(Ex_Set));
        assert(win.render(painted) == 0U && !painted.empty() && !painted.contain(0, 0));
    }
    edit.reject();
    assert(win.render(painted) == 0U && painted.contain(0, 0));
    win.destroy();
    ExApp::collect();
}

extern "C" int __wrap_main()
{
    auto& watch = demo2::gWatchGui;
    assert(ExModule::init(&watch));
    assert(static_cast<ExWatch&>(watch).init(8, 0));
    assert(watch.enter() && ExApp::initX11(&watch));
    std::strcpy(demo2::env.cwd, ".");
    assert(demo2::initRes() && demo2::res.f.gothic.crf && demo2::res.f.gothic_B.crf);
    testSquarePane();
    testTextAlignment();
    testTextCache();
    testTextOutput();
    testTextBlock();
    testFontFallback();
    testJoinedJamo();
    testDamage(800, {40, 25});
    // One paint can follow several pointer events or a jump to a disjoint position.
    for (const auto language : {demo2::UiLanguage::Korean, demo2::UiLanguage::English}) {
        demo2::applyUiSettings({demo2::UiTheme::Night, language});
        testDamage(800, {12, -27});
        testDamage(800, {-21, -35}, {-3, -4});
        testDamage(2000, {650, -31});
    }
    testDamage(2000, {650, 0});
    assert(demo2::finiRes());
    ExWindow win;
    win.init("demo", 640, 480);
    auto* const display = ExApp::x11.display;
    const auto handle = XCreateSimpleWindow(display, DefaultRootWindow(display), 0, 0, 640, 480, 0, 0, 0);
    win.setHwnd(handle);
    ExApp::mainWnd = &win;
    const auto capacity = exMsgList.capacity();
    for (const size_t spare : {0U, 1U, 2U, 3U, 4U}) {
        exMsgList.clear();
        for (size_t i = spare; i < capacity; ++i) assert(ExPostMessage(ExMsg(handle, WM_APP)));
        // Prepend in reverse order. The space key translates to two messages.
        XEvent key{};
        key.xkey.type = KeyPress;
        key.xkey.display = display;
        key.xkey.window = handle;
        key.xkey.keycode = XKeysymToKeycode(display, XK_space);
        XPutBackEvent(display, &key);
        for (const int type : {ButtonRelease, ButtonPress}) {
            XEvent button{};
            button.xbutton.type = type;
            button.xbutton.window = handle;
            button.xbutton.display = display;
            button.xbutton.button = Button1;
            button.xbutton.time = 123;
            XPutBackEvent(display, &button);
        }
        watch.drainBufferedX11Events();
        ExMsg msg;
        for (size_t i = spare; i < capacity; ++i) {
            assert(exMsgList.getMessage(msg) && msg.message == WM_APP);
        }
        // No further socket notification, even for a partially posted key.
        watch.drainBufferedX11Events();
        assert(exMsgList.getMessage(msg) && msg.message == WM_LBUTTONDOWN && msg.time == 123);
        assert(exMsgList.getMessage(msg) && msg.message == WM_LBUTTONUP && msg.time == 123);
        assert(exMsgList.getMessage(msg) && msg.message == WM_KEYDOWN && msg.wParam == VK_SPACE);
        assert(exMsgList.getMessage(msg) && msg.message == WM_CHAR && msg.wParam == ' ');
        assert(exMsgList.empty());
    }
    ExApp::mainWnd = nullptr;
    win.setHwnd(None);
    XDestroyWindow(display, handle);
    win.destroy();
    ExApp::finiX11(&watch);
    watch.leave();
    static_cast<ExWatch&>(watch).fini();
    ExModule::fini();
    return 0;
}
