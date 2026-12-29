/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "../../../appcommon/appgl.h"
#include "wndmain.h"

#include <cairo.h>
#include <algorithm>
#include <utility>

namespace cai {
namespace {

constexpr uint32 Background = 0xFF0B111BU, Panel = 0xFF172232U, Border = 0xFF2A394CU;
constexpr uint32 Accent = 0xFF61E4C4U, Ink = 0xFFEDF4FFU, Muted = 0xFF9BAFC7U;

const char* statusText(State state) noexcept
{
    switch (state) {
        case State::Empty: return "No source";
        case State::Opening: return "Opening";
        case State::Playing: return "Playing";
        case State::Ended: return "Ended";
        case State::Error: return "Unavailable";
    }
    return "";
}

void paintVideo(cairo_t* cr, const Frame& frame, const AppGl::Rect& rc)
{
    // Cairo accepts a mutable pointer even for a read-only source surface.
    // Restore the previous source before releasing the frame's backing storage.
    auto* surface = cairo_image_surface_create_for_data(
        const_cast<unsigned char*>(frame.pixels.data()), CAIRO_FORMAT_RGB24,
        frame.width, frame.height, frame.stride);
    const double scale = std::min(rc.w / frame.width, rc.h / frame.height);
    cairo_save(cr);
    cairo_translate(cr, rc.x + (rc.w - frame.width * scale) / 2.,
                        rc.y + (rc.h - frame.height * scale) / 2.);
    cairo_scale(cr, scale, scale);
    cairo_set_source_surface(cr, surface, 0., 0.);
    cairo_pattern_set_extend(cairo_get_source(cr), CAIRO_EXTEND_PAD);
    cairo_rectangle(cr, 0., 0., frame.width, frame.height);
    cairo_fill(cr);
    cairo_restore(cr);
    cairo_surface_destroy(surface);
}

} // namespace

class CameraTile final : public ExXmlButton {
public:
    CameraTile(ExScreen* screen, int id)
    {
        setFlags(Ex_FreeMemory);
        uiInit(screen);
        setFlags(Ex_FocusRender, 0U);
        setId("cam-" + std::to_string(id));
        setText("CAM " + std::to_string(id));
        setBg(Panel);
    }

    void update(std::shared_ptr<const Frame> next, State state, bool selected)
    {
        if (next == frame && state == status && selected == active) return;
        frame = std::move(next);
        status = state;
        active = selected;
        damage();
    }

private:
    void paint(Exgl& canvas, const AppGl::Rect& rc) override
    {
        auto* const cr = canvas.cr();
        paintFrame(canvas, rc);
        if (rc.w < 6. || rc.h < 6.) return;
        const AppGl::Rect body(rc.x + 2., rc.y + 2., rc.w - 4., rc.h - 4.);
        if (frame) {
            fillRoundRect(cr, body, 0., 0xFF05080DU);
            AppGl painter(canvas);
            paintVideo(painter.cr(), *frame, body);
        }
        const uint32 color = active ? Accent : Border;
        strokeRoundRect(cr, rc, 0., 2., color);
        if (rc.w < 76. || rc.h < 30.) return;
        const AppGl::Rect badge(rc.x + 7., rc.y + 7., 62., 19.);
        fillRoundRect(cr, badge, 4., active ? Accent : 0xD70B111BU);
        drawText(canvas, getText(), badge, ExAlignCenter, ExAlignMiddle, active ? Background : Ink, 11.);
        if (rc.w < 100. || rc.h < 64.) return;
        const uint32 tone = status == State::Error ? 0xFFFFA998U : Muted;
        if (!frame) {
            drawText(canvas, statusText(status), {body.x, body.y + 11., body.w, body.h - 11.},
                     ExAlignCenter, ExAlignMiddle, tone, 13.);
        } else if (status == State::Ended || status == State::Error) {
            const AppGl::Rect notice(rc.x + 7., rc.y + rc.h - 28., 86., 21.);
            fillRoundRect(cr, notice, 4., 0xE00B111BU);
            drawText(canvas, statusText(status), notice, ExAlignCenter, ExAlignMiddle, tone, 12.);
        }
    }

    std::shared_ptr<const Frame> frame;
    State status = State::Empty;
    bool active = false;
};

CameraView::CameraView(const Config& config, Monitor& source)
    : monitor(source), columns(config.columns), rows(config.rows)
{
}

CameraView* CameraView::create(ExHost& host, const Config& config, Monitor& monitor)
{
    if (!host.window() || !ExRes::get().ensureDefaultFont("appdemo/res")) return nullptr;
    auto* view = new CameraView(config, monitor);
    view->setFlags(Ex_FreeMemory);
    view->uiInit(host.window());
    view->build(host, config.fps);
    if (!host.onKey.link(view, &CameraView::onKey).linked()) {
        (void)view->destroy();
        return nullptr;
    }
    return view;
}

void CameraView::build(ExHost& host, int fps)
{
    setBg(Background);
    const auto label = [this](uint32 color, int size) {
        auto* item = ExLabel::create(this);
        item->setFg(color);
        item->setFontSize(size);
        return item;
    };
    title = label(Ink, 19);
    title->setText("CamEE");
    audio = label(Accent, 14);
    clockLabel = label(Muted, 14);
    clockLabel->setAlign(ExAlignRight);
    closeButton = ExXmlButton::create(this);
    closeButton->setText("Close");
    closeButton->setId("close");
    closeButton->setBg(Border);
    closeButton->setFg(Ink);
    closeButton->setFontSize(13);
    closeButton->on(ExEvent::Click, [&host](ExBasic&, int32) { host.quit(); });

    for (int id = 0; id < columns * rows; ++id) {
        auto* tile = new CameraTile(this, id);
        tile->on(ExEvent::Click, [this, id](ExBasic&, int32) { select(id); });
        tiles.push_back(tile);
    }
    const auto bounds = host.window()->getRect();
    setGeometry(0, 0, bounds.w, bounds.h);
    select(0);
    if (host.hasDisplay()) {
        timer.initBound(exWatchDisp, this, &CameraView::tick);
        const uint32 interval = (1000 + fps / 2) / fps;
        timer.start(interval, interval);
    }
}

void CameraView::setGeometry(int32 x, int32 y, int32 w, int32 h)
{
    ExScreen::setGeometry(x, y, w, h);
    const int header = h >= 100 ? 44 : 0;
    title->setVisible(header && w >= 172);
    audio->setVisible(header && w >= 316);
    clockLabel->setVisible(header && w >= 504);
    closeButton->setVisible(header && w >= 82);
    title->setGeometry(12, 0, 84, header);
    audio->setGeometry(108, 0, 128, header);
    clockLabel->setGeometry(w - 268, 0, 174, header);
    closeButton->setGeometry(w - 76, 7, 68, 30);

    // Divide at the cell edges so the last row and column absorb fractional pixels.
    const int gap = w >= columns * 40 && h - header >= rows * 36 ? 4 : 0;
    const int width = w - gap;
    const int height = h - header - gap;
    for (int row = 0; row < rows; ++row) {
        const int top = row * height / rows;
        const int bottom = (row + 1) * height / rows;
        for (int col = 0; col < columns; ++col) {
            const int left = col * width / columns;
            const int right = (col + 1) * width / columns;
            tiles[row * columns + col]->setGeometry(left + gap, header + top + gap,
                                                    right - left - gap, bottom - top - gap);
        }
    }
}

void CameraView::select(int id)
{
    monitor.select(id);
    audio->setText("Audio   CAM " + std::to_string(id));
    refresh();
}

uint32 CameraView::onKey(ExHost* host, ExHostKey* offer)
{
    const auto& key = offer->key;
    if (key.mods & (ExModCtrl | ExModAlt)) return Ex_Continue;
    const int count = columns * rows;
    int id = monitor.selected();
    switch (key.code) {
        case ExKeyCode::Escape:
            host->quit();
            offer->consumed = true;
            return Ex_Continue;
        case ExKeyCode::Tab: id += (key.mods & ExModShift) ? -1 : 1; break;
        case ExKeyCode::Left: --id; break;
        case ExKeyCode::Right: ++id; break;
        case ExKeyCode::Up: id -= columns; break;
        case ExKeyCode::Down: id += columns; break;
        case ExKeyCode::Home: id = 0; break;
        case ExKeyCode::End: id = count - 1; break;
        default: return Ex_Continue;
    }
    id = (id + count) % count;
    select(id);
    offer->consumed = true;
    host->window()->giveFocus(tiles[id]);
    return Ex_Continue;
}

void CameraView::refresh()
{
    const auto now = std::time(nullptr);
    if (now != lastTime) {
        lastTime = now;
        std::tm local {};
#ifdef WIN32
        localtime_s(&local, &now);
#else
        localtime_r(&now, &local);
#endif
        char stamp[32] {};
        std::strftime(stamp, sizeof(stamp), "%Y-%m-%d   %H:%M:%S", &local);
        clockLabel->setText(stamp);
    }
    for (int id = 0; id < columns * rows; ++id)
        tiles[id]->update(monitor.frame(id), monitor.state(id), monitor.selected() == id);
}

uint32 CameraView::tick(ExTimer*, ExCbInfo*)
{
    refresh();
    return Ex_Continue;
}

} // namespace cai
