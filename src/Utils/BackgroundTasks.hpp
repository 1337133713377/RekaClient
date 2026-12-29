#pragma once

#include <functional>

/// Small jobs that would make the game stutter if they ran on its own threads, such as web requests.
///
/// The client can be ejected at any moment, and a thread that is still running when the library leaves the memory takes
/// the whole game down with it. That is why no thread is ever left on its own: stop() waits for all of them.
namespace BackgroundTasks {
    /// Runs the job on a background thread, as soon as one is free. Does nothing once the client is shutting down.
    void run(std::function<void()> job);

    /// Becomes true when the client shuts down. A long job must check it and give up.
    [[nodiscard]] bool isStopping();

    /// Drops the jobs that have not started, then waits for the others.
    void stop();
}
