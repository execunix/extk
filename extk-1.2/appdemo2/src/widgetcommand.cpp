// SPDX-License-Identifier: GPL-2.0+

#include "osal/osal.h"
#include <cstdio>
#include <cstring>
#include <deque>
#include <string>
#include <string_view>
#include <utility>
#include <exwindow.h>
#include "message.h"
#include "widgetcommand.h"

namespace demo2 {

// The widget paths of the commands that are on their way to the gui loop.
//
// The path does not travel inside the message. A message carries the extra
// u64 bytes of ExMsg only on Linux: Windows hands an emitted message to the
// window procedure through a Win32 MSG, which has room for wParam and lParam
// and nothing else, so anything kept in u64 is dropped on the way. One entry
// is pushed per emitted message and popped when that message is delivered, in
// the same order. WndMain::capturePaths holds the file names of the capture
// command for the same reason.
static std::deque<std::string> pending_paths;

// A path long enough to cross the whole widget tree, and short enough that a
// malformed command cannot make the queue grow without bound.
static constexpr size_t max_widget_path = 255U;

/**
 * @brief 이름 기반 위젯 동작을 GUI 대기열에 추가한다.
 * @details 명령 입력 버퍼를 재사용할 수 있도록 경로를 따로 복사해 보관하고
 * 메시지에는 동작만 싣는다. 위젯 조회는 배달 시점에 한다.
 * @param[in] path 위젯 이름 또는 경로. 1~255바이트.
 * @param[in] action 활성화 또는 포커스 이동.
 * @return 메시지를 큐에 넣었으면 true. 경로 길이가 유효하지 않거나 큐가 가득 차면 false.
 */
bool QueueWidgetCommand(const char* const path, const WidgetCommand action)
{
    const size_t length = std::strlen(path);
    if ((length == 0U) || (length > max_widget_path)) {
        std::fprintf(stderr, "widget: expected a path of 1 to %zu bytes\n", max_widget_path);
        return false;
    }
    pending_paths.emplace_back(path, length);
    if (ExEmitMessage(WM_APP_WIDGET_COMMAND, static_cast<uint32>(action)) == nullptr) {
        pending_paths.pop_back();
        std::fprintf(stderr, "widget: unable to queue %s\n", path);
        return false;
    }
    return true;
}

/**
 * @brief 하위 트리를 순회하며 주어진 이름이 유일한지 검사한다.
 * @details 현재 위젯도 검사하며 두 번째 일치가 나오면 순회를 끝낸다.
 * @param[in] widget 현재 탐색할 하위 트리의 루트.
 * @param[in] name 비교할 위젯 이름.
 * @param[in,out] match 첫 번째 일치 대상. 최초 호출에서는 nullptr.
 * @return 이름이 중복되지 않으면 true. 일치가 없으면 match는 nullptr로 유지.
 */
static bool findUniqueName(ExWidget* const widget, const std::string_view name, ExWidget*& match)
{
    if (name == widget->getName()) {
        if (match != nullptr) {
            return false;
        }
        match = widget;
    }
    for (ExWidget* child = widget->getChildHead(); child != nullptr; child = child->getBroNext()) {
        if (!findUniqueName(child, name, match)) {
            return false;
        }
    }
    return true;
}

/**
 * @brief 슬래시로 구분한 각 이름을 직계 자식에서 찾아 경로를 해석한다.
 * @details 경로의 첫 항목이 루트 이름이면 해당 항목을 건너뛴다.
 * @param[in] widget 탐색을 시작할 루트 위젯.
 * @param[in] path 창 기준 경로. 맨 앞에 루트 이름을 붙일 수 있다.
 * @return 마지막으로 일치한 위젯. 경로가 비었거나 중간 이름을 찾지 못하면 nullptr.
 */
static ExWidget* findPath(ExWidget* widget, std::string_view path)
{
    if (path.empty()) {
        return nullptr;
    }
    auto separator = path.find('/');
    if (separator != path.npos && path.substr(0, separator) == widget->getName()) {
        path.remove_prefix(separator + 1);
    }

    while (!path.empty()) {
        separator = path.find('/');
        const auto name = path.substr(0, separator);
        ExWidget* child = widget->getChildHead();
        while (child != nullptr && name != child->getName()) {
            child = child->getBroNext();
        }
        if (child == nullptr || separator == path.npos) {
            return child;
        }
        widget = child;
        path.remove_prefix(separator + 1);
    }
    return nullptr;
}

/**
 * @brief 대상 위젯이 현재 명령으로 조작할 수 있는 상태인지 판단한다.
 * @details 배치가 유효하고 표시되며 필요한 플래그가 있는지 확인한다.
 * 대상에서 조상으로 올라가면서 비활성 또는 차단 상태를 확인하고 범위에 도달하면 허용한다.
 * @param[in] widget 명령의 대상 위젯.
 * @param[in] scope 활성 모달 또는 메인 창.
 * @param[in] required_flag 활성화나 포커스 이동에 필요한 플래그.
 * @return 범위 안에 있고 해당 동작을 받을 수 있으면 true.
 */
static bool isAvailable(const ExWidget* const widget, const ExWidget* const scope,
                        const uint32 required_flag)
{
    if (widget == scope || !widget->isVisible() || widget->area.empty() ||
        widget->getFlags(required_flag) == 0U) {
        return false;
    }
    for (const ExWidget* parent = widget; parent != nullptr; parent = parent->getParent()) {
        if (parent->getFlags(Ex_Ghost | Ex_Blocked | Ex_Destroyed) != 0U) {
            return false;
        }
        if (parent == scope) {
            return true;
        }
    }
    return false;
}

/**
 * @brief 이름 기반 명령을 현재 위젯 트리에서 실행한다.
 * @details 이름이나 경로로 대상을 찾고 모달 범위와 플래그를 확인한다.
 * 활성화는 위젯 중앙 좌표를 채운 뒤 기존 `Ex_CbActivate` 리스너를 호출한다.
 * @param[in,out] window 위젯을 찾고 포커스를 이동할 창.
 * @param[in,out] info 위젯 경로를 담은 메시지와 콜백 정보.
 * @param[in] active_modal 앞에 열린 모달. 일반 화면은 nullptr.
 * @return 위젯 명령을 소비했으면 `Ex_Break`, 다른 메시지는 `Ex_Continue`.
 */
uint32 HandleWidgetCommand(ExWindow* const window, ExCbInfo* const info,
                           const ExWidget* const active_modal)
{
    ExMsg* const message = info->exmsg;
    if (message == nullptr || message->message != WM_APP_WIDGET_COMMAND) {
        return Ex_Continue;
    }
    if (pending_paths.empty()) {
        return Ex_Break; // the queue was cleared, the window is going away
    }

    const std::string stored = std::move(pending_paths.front());
    pending_paths.pop_front();
    const char* const path = stored.c_str();
    const std::string_view name(stored);
    ExWidget* widget = nullptr;
    if (name.find('/') != name.npos) {
        widget = findPath(window, name);
    } else if (!findUniqueName(window, name, widget)) {
        std::fprintf(stderr, "widget: target %s is ambiguous\n", path);
        return Ex_Break;
    }
    if (widget == nullptr) {
        std::fprintf(stderr, "widget: target %s not found\n", path);
        return Ex_Break;
    }

    const auto action = static_cast<WidgetCommand>(message->wParam);
    const ExWidget* const scope = active_modal != nullptr ? active_modal : window;
    const uint32 required = action == WidgetCommand::Focus ? Ex_FocusRender : Ex_Selectable;
    if (!isAvailable(widget, scope, required)) {
        std::fprintf(stderr, "widget: unavailable target %s\n", path);
        return Ex_Break;
    }
    if (action == WidgetCommand::Focus) {
        (void)window->giveFocus(widget);
    } else {
        const ExRect bounds = widget->calcRect();
        message->pt.set(bounds.x + bounds.w / 2, bounds.y + bounds.h / 2);
        ExCbInfo activation(Ex_CbActivate, 0U, message);
        (void)widget->invokeListener(Ex_CbActivate, &activation);
    }
    return Ex_Break;
}

/**
 * @brief 위젯 활성화에 따른 후속 메시지를 창으로 전달한다.
 * @details 이름 기반 명령에서는 다음 명령이 처리되기 전에 창 핸들러를 호출한다.
 * 포인터와 키 입력으로 실행된 동작은 GUI 대기열에 추가한다.
 * @param[in] widget 창을 찾을 때 사용할 활성화 위젯.
 * @param[in] info 활성화를 일으킨 원본 콜백 정보.
 * @param[in] message 후속 창 메시지 ID.
 * @param[in] wParam 명령 또는 팝업 식별자.
 * @param[in] lParam 후속 메시지에 전달할 추가 값.
 */
void SendWidgetAction(ExWidget* const widget, const ExCbInfo* const info,
                      const int32 message, const uint32 wParam, const int64 lParam)
{
    if (info->exmsg != nullptr && info->exmsg->message == WM_APP_WIDGET_COMMAND) {
        ExWindow* const window = widget->getWindow();
        ExMsg action(window->getHwnd(), message, wParam, lParam);
        LogUserMessage(action);
        ExCbInfo handler(Ex_CbHandler, 0U, &action);
        (void)window->invokeHandler(&handler);
    } else {
        (void)ExEmitMessage(message, wParam, lParam);
    }
}

} // namespace demo2
