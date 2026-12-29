#pragma once

#include <array>
#include <chrono>
#include <ctime>
#include <string>
#include <vector>

#include "../HUDModule.hpp"

/// The battery of a laptop.
class Battery : public HUDModule {
public:
    Battery() : HUDModule(87, "Battery", "The battery of your laptop.", IDR_FULLBRIGHT_PNG, "", {"laptop", "power", "stats"}) {}

protected:
    std::string getDisplayValue() override {
        SYSTEM_POWER_STATUS power{};
        if (!GetSystemPowerStatus(&power) || power.BatteryLifePercent > 100) return "none";
        return std::to_string(power.BatteryLifePercent) + "%" + (power.ACLineStatus == 1 ? " (plugged in)" : "");
    }
    void customConfig() override { setDef("text", std::string("Battery: {value}")); }
};

/// How busy the processor is, with everything that runs on the PC.
class CpuUsage : public HUDModule {
    std::chrono::steady_clock::time_point next;
    ULONGLONG lastIdle = 0, lastTotal = 0;
    int usage = 0;

public:
    CpuUsage() : HUDModule(88, "CPU Usage", "How busy your processor is, with everything that runs\non your PC.", IDR_MEMORY_PNG, "", {"processor", "stats"}) {}

protected:
    std::string getDisplayValue() override {
        const auto now = std::chrono::steady_clock::now();
        if (now >= next) {
            next = now + std::chrono::seconds(1);
            FILETIME idle{}, kernel{}, user{};
            if (GetSystemTimes(&idle, &kernel, &user)) {
                const auto number = [](const FILETIME& time) { return static_cast<ULONGLONG>(time.dwHighDateTime) << 32 | time.dwLowDateTime; };
                const ULONGLONG total = number(kernel) + number(user), rest = number(idle); // The time of the kernel contains the rest
                if (lastTotal != 0 && total > lastTotal) usage = static_cast<int>(100 - 100 * (rest - lastIdle) / (total - lastTotal));
                lastTotal = total;
                lastIdle = rest;
            }
        }
        return std::to_string(usage) + "%";
    }
    void customConfig() override { setDef("text", std::string("CPU: {value}")); }
};

/// The day.
class DateDisplay : public HUDModule {
public:
    DateDisplay() : HUDModule(89, "Date", "Shows the day.", IDR_TIME_PNG, "", {"calendar", "day"}) {}

protected:
    std::string getDisplayValue() override {
        const std::string& style = getOps<std::string>("style");
        const std::time_t now = std::time(nullptr);
        std::tm day{};
        localtime_s(&day, &now);
        std::array<char, 40> text{};
        std::strftime(text.data(), text.size(), style == "31/12/2026" ? "%d/%m/%Y" : style == "12/31/2026" ? "%m/%d/%Y" : style == "2026-12-31" ? "%Y-%m-%d" : "%a %d %b", &day);
        return text.data();
    }
    void customConfig() override { setDef("style", std::string("Thu 31 Dec")); }
    void customSettings() override {
        addHeader("Main");
        addDropdown("Style", "", {"Thu 31 Dec", "31/12/2026", "12/31/2026", "2026-12-31"}, "style", true);
    }
};
