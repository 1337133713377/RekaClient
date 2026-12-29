#pragma once

/// Writes a report in the "logs" folder when the game crashes. The report stays on the computer of the player.
namespace CrashReporter {
    void start();

    /// Gives the game its own crash handling back. Must be called before the client is unloaded.
    void stop();
}
