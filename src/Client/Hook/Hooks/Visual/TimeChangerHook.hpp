#pragma once

#include "../Hook.hpp"

/// Lets modules change the time of day the sky is drawn for.
class TimeChangerHook : public Hook {
private:
    using GetTimeOfDay = float(__fastcall *)(void *dimension, int time, float alpha);

    static inline GetTimeOfDay dimensionOriginal = nullptr;
    static inline GetTimeOfDay overworldOriginal = nullptr;

    static float dimensionCallback(void *dimension, int time, float alpha);
    static float overworldCallback(void *dimension, int time, float alpha);

public:
    TimeChangerHook();

    void enableHook() override;
};
