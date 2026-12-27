/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include <extk.h>
#include <etdoc.h>
#include <ethost.h>
#include <etplat.h>
#include <exwproc.h>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <random>
#include <thread>
#include <type_traits>
#include <utility>

static_assert(!std::is_copy_constructible_v<ExModalCtrl> && !std::is_move_constructible_v<ExModalCtrl>);
static_assert(std::is_trivially_copyable_v<ExModalHandle>);
static_assert(std::is_same_v<decltype(&ExWatch::isOwner), bool (ExWatch::*)() const noexcept>);
static_assert(std::is_same_v<decltype(&ExApp::runGui),
    int32 (*)(ExWatch&, int32 (*)(void*), void*, size_t)>);
static_assert(std::is_same_v<decltype(&EtHost::runGui), int (*)(std::function<int()>)>);
static_assert(std::is_same_v<decltype(std::declval<ExWatch&>().beginModal(std::declval<ExModalCtrl&>())), ExModalHandle>);
static_assert(std::is_same_v<decltype(std::declval<ExWatch&>().runModal(std::declval<ExModalCtrl&>())), ExModalResult>);
static_assert(std::is_same_v<decltype(std::declval<ExWatch&>().endModal(ExModalHandle{})), bool>);
static_assert(std::is_same_v<decltype(std::declval<ExWatch&>().cancelModal(ExModalHandle{})), bool>);
static_assert(std::is_same_v<decltype(&EtDialog::exec), bool (EtDialog::*)(ExWatch&, ExWidget*)>);
static_assert(noexcept(std::declval<const ExModalCtrl&>().status()));
static_assert(noexcept(std::declval<const ExWatch&>().modalDepth()));
static_assert(noexcept(std::declval<const ExWatch&>().modalPeak()));
static_assert(std::is_same_v<decltype(std::declval<const ExCbInfo&>().timer()), ExTimer*>);
static_assert(noexcept(std::declval<const ExCbInfo&>().timer()));
static_assert(std::is_same_v<decltype(&ExWidget::dumpImage), void (ExWidget::*)(ExCanvas*)>);
static_assert(std::is_same_v<decltype(std::declval<ExDrawFunc&>().reset()), bool>);
static_assert(noexcept(std::declval<ExDrawFunc&>().reset()));
static_assert(std::is_same_v<decltype(std::declval<const ExDrawFunc&>()(nullptr, nullptr, nullptr)), void>);
static_assert(!noexcept(std::declval<const ExDrawFunc&>()(nullptr, nullptr, nullptr)));
static_assert(!std::is_copy_constructible_v<ExCallback>);
static_assert(!std::is_copy_constructible_v<EtDoc>);
static_assert(!std::is_copy_assignable_v<EtDoc>);
static_assert(std::is_same_v<decltype(std::declval<ExWatch&>().ioAdd(
    std::declval<ExCallback&>(), std::declval<ExIoFd>())), bool>);
static_assert(std::is_same_v<decltype(std::declval<ExWatch&>().ioMod(
    std::declval<ExCallback&>(), std::declval<ExIoFd>())), bool>);
#ifdef __linux__
static_assert(std::is_trivially_copyable_v<ExWatch::Post>);
static_assert(sizeof(ExWatch::Post) == 2 * sizeof(void*));
static_assert(std::is_constructible_v<ExWatch::Post, ExCallback&, const void*>);
static_assert(!std::is_constructible_v<ExWatch::Post, ExCallback&&, const void*>);
static_assert(std::is_same_v<decltype(std::declval<ExWatch&>().post(
    std::declval<ExCallback&>())), bool>);
#endif

void testCairo();
void testConnection();
void testFocus();
void testInput();
void testUtf8();
void testHangulInput();
void testTextLayout();
void testScreen();
void testStream();
void testOverlap();
void testMemFifo();
void testRender();
void testSurface();
void testXmlListView();

namespace {
static_assert(noexcept(std::declval<const ExSize&>() + ExSize(1, 2)));
static_assert(noexcept(std::declval<const ExRegion&>().contain(ExBox(0))));
static_assert(noexcept(std::declval<const ExScreenTransform&>().matrix()));
static_assert(noexcept(std::declval<const EtSurface&>().producer()));
static_assert(!noexcept(std::declval<EtSurface&>().present()));
static_assert(!std::is_nothrow_default_constructible_v<EtComboBox>);
static_assert(!std::is_nothrow_constructible_v<EtComboPopup, EtComboBox*>);

void testPaths()
{
    static_assert(std::is_same_v<decltype(ExPath::baseName({})), std::string_view>);
    static_assert(noexcept(ExPath::fileStem({})) && noexcept(ExPath::isAbsolute({})));
    std::string exe;
    assert(ExPath::executablePath(exe));
    assert(etExeDir() == ExPath::dirName(exe));
    assert(etJoinPath(etExeDir(), etBaseName(exe)) == exe);
    assert(etIsAbsolutePath(etCurrentDir()));
    assert(etDirName("demo.xml") == "." && etBaseName("dir/").empty());
    assert(etLastSeparator("dir/file") == 3);
#ifdef WIN32
    assert(etDirName("C:\\demo.xml") == "C:\\" && !etIsAbsolutePath("C:demo.xml"));
    assert(etJoinPath("C:/", "ui/demo.xml") == "C:\\ui\\demo.xml");
#else
    assert(etDirName("/demo.xml") == "/" && etBaseName("/a\\b") == "a\\b");
    assert(etJoinPath("/", "ui/demo.xml") == "/ui/demo.xml");
#endif
}

void testConstAccess()
{
    ExWindow window;
    window.init("const access", 80, 40);
    auto* panel = EtPanel::create(&window);
    auto* first = EtRadioButton::create(panel);
    auto* second = EtRadioButton::create(panel);
    second->setId("second");
    second->setChecked(true);

    const ExWidget& root = window;
    const EtWidget& tree = *panel;
    const EtRadioButton& radio = *first;
    static_assert(std::is_same_v<decltype(root.getChildHead()), const ExWidget*>);
    static_assert(std::is_same_v<decltype(tree.findById("second")), const EtWidget*>);
    static_assert(std::is_same_v<decltype(radio.getCheckedInGroup()), const EtRadioButton*>);
    assert(!root.getBroPrev() && !root.getBroNext());
    assert(tree.getChildHead() == first && tree.getChildTail() == second);
    assert(radio.getBroNext() == second && !radio.getBroPrev());
    assert(tree.findById("second") == second && panel->findById("second") == second);
    assert(radio.getCheckedInGroup() == second && first->getCheckedInGroup() == second);
    window.destroy();
    ExApp::collect();
}

struct Watch final : ExWatch {
    Watch() : ExWatch("posting") {
        assert(evWake.init());
        exWatchDisp = this;
    }
    ~Watch() override { exWatchDisp = nullptr; }
};

void testImageQuery()
{
    namespace fs = std::filesystem;
    const auto dir = fs::temp_directory_path() / ("libextk-" + std::to_string(std::random_device{}()));
    assert(fs::create_directory(dir));
    const auto path = (dir / "sample.png").string();

    // Use an opaque two-pixel PNG so the decoded colors are independent of PNG background blending.
    uint32 pixels[] = {0xffff0000U, 0xff00ff00U};
    auto* surface = cr_image_surface_create_for_data(
        reinterpret_cast<uint8*>(pixels), CR_FORMAT_ARGB32, 2, 1, sizeof(pixels));
    assert(cr_surface_write_to_png(surface, path.c_str()) == CR_STATUS_SUCCESS);
    cr_surface_destroy(surface);

    ExImage image;
    assert(image.load(path.c_str(), true));
    assert(image.width == 2 && image.height == 1 && image.format == Ex_IMM_PNG);
    assert(image.bpp == 32 && !image.bits && !image.crs);
    assert(image.load(path.c_str()));
    assert(image.width == 2 && image.height == 1 && image.bits && image.crs);
    assert(cr_image_surface_get_data(image.crs) == image.bits);
    assert(std::memcmp(image.bits, pixels, sizeof(pixels)) == 0);
    assert(fs::remove(path) && fs::remove(dir));
}

void testMessages()
{
    Watch watch;
    ExMsg event(None, WM_MOUSEMOVE);
    event.pt.set(1, 2);
    assert(ExPostMessage(event, true));
    event.pt.set(3, 4);
    assert(ExPostMessage(event, true));
    assert(ExPostMessage(event)); // synthetic moves stay distinct
    assert(ExPostMessage(event, true));
    assert(ExPostMessage(ExMsg(None, WM_LBUTTONUP)));
    assert(ExPostMessage(event, true));
    assert(exMsgList.size() == 5);
    ExMsg result(None);
    assert(exMsgList.getMessage(&result) && result.pt == ExPoint(3, 4));
    exMsgList.clear();

    // Preserve each event's modifiers, including the original unmodified overload.
    assert(ExEmitPtrMsg(WM_LBUTTONDOWN, 42, 18, Ex_PtrModShift | Ex_PtrModCtrl));
    assert(ExEmitPtrMsg(WM_LBUTTONUP, 42, 18));
    assert(exMsgList.getMessage(&result) && result.pt == ExPoint(42, 18));
    assert(result.wParam == (Ex_PtrModShift | Ex_PtrModCtrl));
    assert(exMsgList.getMessage(&result) && result.wParam == 0U);

    ExWidget receiver;
    receiver.init(nullptr);
    const auto alive = receiver.lifetime();
    assert(ExPostMessage(event, alive));
    receiver.destroy();
    assert(!ExPostMessage(event, alive));
    assert(!exMsgList.getMessage(&result));

    for (size_t i = 0; i < exMsgList.capacity(); ++i) {
        assert(ExPostMessage(event));
    }
    assert(!ExPostMessage(event));
#if defined(__linux__) && !defined(CONF_X11)
    ExWindow refused;
    refused.init("full", 320, 200);
    assert(!refused.showWindow(0UL));
    assert(refused.getHwnd() == None && !exWndProcMap.search(reinterpret_cast<HWND>(&refused)));
    const ExSize previous = std::exchange(ExApp::smSize, ExSize(480, 800));
    assert(!refused.showFullScreen());
    ExApp::smSize = previous;
    assert(!refused.isFullScreen() && !refused.canvas && refused.area.u.sz == ExSize(320, 200));
    assert(refused.getHwnd() == None && !exWndProcMap.search(reinterpret_cast<HWND>(&refused)));
    refused.destroy();
#endif
    exMsgList.clear();

    // Wrap the ring repeatedly. A consumer must only see complete samples.
    constexpr int32 count = 5000;
    std::thread producer([] {
        for (int32 i = 1; i <= count; ++i) {
            ExMsg sample(None, WM_MOUSEMOVE, i);
            sample.pt.set(i, -i);
            sample.time = i;
            while (!ExPostMessage(sample)) {
                std::this_thread::yield();
            }
        }
    });
    for (int32 i = 1; i <= count; ++i) {
        while (!exMsgList.getMessage(&result)) {
            std::this_thread::yield();
        }
        assert(result.pt == ExPoint(i, -i) && result.time == result.wParam);
    }
    producer.join();
    assert(exMsgList.empty());

#if defined(__linux__) && !defined(CONF_X11)
    ExWindow window;
    window.init("fb0", 320, 200);
    ExApp::mainWnd = &window;
    assert(window.showWindow(0UL));
    const HWND handle = window.getHwnd();
    assert(handle != None && exWndProcMap.search(handle) == &window);
    assert(exMsgList.getMessage(&result) && result.message == WM_SIZE);
    assert(result.sz == ExSize(320, 200));
    DefWndProc(result);
    assert(window.area.u.sz == result.sz);
    int calls = 0;
    window.addFilter([](void* state, ExWindow*, ExCbInfo* info) -> uint32 {
        if (info->exmsg->message == WM_KEYDOWN) {
            ++*static_cast<int*>(state);
        }
        return Ex_Continue;
    }, &calls);
    ExMsg key(None, WM_KEYDOWN, VK_RETURN);
    DefWndProc(key);
    assert(calls == 1 && !window.exmsg);

    // An attached window must also be unregistered when the tree is destroyed.
    ExWindow popup;
    popup.init("popup", 160, 100);
    window.attachTail(&popup);
    assert(popup.showWindow(0UL));
    const HWND popupHandle = popup.getHwnd();
    assert(exWndProcMap.search(popupHandle) == &popup);
    ExWidget field;
    field.init(&popup, "field");
    assert(popup.giveFocus(&field) == &field);
    popup.setCapture(&field);
    popup.setPressed(&field);
    popup.setEntered(&field);
    window.destroy();
    assert(!ExApp::mainWnd && window.getHwnd() == None);
    assert(!exWndProcMap.search(handle));
    assert(!exWndProcMap.search(popupHandle) && popup.getHwnd() == None);
    assert(!popup.getFocused() && !popup.getCapture() && !popup.getPressed() && !popup.getEntered());
    ExApp::collect();
    assert(exMsgList.getMessage(&result) && result.message == WM_QUIT);
#endif
}

void testWindowSize()
{
#if defined(__linux__) && !defined(CONF_X11)
    Watch watch;
    for (int32 degrees : {90, 270}) {
        const ExSize logical = ExScreenTransform(800, 480, degrees).logicalSize();
        ExWindow window;
        window.init("portrait", logical.w, logical.h);
        window.canvas = new ExCanvas;
        assert(window.canvas->init(logical.w, logical.h));
        assert(window.showWindow(0UL));
        ExMsg size;
        assert(exMsgList.getMessage(&size) && size.message == WM_SIZE);
        DefWndProc(size);
        assert(window.area.u.sz == ExSize(480, 800));
        assert(window.area.w == window.canvas->gc.width && window.area.h == window.canvas->gc.height);
        window.destroy();
        ExApp::collect();
    }
#elif defined(CONF_X11) || defined(WIN32)
    ExWindow window;
    window.init("desktop", 800, 480);
    ExMsg size(None, WM_SIZE);
    size.sz.set(320, 200);
    ExCbInfo info(Ex_CbUnknown, 0U, &size);
    ProcWndEvent(&window, &info);
    assert(window.area.u.sz == ExSize(640, 360));
    window.destroy();
#endif
}

void testFullScreen()
{
#if defined(__linux__) && !defined(CONF_X11)
    Watch watch;
    const ExSize previous = ExApp::smSize;
    const auto check = [](const ExSize& screen, bool convert) {
        ExApp::smSize = screen;
        const ExSize logical = ExScreenTransform(800, 480, 90).logicalSize();
        const ExSize expected = screen.empty() ? logical : screen;
        struct Events {
            int creates = 0, sizes = 0;
            ExSize initial{0};
        } events;
        ExWindow window;
        window.init("fullscreen", logical.w, logical.h);
        window.addFilter([](void* data, ExWindow* source, ExCbInfo* info) -> uint32 {
            auto& seen = *static_cast<Events*>(data);
            if (info->exmsg->message == WM_CREATE) {
                ++seen.creates;
                seen.initial = source->area.u.sz;
            } else if (info->exmsg->message == WM_SIZE) {
                ++seen.sizes;
            }
            return Ex_Continue;
        }, &events);
        if (convert) {
            window.canvas = new ExCanvas;
            assert(window.canvas->init(&window));
            assert(window.showWindow(0UL)); // Leave the original WM_SIZE pending.
        }
        assert(!window.isFullScreen());
        const HWND original = window.getHwnd();
        assert(window.showFullScreen() && window.isFullScreen());
        const HWND handle = window.getHwnd();
        assert((!convert || original == handle) && exWndProcMap.search(handle) == &window);
        assert(events.initial == (convert ? logical : expected));
        assert(window.showFullScreen(0UL));
        ExMsg message;
        assert(exMsgList.getMessage(&message) && message.hwnd == handle);
        if (convert) {
            assert(message.message == WM_NULL); // The old client size was filtered.
        } else {
            assert(message.message == WM_SIZE && message.sz == expected);
        }
        DefWndProc(message);
        assert(window.showFullScreen() && window.getHwnd() == handle);
        assert(events.creates == 1 && events.sizes == 1 && exMsgList.empty());
        assert(window.area.u.sz == expected && window.canvas);
        assert(expected.equal(window.canvas->gc.width, window.canvas->gc.height));
        window.destroy();
        assert(!window.isFullScreen() && !exWndProcMap.search(handle));
        ExApp::collect();
    };
    check(ExSize(0), false);
    check(ExSize(320, 200), false);
    check(ExSize(320, 200), true);
    ExApp::smSize = previous;

    ExWindow cancelled;
    cancelled.init("cancelled", 320, 200);
    cancelled.addFilter([](void*, ExWindow* window, ExCbInfo* info) -> uint32 {
        if (info->exmsg->message == WM_CREATE) {
            window->destroy();
        }
        return Ex_Continue;
    }, nullptr);
    assert(!cancelled.showFullScreen() && cancelled.getFlags(Ex_Destroyed));
    assert(!cancelled.isFullScreen() && cancelled.getHwnd() == None);
    assert(!exWndProcMap.search(reinterpret_cast<HWND>(&cancelled)) && exMsgList.empty());
    ExApp::collect();
#endif
}

void testButtonRepeat()
{
    Watch watch;
    ExWindow window;
    window.init("repeat", 320, 200);
    EtButton button;
    button.init(&window, "repeat", "Hold");
    window.setPressed(&button);
    window.setEntered(&button);
    window.repeatMsg = ExMsg(None, WM_LBUTTONDOWN);
    window.repeatMsg.pt.set(30, 40);
    ExApp::butRepeatCnt() = 0;
    int calls = 0;
    button.addListener([](void* state, ExWidget*, ExCbInfo* info) -> uint32 {
        const int count = ++*static_cast<int*>(state);
        assert(info->type == Ex_CbButRepeat && info->subtype == static_cast<uint32>(count));
        assert(info->exmsg && info->exmsg->pt == ExPoint(30, 40));
        info->exmsg->pt.set(0, 0); // each repeat owns a separate copy
        return Ex_Continue;
    }, &calls, Ex_CbActivate);
    ExCbInfo tick(Ex_CbTimer);
    window.onRepeatBut(nullptr, &tick);
    window.onRepeatBut(nullptr, &tick);
    window.setPressed(nullptr);
    window.onRepeatBut(nullptr, &tick);
    assert(calls == 2 && !tick.exmsg && tick.type == Ex_CbTimer);
    window.destroy();

    // A cancelled release may carry a coordinate still inside the button.
    ExWindow surface;
    surface.init("cancel", 320, 200);
    surface.canvas = new ExCanvas;
    EtButton hit;
    hit.init(&surface, "control", "Test");
    ExRect area(0, 0, 100, 60);
    hit.layout(area);
    hit.drawFunc = ExDrawFunc(); // only hit testing is needed on this canvas
    surface.render();
    int clicks = 0;
    hit.addListener([](void* state, ExWidget*, ExCbInfo* info) -> uint32 {
        if (info->type == Ex_CbActivate) {
            ++*static_cast<int*>(state);
        }
        return Ex_Continue;
    }, &clicks, Ex_CbActivate);
    ExMsg up(None, WM_LBUTTONUP);
    up.pt.set(25, 25);
    ExCbInfo release(Ex_CbUnknown, 0U, &up);
    surface.setPressed(&hit);
    up.flag = Ex_PtrCancelled;
    ProcWndEvent(&surface, &release);
    assert(!clicks && !surface.getPressed());
    surface.setPressed(&hit);
    up.flag = 0;
    ProcWndEvent(&surface, &release);
    assert(clicks == 1 && !surface.getPressed());

    ExMsg down(None, WM_LBUTTONDOWN);
    down.pt = up.pt;
    ExCbInfo press(Ex_CbUnknown, 0U, &down);
    ProcWndEvent(&surface, &press);
    assert(surface.getPressed() == &hit && ExApp::but_timer.isActive());
    surface.setCapture(&hit);
    ExApp::butRepeatCnt() = 2;
    hit.setVisible(false);
    assert(!surface.getEntered() && !surface.getPressed() && !surface.getCapture());
    assert(!ExApp::but_timer.isActive() && !ExApp::butRepeatCnt());
    assert(!hit.getFlags(Ex_PtrEntered | Ex_ButPressed));

    // A pointer-enter callback can remove the target before the press is dispatched.
    hit.setVisible(true);
    surface.render();
    hit.addListener([](void*, ExWidget* widget, ExCbInfo* info) -> uint32 {
        assert(info->type == Ex_CbPtrEnter);
        widget->detachParent();
        return Ex_Continue;
    }, nullptr, Ex_CbActivate);
    ProcWndEvent(&surface, &press);
    assert(!hit.getParent() && !surface.getEntered() && !surface.getPressed());
    assert(!ExApp::but_timer.isActive());
    hit.destroy();
    assert(!ExApp::button_widget[0] && !ExApp::button_widget[1]);
    surface.destroy();
    assert(!ExApp::button_window[0] && !ExApp::button_window[1]);
}

void testLayouts()
{
    ExWindow window;
    window.init("layout", 320, 200);
    ExWidget a, b, c;
    a.init(&window);
    b.init(&window);
    c.init(&window);
    EtHBoxLayout row;
    row.setMargin(1);
    row.setSpacing(2);
    row.addWidget(&a, 0, 10);
    row.addWidget(&b, 1);
    row.addWidget(&c, 2);
    row.apply({0, 0, 106, 42});
    assert(a.area.w == 10 && b.area.w == 30 && c.area.w == 60 && c.area.right() == 105);
    row.apply({0, 0, 9, 42});
    assert(a.area.w == 3 && b.area.w == 0 && c.area.w == 0);
    EtVBoxLayout column;
    column.addWidget(&a);
    column.addWidget(&b);
    column.apply({10, 30, 20, 51});
    assert(a.area.h == 25 && b.area.y == 55 && b.area.bottom() == 81);
    EtGridLayout grid(2);
    grid.setSpacing(2);
    grid.setRowSpacing(3);
    grid.addWidget(&a);
    grid.addWidget(&b);
    grid.addWidget(&c);
    grid.apply({10, 20, 51, 50});
    assert(a.area.right() + 2 == b.area.x && b.area.right() == 61);
    assert(a.area.bottom() + 3 == c.area.y && c.area.bottom() == 70);
    EtStackLayout stack;
    stack.addWidget(&a);
    stack.addWidget(&b);
    stack.apply({1, 2, 20, 30});
    assert(a.area == b.area && stack.setCurrentIndex(1));
    assert(!a.isFlagVisible() && b.isFlagVisible() && !stack.setCurrentIndex(2));
    window.destroy();
}

struct Model : EtListModel {
    int32 count = 10000;
    int32 rowCount() const override { return count; }
    const char* text(int32 row) const override { return row == 9999 ? "last" : "item"; }
};

// Reflected controls are available through <extk.h> without the builder or an XML document.
void testWidgets()
{
    ExWindow window;
    window.init("widgets", 320, 200);
    auto* panel = EtPanel::create(&window);
    auto* button = EtXmlButton::create(panel);
    auto* slider = EtSlider::create(panel);
    auto* spin = EtSpinBox::create(panel);
    auto* tabs = EtTabBar::create(panel);
    tabs->setItems("A|B|C");
    tabs->setGeometry(0, 0, 150, 20);
    auto* check = EtCheckBox::create(panel);
    ExFocusScope scope(window);
    ExMsg message(None, WM_KEYDOWN, VK_RETURN);
    int clicks = 0;
    button->on(EtEvent::Click, [&](EtWidget&, int32) { ++clicks; });
    assert(scope.move(1) == button && scope.activate(message) && clicks == 1);
    button->setEnabled(false);
    assert(!scope.activate(message) && !button->getEnabled() && scope.move(1) == slider);
    window.setCapture(slider);
    window.setPressed(slider);
    slider->setFlags(Ex_ButPressed);
    panel->setEnabled(false);
    assert(!window.getCapture() && !window.getPressed() && !slider->getFlags(Ex_ButPressed));
    assert(!scope.move(1));
    panel->setEnabled(true);
    message.wParam = VK_RIGHT;
    assert(scope.move(1) == slider && scope.dispatchKey(message) && slider->getValue() == 1);
    spin->setStep(3);
    assert(scope.move(1) == spin && scope.dispatchKey(message) && spin->getValue() == 3);
    assert(scope.move(1) == tabs && scope.dispatchKey(message) && tabs->getSelected() == 1);
    message.wParam = VK_RETURN;
    assert(scope.activate(message) && tabs->getSelected() == 1);
    check->on(EtEvent::Change, [](EtWidget& self, int32) { self.destroy(); });
    check->on(EtEvent::Click, [&](EtWidget&, int32) { ++clicks; });
    assert(scope.move(1) == check && scope.activate(message) && clicks == 1);
    window.destroy();
    ExApp::collect();
}

void testControls()
{
    ExWindow window;
    window.init("controls", 320, 200);
    EtButton first, second;
    first.init(&window, "left", "Left");
    second.init(&window, "right", "Right");
    assert(std::strcmp(first.getTypeName(), "EtButton") == 0 && ExIsBase<ExWidget>(&first));
    window.giveFocus(&first);
    int steps = 0;
    first.addListener([](void* data, ExWidget*, ExCbInfo*) -> uint32 {
        ++*static_cast<int*>(data);
        return Ex_Continue;
    }, &steps, Ex_CbKeyPress);
    window.addListener([](void* data, ExWidget*, ExCbInfo*) -> uint32 {
        ++*static_cast<int*>(data);
        return Ex_Break;
    }, &steps, Ex_CbKeyPress);
    ExMsg key(None, WM_KEYDOWN, VK_RETURN);
    assert(ExFocusScope(window).dispatchKey(key) && steps == 2);
    EtButtonGroup group;
    assert(group.addButton(&first, 0) && group.addButton(&second, 1));
    assert(!group.addButton(&first, 2) && !group.addButton(&second, 0));
    int changes = 0;
    group.changed = [&](int32, bool) { ++changes; };
    assert(group.setCheckedId(0));
    first.invokeListener(Ex_CbActivate);
    assert(changes == 1 && group.checkedId() == 0);
    second.invokeListener(Ex_CbActivate);
    assert(changes == 2 && group.checkedId() == 1 && !group.isChecked(0));
    group.setExclusive(false);
    first.invokeListener(Ex_CbActivate);
    assert(group.isChecked(0) && group.isChecked(1));
    first.destroy();
    assert(group.checkedId() == 1 && !group.setCheckedId(0));

    Model data;
    EtListView list;
    list.init(&window);
    assert(std::strcmp(list.getTypeName(), "EtListView") == 0);
    assert(std::strcmp(list.getName(), list.getTypeName()) == 0);
    list.setModel(&data);
    int children = 0;
    for (auto* w = list.getChildHead(); w; w = w->getBroNext()) {
        ++children;
    }
    assert(children == 10); // seven rows, one track and two buttons
    list.onKeyDown(VK_END);
    assert(list.getSelect() == 9999 && list.getOffset() == 9993);
    assert(std::string(list.getItemText(9999)) == "last");
    data.count = 4;
    list.refresh();
    assert(list.getSelect() == 3 && !list.getOffset() && !list.getItemText(4));
    data.count = 0;
    list.refresh();
    assert(list.getSelect() == -1 && !list.getCount());
    const char* items[] = {"One", "Two"};
    list.setItems(items, 2);
    list.moveSelect(1);
    assert(list.getSelect() == 0 && list.getItemText(0) == items[0]);
    window.destroy();
}
}

int main()
{
    testCairo();
    testImageQuery();
    testMessages();
    testWindowSize();
    testFullScreen();
    testButtonRepeat();
    testConnection();
    testFocus();
    testInput();
    testUtf8();
    testHangulInput();
    testTextLayout();
    testLayouts();
    testControls();
    testWidgets();
    testPaths();
    testConstAccess();
    testScreen();
    testMemFifo();
    testStream();
    testOverlap();
    testRender();
    testSurface();
    testXmlListView();
    std::puts("libex2 + libextk tests passed");
}
