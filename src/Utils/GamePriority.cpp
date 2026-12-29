#include "GamePriority.hpp"

#include <windows.h>

void GamePriority::raise(const bool wanted) {
    static bool raised = false;
    if (wanted == raised) return;

    // Only one step above normal: higher ones can delay the sound and the mouse.
    const DWORD from = wanted ? NORMAL_PRIORITY_CLASS : ABOVE_NORMAL_PRIORITY_CLASS;
    const DWORD to = wanted ? ABOVE_NORMAL_PRIORITY_CLASS : NORMAL_PRIORITY_CLASS;

    // The player may have chosen another one in the task manager
    if (GetPriorityClass(GetCurrentProcess()) == from) SetPriorityClass(GetCurrentProcess(), to);
    raised = wanted;
}
