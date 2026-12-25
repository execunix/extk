/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __projectbuild_h__
#define __projectbuild_h__

#include <memory>
#include <string>

// One Linux X11 project build/run job, shared by the CLI and GUI.
// Start and poll on the owning thread. Destruction cancels an active process group.
class ProjectBuildJob {
public:
    enum class Stage { Idle, Build, Run, Done, Failed };

    ProjectBuildJob();
    ~ProjectBuildJob();
    ProjectBuildJob(const ProjectBuildJob&) = delete;
    ProjectBuildJob& operator=(const ProjectBuildJob&) = delete;

    static bool supported() noexcept;
    // An empty output directory means <manifest dir>/build/<generated name>.
    // Returns true if the asynchronous build was launched.
    bool start(const std::string& projectFile, const std::string& outDir, bool buildOnly,
               const std::string& baseName = {}, const std::string& className = {});
    bool poll(); // non-blocking, true if stage() changed
    Stage stage() const noexcept;
    int exitCode() const noexcept;
    const std::string& message() const noexcept;
    const std::string& logPath() const noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};

#endif//__projectbuild_h__
