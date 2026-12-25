/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __etprojectview_h__
#define __etprojectview_h__

#include "etproject.h"

// Mounts the startup Window and one modal Dialog at a time in an existing host.
// The validated project must outlive this view and must not be edited while mounted.
class EtProjectView {
public:
    EtProjectView();
    ~EtProjectView();
    EtProjectView(const EtProjectView&) = delete;
    EtProjectView& operator=(const EtProjectView&) = delete;

    // Zero dimensions use the parent size, or the authored startup size if unavailable.
    bool build(const EtProject& project, ExWidget* parent, std::string& err,
               int32 width = 0, int32 height = 0);
    void reset();
    void resize(int32 w, int32 h);
    const std::string& dialogId() const noexcept;
    bool openDialog(const std::string& id, std::string& err);
    void closeDialog();
    EtWidget* find(const std::string& module, const std::string& widget) const;

    // Called after a module is mounted, before it can receive input. For example,
    // bind authored handlers using doc.bind(). A reopened dialog gets a new EtDoc tree.
    std::function<void(const std::string& module, EtDoc& doc)> onModule;
    std::function<void(const EtProjectLink&)> onLink;
    std::function<void(const std::string&)> onError;

    // Ends when the view is destroyed, for example to bind EtHost gates to the view.
    ExWeakLife lifetime() const { return life.weak(); }

private:
    struct State;
    ExLife life;
    std::shared_ptr<State> state;
};

#endif//__etprojectview_h__
