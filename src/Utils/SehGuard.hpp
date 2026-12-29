#pragma once

#include <cstdint>
#include <string>

/// Runs code that touches game memory and survives a memory fault inside it.
namespace SehGuard {
    using Function = void (*)(void* context);

    /// Calls function(context). Returns false when a memory fault cut it short.
    /// Destructors of the interrupted frames do not run, so keep the guarded code free of long-lived locks.
    /// The function has to handle its own C++ exceptions.
    bool run(Function function, void* context) noexcept;

    /// True while the current thread is inside run(). The crash logger uses it to ignore recoverable faults.
    [[nodiscard]] bool isActive() noexcept;

    /// Describes the last fault caught on this thread, for example "code 0xc0000005 at Minecraft.Windows.exe+0x1234 reading 0x10".
    [[nodiscard]] std::string lastFault();

    /// Names a place in the code, for example "Minecraft.Windows.exe+0x1234".
    [[nodiscard]] std::string describeAddress(uintptr_t address);
}
