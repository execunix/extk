/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include <exmodule.h>
#include <exglfont.h>
#include <exglmatrix.h>
#include <exglpattern.h>
#include <exgltypes.h>
#include <exglctx.h>
#include <exux2.h>
#include <exbuilder.h>
#include <exwproc.h>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <iterator>
#include <limits>
#include <random>
#include <string_view>
#include <thread>
#include <type_traits>
#include <utility>

static_assert(std::string_view(EXLIBNAME) == "libexux");
static_assert(std::is_same_v<decltype(&ExHost::init), void (*)(ExWatch*, int, char**)>);
static_assert(std::is_same_v<decltype(&exWriteTextFile),
    bool (*)(const std::string&, const std::string&, std::string&)>);
static_assert(std::is_same_v<ExglCtx::Context, ExglCtx>);
static_assert(std::is_same_v<ExglCtx::Point, ExglPoint>);
static_assert(std::is_same_v<ExglCtx::Size, ExglSize>);
static_assert(std::is_same_v<ExglCtx::Rect, ExglRect>);
static_assert(std::is_same_v<ExglCtx::Box, ExglBox>);
static_assert(std::is_same_v<ExglCtx::Text, ExglText>);
static_assert(ExglText::Left == 1U && ExglText::Center == 0U && ExglText::Right == 2U);
static_assert(ExglText::Top == 4U && ExglText::VCenter == 0U && ExglText::Bottom == 8U);
static_assert(std::is_same_v<ExglCtx::Color, ExglColor>);
static_assert(noexcept(FD8V(0)) && noexcept(FD8V(0U)));
static_assert(std::is_same_v<decltype(&ExglRect::p2), ExglPoint (ExglRect::*)() const noexcept>);
static_assert(std::is_same_v<decltype(&ExglBox::width), float64 (ExglBox::*)() const noexcept>);
static_assert(std::is_same_v<decltype(&ExglBox::height), float64 (ExglBox::*)() const noexcept>);
static_assert(std::is_same_v<ExglCtx::Surface, ExImage>);
static_assert(std::is_same_v<ExglCtx::Matrix, ExglMatrix>);
static_assert(std::is_trivially_copyable_v<ExglMatrix>);
static_assert(ExglMatrix{}.isIdentity());
static_assert(ExglMatrix::translation(2., 3.).isTranslation());
static_assert(!ExglMatrix::scaling(1., 2.).isTranslation());
static_assert(std::is_same_v<decltype(&ExglMatrix::tryInvert), bool (ExglMatrix::*)() noexcept>);
static_assert(std::is_same_v<decltype(&ExglMatrix::then),
    ExglMatrix (ExglMatrix::*)(const ExglMatrix&) const noexcept>);
static_assert(std::is_same_v<decltype(&ExglCtx::getMatrix),
    const ExglMatrix& (ExglCtx::*)() const noexcept>);
static_assert(std::is_same_v<decltype(&ExglCtx::setMatrix), void (ExglCtx::*)(const ExglMatrix&) noexcept>);
static_assert(std::is_same_v<decltype(&ExglCtx::transform), void (ExglCtx::*)(const ExglMatrix&) noexcept>);
static_assert(std::is_same_v<decltype(&ExglCtx::identityMatrix), void (ExglCtx::*)() noexcept>);
static_assert(std::is_same_v<decltype(&ExglCtx::translate), void (ExglCtx::*)(double, double) noexcept>);
static_assert(std::is_same_v<decltype(&ExglCtx::scale), void (ExglCtx::*)(double, double) noexcept>);
static_assert(std::is_same_v<decltype(&ExglCtx::rotate), void (ExglCtx::*)(double) noexcept>);
static_assert(std::is_same_v<decltype(&ExglCtx::userToDevice),
    void (ExglCtx::*)(double&, double&) const noexcept>);
static_assert(std::is_same_v<decltype(&ExglCtx::deviceToUser),
    void (ExglCtx::*)(double&, double&) const noexcept>);
static_assert(std::is_same_v<ExglCtx::Pattern, ExglPattern>);
static_assert(std::is_same_v<decltype(ExglState::gradient), ExglPattern>);
static_assert(std::is_trivially_copyable_v<ExglPattern>);
static_assert(std::is_nothrow_copy_constructible_v<ExglPattern>);
static_assert(std::is_nothrow_copy_assignable_v<ExglPattern>);
static_assert(std::is_same_v<decltype(&ExglPattern::count), int (ExglPattern::*)() const noexcept>);
static_assert(std::is_same_v<decltype(&ExglPattern::stop),
    const ExglPattern::Stop& (ExglPattern::*)(int) const noexcept>);
static_assert(std::is_trivially_destructible_v<ExglPattern>);
static_assert(std::is_nothrow_constructible_v<ExglPattern, double, double, double, double>);
static_assert(std::is_same_v<decltype(&ExglPattern::addColorStop),
    void (ExglPattern::*)(double, double, double, double, double) noexcept>);
static_assert(std::is_same_v<decltype(&ExglCtx::setSource), void (ExglCtx::*)(const ExglPattern&) noexcept>);
static_assert(std::is_same_v<decltype(&ExImage::fill), bool (ExImage::*)(uint32) noexcept>);
static_assert(std::is_same_v<decltype(exglBitmapFill(std::declval<ExImage&>(), ExBox(0), 0U)), bool>);
static_assert(std::is_same_v<decltype(exglBitmapFill(std::declval<ExImage&>(), ExBox(0), 0U, 0U)), bool>);
static_assert(noexcept(exglBitmapFill(std::declval<ExImage&>(), ExBox(0), 0U, ExglFillMode::Rgb)));
static_assert(noexcept(exglBitmapFill(std::declval<ExImage&>(), ExBox(0), 0U, 0U, ExglFillMode::Alpha)));
static_assert(std::is_same_v<decltype(&exglBitmapDrawBox), void (*)(ExImage&, const ExBox&, uint32) noexcept>);
static_assert(std::is_same_v<decltype(&exglBitmapBlit),
    void (*)(ExImage&, const ExRect&, const ExImage&, const ExPoint&, ExglBlitMode) noexcept>);
static_assert(std::is_same_v<decltype(&ExImage::markReadOnly), void (ExImage::*)() noexcept>);
static_assert(std::is_same_v<decltype(&ExglCtx::drawImage),
    void (ExglCtx::*)(const ExImage&, double, double, double, double) noexcept>);
static_assert(std::is_same_v<decltype(&ExglCtx::drawText),
    void (ExglCtx::*)(const char*, double, double)>);
static_assert(std::is_same_v<decltype(&ExglCtx::blitGlyph),
    void (ExglCtx::*)(const ExglGlyph&, double, double)>);
static_assert(!std::is_constructible_v<ExglSurface>);
static_assert(std::is_enum_v<ExglOperator> && !std::is_convertible_v<ExglOperator, int>);
static_assert(std::is_enum_v<ExglFillRule> && !std::is_convertible_v<ExglFillRule, int>);
static_assert(std::is_enum_v<ExglLineCap> && !std::is_convertible_v<ExglLineCap, int>);
static_assert(std::is_enum_v<ExglLineJoin> && !std::is_convertible_v<ExglLineJoin, int>);
static_assert(std::is_enum_v<ExglAntialias> && !std::is_convertible_v<ExglAntialias, int>);
static_assert(std::is_enum_v<ExglFormat> && !std::is_convertible_v<ExglFormat, int>);
static_assert(std::is_same_v<decltype(&ExglSurface::create), ExImage* (*)(ExglFormat, int, int)>);
static_assert(std::is_same_v<decltype(&ExglSurface::createForData),
    ExImage* (*)(uint8*, ExglFormat, int, int, int)>);
static_assert(std::is_same_v<decltype(&ExglSurface::strideForWidth), int (*)(ExglFormat, int) noexcept>);
static_assert(std::is_same_v<decltype(&ExglSurface::status), ExglStatus (*)(const ExImage*) noexcept>);
static_assert(std::is_same_v<decltype(&ExglSurface::retain), ExImage* (*)(ExImage*) noexcept>);
static_assert(std::is_same_v<decltype(&ExglSurface::release), void (*)(ExImage*) noexcept>);
static_assert(std::is_same_v<decltype(&ExglSurface::markDirty), void (*)(ExImage*) noexcept>);
static_assert(std::is_same_v<decltype(&ExImage::applyOpacity), bool (ExImage::*)(uint8) noexcept>);
static_assert(std::is_same_v<decltype(&ExImage::savePng), bool (ExImage::*)(const char*) const>);
static_assert(std::is_same_v<decltype(std::declval<ExglCtx&>().gc()), ExglCtx*>);
static_assert(std::is_same_v<decltype(&ExglCtx::textMetrics), ExglTextMetrics (ExglCtx::*)(const char*) const noexcept>);
static_assert(std::is_aggregate_v<ExglFontExtents> && std::is_aggregate_v<ExglTextExtents>);
static_assert(std::is_same_v<decltype(&ExglCtx::fontExtents), ExglFontExtents (ExglCtx::*)() const noexcept>);
static_assert(std::is_same_v<decltype(&ExglCtx::textExtents), ExglTextExtents (ExglCtx::*)(const char*) const noexcept>);
static_assert(std::is_same_v<decltype(ExglFontFace::metrics),
    void (*)(ExglFontFace*, double, ExglFontExtents*) noexcept>);
static_assert(std::is_same_v<decltype(&exglFontExtents),
    void (*)(ExglFontFace*, double, ExglFontExtents*) noexcept>);
static_assert(std::is_same_v<decltype(&exglTextExtents),
    void (*)(ExglFontFace*, double, const char*, ExglTextExtents*) noexcept>);
static_assert(noexcept(ExglTextMetrics::from(ExglFontExtents{}, ExglTextExtents{})));
static_assert(noexcept(ExglText::align(ExglTextMetrics{}, std::declval<const ExglRect&>())));
static_assert(std::is_same_v<decltype(ExglText::align(ExglTextMetrics{}, std::declval<const ExglRect&>())), ExglPoint>);
static_assert(noexcept(ExglText::align(std::declval<const ExglCtx&>().textMetrics(""), ExglRect{})));
static_assert(std::is_same_v<decltype(&ExTextLayout::shape),
    bool (ExTextLayout::*)(ExglCtx*, std::string_view, float64, float64)>);
static_assert(std::is_same_v<decltype(&ExTextLayout::width), float64 (ExTextLayout::*)() const noexcept>);
static_assert(std::is_same_v<decltype(&ExTextLayout::xAt), float64 (ExTextLayout::*)(size_t) const noexcept>);
static_assert(std::is_same_v<decltype(&ExTextLayout::byteAt), size_t (ExTextLayout::*)(float64) const noexcept>);
static_assert(std::is_same_v<decltype(&ExTextLayout::align),
    ExglPoint (ExTextLayout::*)(ExglCtx*, const ExglRect&, uint32) const>);
static_assert(std::is_same_v<decltype(&ExTextLayout::draw), void (ExTextLayout::*)(ExglCtx*, float64, float64) const>);
static_assert(noexcept(std::declval<const ExTextLayout&>().xAfter(0)));
static_assert(std::is_same_v<decltype(&ExglText::align),
    ExglPoint (*)(const ExglTextMetrics&, const ExglRect&, uint32) noexcept>);
static_assert(std::is_same_v<decltype(exDrawText(std::declval<ExglCtx&>(), "", ExglColor{}, ExglPoint{})), void>);
static_assert(std::is_same_v<decltype(exDrawText(std::declval<ExglCtx&>(), "", ExglColor{}, ExglRect{})), void>);
struct TextPainterProbe : ExBasic { using ExBasic::drawText; };
static_assert(std::is_same_v<decltype(&TextPainterProbe::drawText), void (ExBasic::*)(
    ExglCtx&, std::string_view, const ExglCtx::Rect&, ExHAlign, ExVAlign, uint32, float64) const>);
static_assert(std::is_same_v<decltype(&ExTextLayout::Block::draw), void (ExTextLayout::Block::*)(
    ExglCtx*, double, double, const std::vector<ExTextLayout::Block::Style>&) const>);
static_assert(noexcept(std::declval<const ExTextLayout::Block&>().hitTest(0., 0.)));
static_assert(noexcept(std::declval<const ExTextLayout::Block&>().caretRect({})));
static_assert(std::is_same_v<decltype(std::declval<const ExTextLayout::Block&>().line(0)),
    const ExTextLayout::Block::Line&>);
static_assert(noexcept(std::declval<const ExLabel&>().getWrap()));
static_assert(noexcept(std::declval<const ExTextField&>().isMultiline()));
static_assert(std::is_same_v<decltype(&ExglCtx::create), ExglCtx* (*)(ExImage*) noexcept>);
static_assert(std::is_same_v<decltype(&ExglCtx::destroy), void (*)(ExglCtx*) noexcept>);
static_assert(std::is_same_v<decltype(std::declval<ExglCtx&>().getTarget()), ExImage*>);
static_assert(std::is_same_v<decltype(std::declval<const ExglCtx&>().getTarget()), const ExImage*>);
static_assert(std::is_same_v<decltype(&ExglCtx::save), void (ExglCtx::*)() noexcept>);
static_assert(std::is_same_v<decltype(&ExglCtx::restore), void (ExglCtx::*)() noexcept>);
static_assert(std::is_same_v<decltype(&ExglCtx::hasCurrentPoint), bool (ExglCtx::*)() const noexcept>);
static_assert(std::is_same_v<decltype(&ExglCtx::getCurrentPoint),
    void (ExglCtx::*)(double&, double&) const noexcept>);
static_assert(std::is_same_v<decltype(&ExglCtx::arcNegative),
    void (ExglCtx::*)(double, double, double, double, double) noexcept>);
static_assert(std::is_same_v<decltype(&ExglCtx::clipExtents),
    void (ExglCtx::*)(double&, double&, double&, double&) const noexcept>);
static_assert(std::is_same_v<decltype(&ExglCtx::status), ExglStatus (ExglCtx::*)() const noexcept>);
static_assert(std::is_same_v<decltype(&ExglCtx::statusOf), ExglStatus (*)(const ExglCtx*) noexcept>);
static_assert(std::is_same_v<decltype(&exglStatusToString), const char* (*)(ExglStatus) noexcept>);
static_assert(!std::is_copy_constructible_v<ExModalCtrl> && !std::is_move_constructible_v<ExModalCtrl>);
static_assert(std::is_trivially_copyable_v<ExModalHandle>);
static_assert(std::is_same_v<decltype(&ExWatch::isOwner), bool (ExWatch::*)() const noexcept>);
static_assert(std::is_same_v<decltype(&ExApp::runGui),
    int32 (*)(ExWatch&, int32 (*)(void*), void*, size_t)>);
static_assert(std::is_same_v<decltype(&ExHost::runGui), int (*)(std::function<int()>)>);
static_assert(std::is_same_v<decltype(std::declval<ExWatch&>().beginModal(std::declval<ExModalCtrl&>())), ExModalHandle>);
static_assert(std::is_same_v<decltype(std::declval<ExWatch&>().runModal(std::declval<ExModalCtrl&>())), ExModalResult>);
static_assert(std::is_same_v<decltype(std::declval<ExWatch&>().endModal(ExModalHandle{})), bool>);
static_assert(std::is_same_v<decltype(std::declval<ExWatch&>().cancelModal(ExModalHandle{})), bool>);
static_assert(std::is_same_v<decltype(&ExDialog::exec), bool (ExDialog::*)(ExWatch&, ExWidget*)>);
static_assert(noexcept(std::declval<const ExModalCtrl&>().status()));
static_assert(noexcept(std::declval<const ExWatch&>().modalDepth()));
static_assert(noexcept(std::declval<const ExWatch&>().modalPeak()));
static_assert(std::is_same_v<decltype(std::declval<const ExCbInfo&>().timer()), ExTimer*>);
static_assert(noexcept(std::declval<const ExCbInfo&>().timer()));
static_assert(std::is_same_v<decltype(&ExWidget::dumpImage), void (ExWidget::*)(ExCanvas*)>);
static_assert(std::is_same_v<decltype(&ExWgtRes::setName), bool (ExWgtRes::*)(const char*)>);
static_assert(std::is_same_v<decltype(std::declval<ExDrawFunc&>().reset()), bool>);
static_assert(noexcept(std::declval<ExDrawFunc&>().reset()));
static_assert(std::is_same_v<decltype(std::declval<const ExDrawFunc&>()(nullptr, nullptr, nullptr)), void>);
static_assert(!noexcept(std::declval<const ExDrawFunc&>()(nullptr, nullptr, nullptr)));
static_assert(!std::is_copy_constructible_v<ExCallback>);
static_assert(!std::is_copy_constructible_v<ExDoc>);
static_assert(!std::is_copy_assignable_v<ExDoc>);
static_assert(std::is_same_v<decltype(&ExBasic::setId), bool (ExBasic::*)(const std::string&)>);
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

void testConnection();
void testFocus();
void testInput();
void testUtf8();
void testHangulInput();
void testTextLayout();
void testTextDocument();
void testTextEditor();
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
static_assert(std::is_same_v<decltype(&ExScreenTransform::matrix), ExglMatrix (ExScreenTransform::*)() const noexcept>);
static_assert(noexcept(std::declval<const ExSurface&>().producer()));
static_assert(!noexcept(std::declval<ExSurface&>().present()));
static_assert(std::is_same_v<decltype(&ExListView::init), uint32 (ExListView::*)(ExWidget*, const char*, int32)>);
static_assert(std::is_same_v<decltype(&ExDialog::initDialog), uint32 (ExDialog::*)(ExWidget*, const char*)>);
static_assert(std::is_same_v<decltype(ExCanvas::fbo), ExImage>);
static_assert(std::is_same_v<decltype(std::declval<ExCanvas&>().gc()), ExglCtx&>);
static_assert(noexcept(std::declval<ExCanvas&>().gc()));
static_assert(std::is_same_v<decltype(&ExCanvas::isReady), bool (ExCanvas::*)() const noexcept>);
static_assert(std::is_same_v<decltype(&ExCanvas::covers), bool (ExCanvas::*)(const ExBox&) const noexcept>);
static_assert(noexcept(std::declval<const ExCanvas&>().frameFailed()));
static_assert(!std::is_nothrow_default_constructible_v<ExComboBox>);
static_assert(!std::is_nothrow_constructible_v<ExComboPopup, ExComboBox*>);

void testExglColor()
{
    ExglColor color;
    color.setv(255, 0, 64, 128);
    assert(color.r == 1. && color.g == 0. && color.b == FD8V(64) && color.a == FD8V(128));

    const uint32 argb = ExARGB(32, 17, 255, 0);
    color.setv(argb);
    assert(color.r == FD8V(17U) && color.g == 1. && color.b == 0. && color.a == 1.);
    color.setv(ExRValue(argb), ExGValue(argb), ExBValue(argb), ExAValue(argb));
    assert(color.a == FD8V(32U));
}

void testExglGeometry()
{
    const ExRect area(-3, 4, 11, 8);
    ExglCtx::Rect rect = area;
    const ExglPoint end = rect.p2();
    assert(end.x == 8. && end.y == 12.);
    rect.set(1.25, -2.5, 4.5, 3.25);
    assert(rect.p2().x == 5.75 && rect.p2().y == .75);

    const ExBox bounds(area);
    ExglBox box = bounds;
    assert(box.width() == area.w && box.height() == area.h);
    box.set(-1.5, 2.25, 3.25, 8.5);
    assert(box.width() == 4.75 && box.height() == 6.25);
    rect.set(area);
    box.set(bounds);
    assert(rect.x == box.l && rect.y == box.t && rect.w == box.width() && rect.h == box.height());
}

void testPaths()
{
    static_assert(std::is_final_v<ExPath> && !std::is_default_constructible_v<ExPath>);
    static_assert(std::is_final_v<ExModule> && !std::is_default_constructible_v<ExModule>);
    static_assert(!std::is_aggregate_v<ExPath> && !std::is_aggregate_v<ExModule>);
    static_assert(std::is_same_v<decltype(&ExPath::currentDirectory), bool (*)(std::string&)>);
    static_assert(std::is_same_v<decltype(&ExPath::absolute), std::string (*)(const std::string&)>);
    static_assert(std::is_same_v<decltype(ExModule::max_path), const size_t>);
    static_assert(ExModule::max_path == 512);
    static_assert(std::is_same_v<decltype(&ExModule::init), bool (*)(ExWatch*, std::string_view)>);
    static_assert(std::is_same_v<decltype(&ExModule::fini), void (*)()>);
    static_assert(std::is_same_v<decltype(&ExModule::getFullPath), std::string_view (*)()>);
    static_assert(std::is_same_v<decltype(&ExModule::getPath), std::string_view (*)()>);
    static_assert(std::is_same_v<decltype(&ExModule::getName), std::string_view (*)()>);
    static_assert(std::is_same_v<decltype(ExPath::separator), const char>);
    static_assert(ExPath::isSeparator(ExPath::separator));
    static_assert(std::is_same_v<decltype(ExPath::join({}, {})), std::string>);
    static_assert(std::is_same_v<decltype(ExPath::join(nullptr, 0, {}, {})), bool>);
    static_assert(noexcept(ExPath::join(nullptr, 0, {}, {})));
    static_assert(std::is_same_v<decltype(ExPath::baseName({})), std::string_view>);
    static_assert(noexcept(ExPath::fileStem({})) && noexcept(ExPath::isAbsolute({})));
    const auto exe = ExModule::getFullPath();
    assert(!exe.empty() && exe.size() < ExModule::max_path);
    const auto directory = ExModule::getPath();
    const auto name = ExModule::getName();
    assert(directory == ExPath::dirName(exe));
    assert(name == ExPath::baseName(exe));
    assert(ExPath::join(directory, name) == exe);
    std::string cwd;
    assert(ExPath::currentDirectory(cwd) && ExPath::isAbsolute(cwd));
    assert(ExPath::dirName("demo.xml") == "." && ExPath::baseName("dir/").empty());
    assert(ExPath::lastSeparator("dir/file") == 3);
#ifdef WIN32
    static_assert(ExPath::separator == '\\');
    static_assert(std::is_same_v<decltype(&ExPath::toWin32), bool (*)(std::string_view, std::wstring&)>);
    assert(ExPath::dirName("C:\\demo.xml") == "C:\\" && !ExPath::isAbsolute("C:demo.xml"));
    assert(ExPath::join("C:/", "ui/demo.xml") == "C:\\ui\\demo.xml");
#else
    static_assert(ExPath::separator == '/');
    assert(ExPath::dirName("/demo.xml") == "/" && ExPath::baseName("/a\\b") == "a\\b");
    assert(ExPath::join("/", "ui/demo.xml") == "/ui/demo.xml");
#endif
}

void testConstAccess()
{
    ExWindow window;
    window.init("const access", 80, 40);
    auto* panel = ExPanel::create(&window);
    auto* first = ExRadioButton::create(panel);
    auto* second = ExRadioButton::create(panel);
    second->setId("second");
    second->setChecked(true);

    const ExWidget& root = window;
    const ExBasic& tree = *panel;
    const ExRadioButton& radio = *first;
    static_assert(std::is_same_v<decltype(root.getChildHead()), const ExWidget*>);
    static_assert(std::is_same_v<decltype(tree.findById("second")), const ExBasic*>);
    static_assert(std::is_same_v<decltype(radio.getCheckedInGroup()), const ExRadioButton*>);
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
    uint64 takeWake() {
        const auto limit = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        while (!evWake.isSignaled()) {
            assert(std::chrono::steady_clock::now() < limit);
            std::this_thread::yield();
        }
        uint64 n = 0;
        assert(evWake.getEvent(&n));
        return n;
    }
};

void testResourceInheritance()
{
    struct Button : ExButton { using ExBasic::resources; };
    ExWindow window, other;
    window.init("outer", 96, 64);
    other.init("inner", 96, 64);
    const auto scope = ExRes::makeIsolated();
    auto* const screen = ExScreen::createIsolated(&window, scope);
    ExWidget bridge;
    bridge.init(screen, "native");
    Button nested, shared, separate;
    assert(nested.init(&bridge, "nested", "A") == 0U);
    assert(&nested.resources() == scope.get());

    // A nested screen can explicitly use the global registry. An independent
    // window also starts a new resource lookup even when attached to this tree.
    auto* const inner = ExScreen::createIsolated(&bridge, {});
    assert(shared.init(inner, "shared", "B") == 0U);
    assert(&shared.resources() == &ExRes::get());
    bridge.attachTail(&other);
    assert(separate.init(&other, "separate", "C") == 0U);
    assert(&separate.resources() == &ExRes::get());
    window.destroy();
    ExApp::collect();
}

void testComboPopup()
{
    Watch watch;
    ExWindow window;
    window.init("combo", 340, 250);
    window.canvas = new ExCanvas;
    assert(window.canvas->init(&window));
    auto* const dialog = ExDialog::createBackdrop(&window);
    assert(dialog);
    dialog->setArea(ExRect(0, 0, 340, 250));
    auto* const stage = ExPanel::create(dialog);
    stage->setGeometry(20, 10, 230, 180);
    auto* const screen = ExScreen::createIsolated(stage, ExRes::makeIsolated());
    screen->setGeometry(10, 20, 260, 200);
    auto* const other = ExComboBox::create(screen);
    other->setGeometry(0, 0, 25, 25);
    other->setItems("x|y");
    auto* const combo = ExComboBox::create(screen);
    combo->setGeometry(30, 20, 100, 24);
    combo->setItems("a|b|c");
    combo->setMaxVisible(2);
    combo->setSelected(0);
    assert(dialog->open(combo));
    int changes = 0;
    combo->on(ExEvent::Change, [&](ExBasic&, int32) { ++changes; });
    uint32 stamp = 1000;
    const auto pointer = [&](int32 type, int32 x, int32 y) {
        if (type == WM_LBUTTONDOWN) stamp += 500;
        ExMsg msg(None, type);
        msg.pt.set(x, y);
        msg.time = stamp;
        ExCbInfo info(Ex_CbUnknown, 0U, &msg);
        ProcWndEvent(&window, &info);
    };
    const auto click = [&](int32 x, int32 y) {
        pointer(WM_LBUTTONDOWN, x, y);
        pointer(WM_LBUTTONUP, x, y);
    };
    const auto popup = [&]() {
        auto* const top = screen->getChildTail();
        assert(top && ExIsBase<ExComboPopup>(top));
        return static_cast<ExComboPopup*>(top);
    };
    ExRegion damage;
    assert(!window.render(damage));
    click(70, 55);
    auto* layer = popup();
    assert(layer->area == ExRect(30, 48, 100, 50));
    assert(layer->getList()->area == ExRect(0, 0, 100, 50));
    assert(window.getSelectable({70, 110}) == layer->getList());
    assert(window.getSelectable({35, 37}) == layer);
    assert(!window.render(damage));
    assert(damage.contain(70, 110) && !damage.contain(35, 37));
    assert(layer->isSelectContainPoint({35, 37}));
    assert(window.getSelectable({249, 189}) == layer);
    assert(window.getSelectable({250, 189}) == dialog && window.getSelectable({249, 190}) == dialog);
    screen->setX(0); // move without a resize or a frame
    assert(window.getSelectable({22, 37}) == layer && window.getSelectable({51, 80}) == layer->getList());
    screen->setX(10);
    assert(!window.render(damage));
    click(35, 37);
    assert(!combo->isOpen() && !other->isOpen() && !changes && window.getFocused() == combo);
    assert(!window.render(damage) && !damage.contain(35, 37));

    click(70, 55);
    click(70, 110); // second row before another frame
    assert(!combo->isOpen() && changes == 1 && combo->getSelected() == 1 && window.getFocused() == combo);
    combo->setGeometry(30, 90, 100, 24);
    combo->open();
    layer = popup();
    assert(layer->getY() == 118 && !window.render(damage));
    screen->setSize(ExSize(180, 131));
    assert(layer->getY() == 118); // direct widget resizing skips anchor layout
    screen->setGeometry(10, 20, 180, 130);
    assert(layer->getY() == 36 && window.getSelectable({70, 73}) == layer->getList());
    assert(window.getSelectable({210, 32}) == dialog);
    assert(!window.render(damage));
    // A direct ExWidget resize bypasses anchor layout. Keep the newly exposed
    // strip modal before and after culling.
    screen->setSize(ExSize(220, 160));
    assert(window.getSelectable({249, 189}) == layer);
    assert(!window.render(damage));
    assert(window.getSelectable({249, 189}) == layer && layer->isSelectContainPoint({249, 189}));
    assert(window.getSelectable({250, 189}) == dialog);
    click(70, 73);
    assert(!combo->isOpen() && changes == 2 && !combo->getSelected());

    // The screen can extend beyond its enclosing dialog or preview.
    screen->setGeometry(10, 20, 260, 200);
    combo->setGeometry(200, 20, 100, 24);
    combo->open();
    layer = popup();
    assert(!window.render(damage));
    assert(window.getSelectable({249, 80}) == layer->getList());
    assert(window.getSelectable({250, 80}) == dialog);
    pointer(WM_LBUTTONDOWN, 249, 110);
    pointer(WM_LBUTTONUP, 260, 110); // inside the uncut second row, outside the stage
    assert(combo->isOpen() && changes == 2 && combo->getSelected() == 0);
    assert(!window.getCapture() && window.getFocused() == combo);
    stage->setW(200); // the list is now completely clipped
    assert(!window.render(damage));
    click(35, 37);
    assert(!combo->isOpen() && !other->isOpen() && changes == 2);
    assert(dialog->isActive() && window.getFocused() == combo);
    dialog->reject();
    window.destroy();
    ExApp::collect();
}

void testImageWidgets(const std::filesystem::path& dir)
{
    ExModel model;
    assert(ExModel::parseString(
        R"(<Screen w="96" h="128" bg="#000000">)"
        R"(<Resources><Image id="pair" file="sample.png"/></Resources>)"
        R"(<Image id="picture" w="96" h="32" src="pair" fit="stretch"/>)"
        R"(<Label id="caption" y="32" w="96" h="32" bg="#000000" fg="#ffffff" )"
        R"(text="A" align="center" src="pair" fit="stretch" wrap="true"/>)"
        R"(<Button id="action" y="96" w="96" h="32" text="XML"/>)"
        R"(</Screen>)", dir.u8string(), model));
    const auto font = ExPath::join(ExPath::dirName(__FILE__), "../../../appdemo/res/font/NanumGothic.ttf");
    model.resources.push_back({ExResDecl::Font, "test", std::filesystem::absolute(font).u8string(), true, 0});

    ExWindow window;
    window.init("image widgets", 96, 128);
    window.canvas = new ExCanvas;
    assert(window.canvas->init(&window));
    ExDoc doc;
    assert(doc.buildIsolated(model, &window));
    auto* picture = doc.get<ExLabel>("picture");
    auto* caption = doc.get<ExLabel>("caption");
    assert(picture && picture->uiClass() == ExRegistry::find("Image"));
    assert(caption && caption->uiClass() == ExRegistry::find("Label"));
    assert(doc.get<ExBasic>("picture") == picture && doc.get<ExBasic>("caption") == caption);
    assert(!picture->uiClass()->findProp("text") && caption->uiClass()->findProp("text"));
    assert(caption->getWrap() && !picture->getWrap() && !picture->uiClass()->findProp("wrap"));
    assert(ExTextField::klass.findProp("multiline"));
    assert(picture->getSrc() == "pair" && picture->getFit() == ExFitStretch);
    assert(caption->getSrc() == "pair" && caption->getFit() == ExFitStretch);
    assert(doc.get<ExXmlButton>("action") && !doc.get<ExButton>("action"));

    ExButton button;
    assert(button.init(doc.screen(), "native", "A", 37) == 0U);
    assert(button.id == 37 && button.getId() == "native" && button.getText() == "A");
    button.setGeometry(0, 64, 96, 32);
    button.setSrc("pair");
    button.setFit(ExFitStretch);

    const auto pixel = [&](int x, int y) {
        uint32 color = 0;
        assert(window.canvas->fbo.getPixel(x, y, color));
        return color;
    };
    const auto hasText = [&](int top) {
        // Only the white glyph adds a bright blue component over red and green.
        for (int y = top + 4; y < top + 28; ++y)
            for (int x = 36; x < 60; ++x)
                if ((pixel(x, y) & 255U) > 160U) return true;
        return false;
    };
    window.render();
    for (const int top : {0, 32, 64}) {
        assert(pixel(4, top + 16) == 0xffff0000U && pixel(91, top + 16) == 0xff00ff00U);
        assert(hasText(top) == (top != 0));
    }

    std::string err;
    assert(caption->setProp("fit", "contain", err));
    window.render();
    assert(pixel(4, 48) == 0xff000000U && pixel(20, 48) == 0xffff0000U);

    picture->setSrc("");
    caption->setSrc("");
    button.setSrc("");
    window.render();
    // The empty image keeps its placeholder. Text controls have no placeholder border.
    assert(pixel(0, 16) == ExTheme::get().border);
    assert(pixel(0, 48) == 0xff000000U && pixel(20, 48) == 0xff000000U && hasText(32));
    assert(pixel(0, 80) == pixel(20, 80) && pixel(20, 80) != 0xffff0000U && hasText(64));
    doc.unload();
    window.destroy();
    ExApp::collect();
}

static void testExglMatrix()
{
    const auto move = ExglMatrix::translation(10., -4.);
    const auto zoom = ExglMatrix::scaling(2., 4.);
    auto m = move.then(zoom);
    double x = 1., y = 3.;
    m.transformPoint(x, y);
    assert(x == 22. && y == -4.);
    assert(m.tryInvert());
    m.transformPoint(x, y);
    assert(x == 1. && y == 3.);
    move.transformDistance(x, y);
    assert(x == 1. && y == 3.);

    m = {};
    m.translate(10., -4.);
    m.scale(2., 4.);
    m.transformPoint(x, y);
    assert(x == 12. && y == 8.);
    m = ExglMatrix::scaling(0., 1.);
    assert(!m.tryInvert() && m.xx() == 0. && m.yy() == 1.);
    auto invalid = ExglMatrix::translation(std::numeric_limits<double>::infinity(), 0.);
    assert(!invalid.tryInvert());

    ExglCtx gc;
    gc.ox = 2;
    gc.oy = 5;
    gc.setMatrix(move);
    gc.transform(zoom);
    x = 1.;
    y = 3.;
    gc.userToDevice(x, y);
    assert(x == 10. && y == 3.);
    gc.deviceToUser(x, y);
    assert(x == 1. && y == 3.);
    gc.save();
    gc.identityMatrix();
    assert(gc.getMatrix().isIdentity());
    gc.restore();
    assert(gc.getMatrix().xx() == 2. && gc.getMatrix().x0() == 10.);

    auto* const image = ExglSurface::create(ExglFormat::Argb32, 2, 2);
    assert(image);
    gc.setSourceSurface(image, 0., 0.);
    assert(gc.sourceMatrix.x0() == -5.);
    gc.setMatrix(m);
    assert(gc.error == ExglStatus::InvalidMatrix && gc.getMatrix().xx() == 2.);
    gc.setSource(ExglPattern(0., 0., 1., 0.));
    assert(gc.image == image && !gc.linear && gc.sourceMatrix.x0() == -5.);

    ExglCtx other;
    other.translate(7., 0.);
    other.setSource(ExglPattern(0., 0., 1., 0.));
    other.scale(0., 1.);
    other.setSourceSurface(image, 0., 0.);
    assert(other.error == ExglStatus::InvalidMatrix);
    assert(!other.image && other.linear && other.sourceMatrix.x0() == -7.);
    ExglSurface::release(image);
}

static void testExglPattern()
{
    ExglPattern stops;
    stops.addColorStop(std::numeric_limits<double>::quiet_NaN(), 1., 0., 0.);
    assert(stops.count() == 0);
    stops.addColorStop(2., 1., 0., 0., .25);
    stops.addColorStop(-1., 0., 1., 0.);
    stops.addColorStop(1., 0., 0., 1.);
    assert(stops.stop(0).offset == 0. && stops.stop(0).a == 1.);
    assert(stops.stop(1).offset == 1. && stops.stop(1).a == .25);
    assert(stops.stop(2).offset == 1. && stops.stop(2).b == 1.);
    auto copy = stops;
    for (int i = 0; i < ExglPattern::StopCapacity; ++i)
        copy.addColorStop(.5, 0., 0., 1.);
    assert(stops.count() == 3 && copy.count() == ExglPattern::StopCapacity);
    assert(copy.stop(copy.count() - 1).offset == 1.);

    ExCanvas canvas;
    assert(canvas.init(2, 1));
    ExglCtx gl(&canvas, nullptr);
    auto* const gc = gl.gc();
    gl.set_source_rgb(0., 0., 0.);
    gl.paint();
    gc->setOperator(ExglOperator::Source);
    gl.set_source(ExglPattern{});
    gl.paint();
    uint32 pixel = 0;
    assert(canvas.fbo.getPixel(0, 0, pixel) && pixel == 0U);

    ExglPattern green(0., 0., 2., 0.);
    green.addColorStop(0., 0., 1., 0.);
    {
        ExglPattern pattern(.5, 0., 1.5, 0.);
        pattern.addColorStop(1., 0., 0., 1.);
        pattern.addColorStop(0., 1., 0., 0., 1.);
        gl.set_source(pattern);
        pattern = green;
    }
    gc->save();
    gl.set_source(green);
    green = {};
    gl.paint();
    assert(canvas.fbo.getPixel(0, 0, pixel) && pixel == 0xff00ff00U);

    gc->restore();
    gl.paint();
    assert(canvas.fbo.getPixel(0, 0, pixel) && pixel == 0xffff0000U);
    assert(canvas.fbo.getPixel(1, 0, pixel) && pixel == 0xff0000ffU);
    assert(gc->status() == ExglStatus::Ok);
}

static void testExglStatus()
{
    assert(ExglCtx::statusOf(nullptr) == ExglStatus::NullPointer);
    ExImage image;
    assert(image.init(2, 2, Ex_IMAGE_DIRECT_8888));
    ExglCtx gc;
    assert(gc.status() == ExglStatus::NullPointer);
    gc.target = &image;
    assert(ExglCtx::statusOf(&gc) == ExglStatus::Ok);

    gc.moveTo(0., 0.);
    for (int i = 0; i < ExglCtx::PathCapacity; ++i) gc.lineTo(i, 1.);
    assert(gc.status() == ExglStatus::InvalidPathData);
    assert(gc.error == ExglStatus::Ok);
    gc.restore();
    assert(gc.error == ExglStatus::InvalidRestore);
    assert(ExglCtx::statusOf(&gc) == ExglStatus::InvalidPathData);
    gc.target = nullptr;
    assert(gc.status() == ExglStatus::NullPointer);
    gc.target = &image;
    gc.newPath();
    assert(gc.status() == ExglStatus::InvalidRestore);
    assert(std::strcmp(exglStatusToString(gc.status()), "restore without save") == 0);
    assert(std::strcmp(exglStatusToString(static_cast<ExglStatus>(99)), "unknown status") == 0);

    ExglCtx stack;
    stack.target = &image;
    for (int i = 0; i < ExglCtx::SaveCapacity; ++i) stack.save();
    assert(stack.status() == ExglStatus::Ok);
    stack.save();
    assert(stack.status() == ExglStatus::StackOverflow);
}

static void testExglPath()
{
    ExImage image;
    assert(image.init(32, 32, Ex_IMAGE_DIRECT_8888));
    ExglCtx gc;
    gc.target = &image;
    double x, y;
    gc.moveTo(1., 2.);
    gc.relLineTo(5., 0.);
    gc.closePath();
    gc.getCurrentPoint(x, y);
    assert(x == 1. && y == 2.);
    gc.newSubPath();
    assert(!gc.hasCurrentPoint() && gc.count == 2);
    gc.getCurrentPoint(x, y);
    assert(x == 0. && y == 0.);
    gc.relMoveTo(4., 5.);
    gc.getCurrentPoint(x, y);
    assert(x == 4. && y == 5. && gc.count == 3);

    gc.newPath();
    gc.arcNegative(12., 12., 4., 0., -1.5707963267948966);
    gc.getCurrentPoint(x, y);
    assert(std::abs(x - 12.) < 1.e-9 && std::abs(y - 8.) < 1.e-9);
    const int count = gc.count;
    gc.paintWithAlpha(0.5);
    gc.strokePreserve();
    gc.fillPreserve();
    assert(gc.hasCurrentPoint() && gc.count == count);
    gc.fill();
    assert(!gc.hasCurrentPoint() && gc.count == 0);
    assert(gc.status() == ExglStatus::Ok);
}

static void testExglClip()
{
    ExImage image;
    assert(image.init(8, 8, Ex_IMAGE_DIRECT_8888));
    static_assert(!std::is_copy_constructible_v<ExglClip>);
    static_assert(!std::is_copy_assignable_v<ExglClip>);
    static_assert(std::is_nothrow_constructible_v<ExglClip, ExglCtx*, const ExglRect&>);
    static_assert(noexcept(std::declval<ExglClip&>().restore()));
    ExglCtx gc;
    gc.target = &image;
    gc.ox = 10;
    gc.oy = 20;
    {
        ExglClip outer(&gc, {11, 21, 6, 6});
        const auto* const previous = gc.clipObj;
        assert(previous && previous->equal(1, 1, 7, 7));
        {
            ExglClip inner(&gc, {9, 24, 5, 6});
            assert(gc.clipObj->equal(1, 4, 4, 7));
            inner.restore();
        }
        assert(gc.clipObj == previous);
        ExglClip outside(&gc, {18, 28, 1, 1});
        assert(gc.clipObj->empty());
        outside.restore();
        assert(gc.clipObj == previous);
        outer.restore();
    }
    assert(!gc.clipObj);
    gc.ox = gc.oy = 0;
    ExglClip widget(&gc, {1, 1, 6, 6});
    gc.rectangle(2., 2., 3., 3.);
    gc.clipPreserve();
    assert(gc.count && gc.clipped);
    double x0, y0, x1, y1;
    gc.clipExtents(x0, y0, x1, y1);
    assert(x0 == 2. && y0 == 2. && x1 == 5. && y1 == 5.);
    gc.clip();
    assert(!gc.count && gc.clipped);
    gc.resetClip();
    gc.clipExtents(x0, y0, x1, y1);
    assert(x0 == 1. && y0 == 1. && x1 == 7. && y1 == 7.);
    widget.restore();
}

static void testExglSurface()
{
    assert(!ExglCtx::create(nullptr));
    ExglCtx::destroy(nullptr);
    constexpr auto format = ExglFormat::Argb32;
    assert(ExglSurface::strideForWidth(format, 2) == 8);
    assert(ExglSurface::strideForWidth(format, INT32_MAX) == -1);
    assert(ExglSurface::status(nullptr) == ExglStatus::NullPointer);
    assert(!ExglSurface::retain(nullptr));
    ExglSurface::markDirty(nullptr);
    ExglSurface::release(nullptr);

    ExImage image;
    assert(image.init(2, 1, Ex_IMAGE_DIRECT_8888));
    assert(ExglSurface::retain(&image) == &image);
    ExglSurface::release(&image);
    assert(ExglSurface::status(&image) == ExglStatus::Ok);

    uint32 pixels[] = {0, 0, 1, 0, 0, 2};
    auto* const data = reinterpret_cast<uint8*>(pixels);
    assert(!ExglSurface::createForData(data, format, 2, 2, 0));
    assert(!ExglSurface::createForData(data + 1, format, 2, 2, 8));
    assert(!ExglSurface::createForData(data, format, 2, 2, 9));
    assert(!ExglSurface::createForData(data, format, 2, INT32_MAX, 12));
    auto* const target = ExglSurface::createForData(data, format, 2, 2, 12);
    assert(target && target->bits == data);
    auto* const gc = ExglCtx::create(target);
    ExglSurface::release(target);
    assert(gc && gc->getTarget() == target);

    constexpr uint32 color = 0xff123456U;
    auto* const source = ExglSurface::create(format, 2, 2);
    assert(source && source->fill(color));
    gc->setSourceSurface(source, 0, 0);
    ExglSurface::release(source);
    // Rebind the only live reference, then keep it solely in the saved state.
    gc->setSourceSurface(source, 0, 0);
    gc->save();
    gc->setSourceRgb(1, 0, 0);
    gc->restore();
    gc->paint();
    assert(gc->status() == ExglStatus::Ok);
    gc->save();
    ExglCtx::destroy(gc);
    assert(pixels[0] == color && pixels[1] == color && pixels[2] == 1);
    assert(pixels[3] == color && pixels[4] == color && pixels[5] == 2);
}

void testImageQuery()
{
    namespace fs = std::filesystem;
    const auto dir = fs::temp_directory_path() / (EXLIBNAME "-" + std::to_string(std::random_device{}()));
    assert(fs::create_directory(dir));
    const auto path = (dir / "sample.png").string();

    // Use an opaque two-pixel PNG so the decoded colors are independent of PNG background blending.
    uint32 pixels[] = {0xffff0000U, 0xff00ff00U};
    auto* surface = ExglSurface::createForData(
        reinterpret_cast<uint8*>(pixels), ExglFormat::Argb32, 2, 1, sizeof(pixels));
    assert(surface && surface->savePng(path.c_str()));
    ExglSurface::release(surface);

    ExImage image;
    assert(image.load(path.c_str(), true));
    assert(image.width == 2 && image.height == 1 && image.format == Ex_IMM_PNG);
    assert(image.bpp == 32 && !image.bits && (image.flags & Ex_ImageQuery));
    assert(image.load(path.c_str()));
    assert(image.width == 2 && image.height == 1 && image.bits && !(image.flags & Ex_ImageQuery));
    assert(ExglSurface::status(&image) == ExglStatus::Ok);
    assert(std::memcmp(image.bits, pixels, sizeof(pixels)) == 0);
    testImageWidgets(dir);
    assert(fs::remove(path) && fs::remove(dir));
}

void testMessageWakeups()
{
    Watch watch;
    ExMsg out;
    for (uint32 i = 0; i < 64; ++i) {
        ExMsg move(None, WM_MOUSEMOVE);
        move.pt.set(i, -int32(i));
        assert(ExPostMessage(move, true));
    }
    assert(ExEmitMessage(ExMsg(None, WM_LBUTTONUP)));
    assert(ExEmitMessage(WM_KEYDOWN, 42));
    assert(ExEmitPtrMsg(WM_LBUTTONDOWN, 4, 9));
    assert(watch.takeWake() == 1);
    assert(exMsgList.getMessage(out) && out.pt == ExPoint(63, -63));
    assert(exMsgList.getMessage(out) && out.message == WM_LBUTTONUP);
    assert(exMsgList.getMessage(out) && out.wParam == 42);
    assert(exMsgList.getMessage(out) && out.pt == ExPoint(4, 9));
    assert(exMsgList.empty());

    // A direct FIFO post does not notify. A later GUI post must still wake.
    assert(exMsgList.post(ExMsg(None, WM_KEYDOWN)));
    assert(ExPostMessage(ExMsg(None, WM_KEYUP)));
    assert(watch.takeWake() == 1);
    exMsgList.clear();

    // Wait for a signal before each drain. Race two producers against the
    // last pop, checking complete values and order for each producer.
    constexpr int count = 4096;
    const auto send = [](uint32 id) {
        for (int i = 0; i < count; ++i) {
            ExMsg msg(None, WM_APP, id, i);
            msg.u64[std::size(msg.u64) - 1] = uint64(i);
            while (!ExPostMessage(msg)) std::this_thread::yield();
        }
    };
    std::thread a(send, 0U), b(send, 1U);
    int next[2]{};
    while (next[0] + next[1] != 2 * count) {
        assert(watch.takeWake() >= 1);
        while (exMsgList.getMessage(out)) {
            assert(out.wParam < 2 && out.lParam == next[out.wParam]);
            assert(out.u64[std::size(out.u64) - 1] == uint64(out.lParam));
            ++next[out.wParam];
        }
    }
    a.join();
    b.join();
    assert(next[0] == count && next[1] == count && exMsgList.empty());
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
    assert(exMsgList.getMessage(result) && result.pt == ExPoint(3, 4));
    exMsgList.clear();

    // Preserve each event's modifiers, including the original unmodified overload.
    assert(ExEmitPtrMsg(WM_LBUTTONDOWN, 42, 18, Ex_PtrModShift | Ex_PtrModCtrl));
    assert(ExEmitPtrMsg(WM_LBUTTONUP, 42, 18));
    assert(exMsgList.getMessage(result) && result.pt == ExPoint(42, 18));
    assert(result.wParam == (Ex_PtrModShift | Ex_PtrModCtrl));
    assert(exMsgList.getMessage(result) && result.wParam == 0U);

    ExWidget receiver;
    receiver.init(nullptr);
    const auto alive = receiver.lifetime();
    assert(ExPostMessage(event, alive));
    receiver.destroy();
    assert(!ExPostMessage(event, alive));
    assert(!exMsgList.getMessage(result));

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
        while (!exMsgList.getMessage(result)) {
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
    assert(exMsgList.getMessage(result) && result.message == WM_SIZE);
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

#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
    window.addFilter([](void*, ExWindow* w, ExCbInfo* info) -> uint32 {
        if (info->exmsg->message == WM_KEYUP) throw 7;
        if (info->exmsg->message == WM_KEYDOWN) {
            ExMsg nested(None, WM_KEYUP, VK_RETURN);
            try {
                DefWndProc(nested);
                assert(false);
            } catch (int reason) {
                assert(reason == 7 && w->exmsg == info->exmsg);
            }
        }
        return Ex_Continue;
    }, nullptr);
    DefWndProc(key);
    assert(!window.exmsg);
#endif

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
    assert(exMsgList.getMessage(result) && result.message == WM_QUIT);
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
        assert(exMsgList.getMessage(size) && size.message == WM_SIZE);
        DefWndProc(size);
        assert(window.area.u.sz == ExSize(480, 800));
        assert(window.area.w == window.canvas->fbo.width && window.area.h == window.canvas->fbo.height);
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
        if (convert) {
            assert(!exMsgList.getMessage(message)); // The old client size was removed.
        } else {
            assert(exMsgList.getMessage(message) && message.hwnd == handle);
            assert(message.message == WM_SIZE && message.sz == expected);
            DefWndProc(message);
        }
        assert(window.showFullScreen() && window.getHwnd() == handle);
        assert(events.creates == 1 && events.sizes == 1 && exMsgList.empty());
        assert(window.area.u.sz == expected && window.canvas);
        assert(expected.equal(window.canvas->fbo.width, window.canvas->fbo.height));
        window.destroy();
        assert(!window.isFullScreen() && !exWndProcMap.search(handle));
        ExApp::collect();
    };
    check(ExSize(0), false);
    check(ExSize(320, 200), false);
    check(ExSize(320, 200), true);
    // A rejected request must preserve the old window and allow another try.
    struct RootCanvas : ExCanvas {
        bool fail = false;
        bool createMemGC(int32 w, int32 h) override {
            return !fail && ExCanvas::createMemGC(w, h);
        }
    };
    ExApp::smSize.set(8, 8);
    for (bool convert : {false, true}) {
        for (bool borrowed : {false, true}) {
            uint32 pixels[16]{};
            ExWindow window;
            window.init("small", 4, 4);
            auto* const canvas = new RootCanvas;
            window.canvas = canvas;
            if (borrowed) assert(canvas->init(4, 4, {pixels, sizeof(pixels)}));
            else assert(canvas->init(4, 4));
            if (convert) assert(window.showWindow(0UL));
            const auto handle = window.getHwnd();
            const auto* const bits = canvas->fbo.bits;
            canvas->fail = true;
            assert(!window.showFullScreen() && !window.isFullScreen());
            assert(window.getHwnd() == handle && window.area.u.sz.equal(4, 4));
            assert(canvas->isReady() && canvas->fbo.bits == bits && canvas->fbo.width == 4);
            canvas->fail = false;
            if (borrowed) canvas->deleteMemGC();
            assert(window.showFullScreen() && window.isFullScreen());
            ExMsg message;
            while (exMsgList.getMessage(message)) DefWndProc(message);
            assert(window.area.u.sz.equal(8, 8) && canvas->covers(ExBox(0, 0, 8, 8)));
            assert(!window.render());
            window.destroy();
            ExApp::collect();
        }
    }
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
    ExButton button;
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
    ExButton hit;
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
    // The dispatcher tick is unchanged throughout this batch of input.
    ExApp::double_click_time = 300000U;
    ExApp::double_click_distance = 6U;
    const auto click = [&](uint32 ms, int32 expected) {
        down.time = ms;
        down.message = WM_LBUTTONDOWN;
        ProcWndEvent(&surface, &press);
        assert(down.message == expected);
        ProcWndEvent(&surface, &release);
    };
    click(1000U, WM_LBUTTONDOWN);
    click(1450U, WM_LBUTTONDOWN);
    click(1750U, WM_LBUTTONDOWN);
    click(2049U, WM_LBUTTONDBLCLK);
    click(UINT32_MAX - 20U, WM_LBUTTONDOWN);
    click(20U, WM_LBUTTONDBLCLK);
    ExApp::double_click_time = ExApp::double_click_distance = 0;
    down = ExMsg(None, WM_LBUTTONDOWN);
    down.pt = up.pt;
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
    ExHBoxLayout row;
    row.setMargin(1);
    row.setSpacing(2);
    row.addWidget(&a, 0, 10);
    row.addWidget(&b, 1);
    row.addWidget(&c, 2);
    row.apply({0, 0, 106, 42});
    assert(a.area.w == 10 && b.area.w == 30 && c.area.w == 60 && c.area.right() == 105);
    row.apply({0, 0, 9, 42});
    assert(a.area.w == 3 && b.area.w == 0 && c.area.w == 0);
    ExVBoxLayout column;
    column.addWidget(&a);
    column.addWidget(&b);
    column.apply({10, 30, 20, 51});
    assert(a.area.h == 25 && b.area.y == 55 && b.area.bottom() == 81);
    ExGridLayout grid(2);
    grid.setSpacing(2);
    grid.setRowSpacing(3);
    grid.addWidget(&a);
    grid.addWidget(&b);
    grid.addWidget(&c);
    grid.apply({10, 20, 51, 50});
    assert(a.area.right() + 2 == b.area.x && b.area.right() == 61);
    assert(a.area.bottom() + 3 == c.area.y && c.area.bottom() == 70);
    ExStackLayout stack;
    stack.addWidget(&a);
    stack.addWidget(&b);
    stack.apply({1, 2, 20, 30});
    assert(a.area == b.area && stack.setCurrentIndex(1));
    assert(!a.isFlagVisible() && b.isFlagVisible() && !stack.setCurrentIndex(2));
    window.destroy();
}

struct Model : ExListModel {
    int32 count = 10000;
    int32 rowCount() const override { return count; }
    const char* text(int32 row) const override { return row == 9999 ? "last" : "item"; }
};

// Reflected controls are available through <exux2.h> without the builder or an XML document.
void testWidgets()
{
    static_assert(std::is_base_of_v<ExWidget, ExBasic>);
    static_assert(std::is_base_of_v<ExBasic, ExLabel>);
    static_assert(std::is_base_of_v<ExLabel, ExButton>);
    static_assert(std::is_base_of_v<ExBasic, ExXmlButton>);
    static_assert(!std::is_base_of_v<ExLabel, ExXmlButton>);
    static_assert(std::is_same_v<decltype(&ExLabel::getSrc), const std::string& (ExLabel::*)() const noexcept>);
    static_assert(std::is_same_v<decltype(&ExLabel::getFit), int32 (ExLabel::*)() const noexcept>);
    static_assert(std::is_same_v<decltype(std::declval<const ExButton&>().getText()), const std::string&>);
    static_assert(noexcept(std::declval<const ExButton&>().getText()));
    using SetView = void (ExLabel::*)(std::string_view);
    using SetCString = void (ExLabel::*)(const char*);
    static_assert(std::is_same_v<decltype(static_cast<SetView>(&ExButton::setText)), SetView>);
    static_assert(std::is_same_v<decltype(static_cast<SetCString>(&ExButton::setText)), SetCString>);
    static_assert(std::is_same_v<decltype(&ExTextField::setText), void (ExTextField::*)(const std::string&)>);
    assert(std::strcmp(ExBasic::klass.tag, "Widget") == 0);
    assert(std::strcmp(ExBasic::klass.cppType, "ExBasic") == 0);
    assert(ExBasic::klass.base == nullptr);
    assert(!ExBasic::klass.findProp("src") && !ExBasic::klass.findProp("fit"));
    assert(ExLabel::imageClass.base == &ExBasic::klass);
    assert(ExLabel::klass.base == &ExBasic::klass);
    assert(ExButton::klass.base == &ExLabel::klass);
    assert(ExXmlButton::klass.base == &ExBasic::klass);
    assert(ExButton::klass.findProp("src") && !ExXmlButton::klass.findProp("src"));

    const auto checkEvent = [](ExEvent event, const char* attr, const char* cpp) {
        ExEvent parsed = ExEvent::Max;
        assert(exEventFromAttr(attr, parsed) && parsed == event);
        assert(std::strcmp(exEventAttr(event), attr) == 0);
        assert(std::strcmp(exEventCpp(event), cpp) == 0);
    };
    checkEvent(ExEvent::Click, "onClick", "ExEvent::Click");
    checkEvent(ExEvent::Change, "onChange", "ExEvent::Change");
    checkEvent(ExEvent::Press, "onPress", "ExEvent::Press");
    checkEvent(ExEvent::Release, "onRelease", "ExEvent::Release");

    ExWindow window;
    window.init("widgets", 320, 200);
    auto* panel = ExPanel::create(&window);
    auto* button = ExXmlButton::create(panel);
    auto* slider = ExSlider::create(panel);
    auto* spin = ExSpinBox::create(panel);
    auto* tabs = ExTabBar::create(panel);
    tabs->setItems("A|B|C");
    tabs->setGeometry(0, 0, 150, 20);
    auto* check = ExCheckBox::create(panel);
    ExFocusScope scope(window);
    ExMsg message(None, WM_KEYDOWN, VK_RETURN);
    int clicks = 0;
    button->on(ExEvent::Click, [&](ExBasic&, int32) { ++clicks; });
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
    check->on(ExEvent::Change, [](ExBasic& self, int32) { self.destroy(); });
    check->on(ExEvent::Click, [&](ExBasic&, int32) { ++clicks; });
    assert(scope.move(1) == check && scope.activate(message) && clicks == 1);
    auto* native = ExButton::create(panel);
    assert(native && native->uiClass() == &ExButton::klass && ExIsBase<ExButton>(native));
    assert(native->getParent() == panel && native->getFlags(Ex_Selectable));
    window.destroy();
    ExApp::collect();
}

void testControls()
{
    ExWindow window;
    window.init("controls", 320, 200);
    ExButton first, second;
    first.init(&window, "left", "Left");
    second.init(&window, "right", "Right");
    assert(std::strcmp(first.getTypeName(), "ExButton") == 0 && ExIsBase<ExWidget>(&first));
    assert(ExIsBase<ExBasic>(&first) && ExIsBase<ExLabel>(&first));
    assert(!ExIsBase<ExXmlButton>(&first));
    std::string caption = "a sliced caption";
    first.setText(std::string_view(caption).substr(2, 6));
    caption[2] = 'S';
    assert(first.getText() == "sliced");
    first.setText(nullptr);
    assert(first.getText().empty());
    first.setText(std::string("Left"));
    assert(first.getText() == "Left");
    first.setEnabled(false);
    assert(!first.isEnabled() && !first.getEnabled());
    first.setEnabled(true);
    assert(first.isEnabled() && first.getEnabled());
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
    ExButtonGroup group;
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
    ExListView list;
    list.init(&window);
    assert(std::strcmp(list.getTypeName(), "ExListView") == 0);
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

static void testInitFailure()
{
    struct ShortTrack : ExListView {
        using ExListView::track;
    };
    char listName[2], dialogName[2], surfaceName[2], trackName[2];
    ExWindow window;
    assert(!window.init("owner", 32, 32));
    ExListView list;
    ExDialog dialog;
    ExSurface surface;
    assert(list.bindNameBuffer(listName, sizeof listName));
    assert(dialog.bindNameBuffer(dialogName, sizeof dialogName));
    assert(surface.bindNameBuffer(surfaceName, sizeof surfaceName));
    assert(list.init(&window) != 0U && !list.getChildHead());
    assert(dialog.initDialog(&window, "dialog") != 0U && !dialog.getFlags(Ex_Selectable));
    assert(surface.init(&window) != 0U);
    assert(!surface.producer().publish(1, 1, [](ExglCtx::Surface*) { return true; }));
    assert(!surface.present() && !window.getChildHead());
    ShortTrack rejected;
    assert(rejected.track.bindNameBuffer(trackName, sizeof trackName));
    assert(rejected.init(&window) != 0U);
    assert(!rejected.getChildHead() && !window.getChildHead());
    assert(!list.init(&window, "l") && list.getChildHead());
    assert(list.init(&window, "l") != 0U);
    assert(!list.destroy() && !window.getChildHead());
    assert(!list.init(&window, "l", 2));
    ExRect bounds(0, 0, 120, 60);
    list.layout(bounds);
    assert(list.getChildHead()->area.h > 0);
    assert(!dialog.initDialog(&window, "d") && !dialog.isFlagVisible());
    assert(!surface.init(&window, "s"));
    assert(surface.producer().publish(1, 1, [](ExglCtx::Surface* frame) {
        frame->fill(0xff00ff00U);
        return true;
    }));
    assert(surface.present());
    window.destroy();
    ExWindow next;
    assert(!next.init("next", 64, 64));
    assert(!list.init(&next, "l", 3));
    next.destroy();
}

static void testGraphemeThreads()
{
    const auto check = [] {
        for (int i = 0; i < 32; ++i) {
            const std::string text = u8"\u1112\u1161\u11abe\u0301\r\n";
            assert(exGraphemeBoundaries(text) == std::vector<size_t>({0, 9, 12, 14}));
            assert(exNextGrapheme(text, 0) == 9 && exPrevGrapheme(text, 12) == 9);
            assert(exGraphemeBoundaries("\xff").empty());
            const std::string emoji = u8"\U0001f469\u200d\U0001f4bb";
            assert(exGraphemeBoundaries(emoji) == std::vector<size_t>({0, 11}));
            assert(exNextGrapheme(emoji, 0) == 11 && exPrevGrapheme(emoji, 11) == 0);
        }
    };
    std::thread a(check), b(check);
    check();
    a.join();
    b.join();
}

int main()
{
    testExglColor();
    testExglGeometry();
    testResourceInheritance();
    testComboPopup();
    testExglMatrix();
    testExglPattern();
    testExglStatus();
    testExglPath();
    testExglClip();
    testExglSurface();
    testImageQuery();
    testMessageWakeups();
    testMessages();
    testWindowSize();
    testFullScreen();
    testButtonRepeat();
    testConnection();
    testFocus();
    testInput();
    testUtf8();
    testHangulInput();
    testGraphemeThreads();
    testTextLayout();
    testTextDocument();
    testTextEditor();
    testLayouts();
    testControls();
    testInitFailure();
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
    std::puts("libex2 + " EXLIBNAME " tests passed");
}
