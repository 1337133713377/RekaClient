#pragma once

/// Makes the game go before the other open programs when the processor is busy, so that it keeps its frames per second.
namespace GamePriority {
    /// Does nothing when it is already the case. Must always be called from the same thread.
    void raise(bool wanted);
}
