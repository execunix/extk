/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "osal/osal.h"
#include <cstdio>
#include <cstring>
#include <string_view>
#include <exwindow.h>
#include <exfocus.h>
#include "widgetcommand.h"
#include "message.h"
#include "view/wndmain.h"

namespace demo2 {

/**
 * @brief 이름 기반 위젯 동작을 GUI 대기열에 추가한다.
 * @details GUI 스레드에서 경로를 윈도우에 복사하고 메시지로 식별자만 전달한다.
 * 중간에 메시지가 제거되어도 다음 명령이 다른 경로를 참조하지 않는다.
 * @param[in] path 1~255바이트의 위젯 이름 또는 경로.
 * @param[in] action 활성화 또는 포커스 이동.
 * @return 메시지를 큐에 넣었으면 true. 경로 길이가 유효하지 않거나 큐가 가득 차면 false.
 */
bool WndMain::queueWidgetCommand(const char* const path, const WidgetCommand action)
{
    constexpr size_t max_widget_path = 255U;
    const size_t length = path ? std::strlen(path) : 0U;
    if (length == 0U || length > max_widget_path) {
        std::fprintf(stderr, "widget: expected a path of 1 to %zu bytes\n", max_widget_path);
        return false;
    }
    const uint32 id = ++nextWidgetCommand;
    const auto entry = widgetPaths.try_emplace(id, path, length);
    if (!entry.second) {
        return false;
    }
    const ExMsg message(getHwnd(), WM_APP_WIDGET_COMMAND, static_cast<uint32>(action), id);
    if (!ExPostMessage(message, lifetime())) {
        widgetPaths.erase(entry.first);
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
static bool findUniqueName(ExWidget* const widget, const std::string_view name, ExWidget*& match) noexcept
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
 * @param[in] path 윈도우 기준 경로. 맨 앞에 루트 이름을 붙일 수 있다.
 * @return 마지막으로 일치한 위젯. 경로가 비었거나 중간 이름을 찾지 못하면 nullptr.
 */
static ExWidget* findPath(ExWidget* widget, std::string_view path) noexcept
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
 * @brief 이름 기반 명령을 현재 위젯 트리에서 실행한다.
 * @details 이름이나 경로로 대상을 찾고 모달 범위와 플래그를 확인한다.
 * 활성화는 위젯 중앙 좌표를 채운 뒤 기존 `Ex_CbActivate` 리스너를 호출한다.
 * @param[in,out] message 경로 식별자를 담은 위젯 명령. 활성화 시 대상의 중심 좌표를 기록한다.
 * @param[in] activeModal 앞에 열린 모달. 일반 화면은 nullptr.
 * @return 위젯 명령의 처리를 끝내는 `Ex_Break`.
 */
uint32 WndMain::handleWidgetCommand(ExMsg& message, const ExWidget* const activeModal)
{
    // Remove the entry before invoking the listener: it may run a nested dialog.
    const auto entry = widgetPaths.extract(static_cast<uint32>(message.lParam));
    if (entry.empty()) {
        return Ex_Break;
    }
    const char* const path = entry.mapped().c_str();
    const std::string_view name(entry.mapped());
    ExWidget* widget = nullptr;
    if (name.find('/') != name.npos) {
        widget = findPath(this, name);
    } else if (!findUniqueName(this, name, widget)) {
        std::fprintf(stderr, "widget: target %s is ambiguous\n", path);
        return Ex_Break;
    }
    if (widget == nullptr) {
        std::fprintf(stderr, "widget: target %s not found\n", path);
        return Ex_Break;
    }

    const auto action = static_cast<WidgetCommand>(message.wParam);
    const ExWidget* const scope = activeModal != nullptr ? activeModal : this;
    const uint32 required = action == WidgetCommand::Focus ? Ex_FocusRender : Ex_Selectable;
    if (widget->area.empty() || !ExFocusScope::available(*scope, widget, required)) {
        std::fprintf(stderr, "widget: unavailable target %s\n", path);
        return Ex_Break;
    }
    if (action == WidgetCommand::Focus) {
        (void)giveFocus(widget);
    } else {
        const ExRect bounds = widget->calcRect();
        message.pt.set(bounds.x + bounds.w / 2, bounds.y + bounds.h / 2);
        ExCbInfo activation(Ex_CbActivate, 0U, &message);
        (void)widget->invokeListener(Ex_CbActivate, &activation);
    }
    return Ex_Break;
}

/**
 * @brief 위젯 활성화에 따른 후속 메시지를 윈도우로 전달한다.
 * @details 이름 기반 명령에서는 다음 명령이 처리되기 전에 윈도우 핸들러를 호출한다.
 * 포인터와 키 입력으로 실행된 동작은 GUI 대기열에 추가한다.
 * @param[in] widget 윈도우를 찾을 때 사용할 활성화 위젯.
 * @param[in] info 활성화를 일으킨 원본 콜백 정보.
 * @param[in] message 후속 윈도우 메시지 ID.
 * @param[in] wParam 명령 또는 팝업 식별자.
 * @param[in] lParam 후속 메시지에 전달할 추가 값.
 */
void SendWidgetAction(const ExWidget* const widget, const ExCbInfo* const info,
                      const int32 message, const uint32 wParam, const int64 lParam)
{
    ExWindow* const window = widget->getWindow();
    if (window == nullptr) {
        return;
    }
    ExMsg action(window->getHwnd(), message, wParam, lParam);
    if (info->exmsg != nullptr && info->exmsg->message == WM_APP_WIDGET_COMMAND) {
        LogUserMessage(action);
        ExCbInfo handler(Ex_CbHandler, 0U, &action);
        (void)window->invokeHandler(&handler);
    } else {
        (void)ExPostMessage(action, window->lifetime());
    }
}

} // namespace demo2
