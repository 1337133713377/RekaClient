#include "PartyPlugins.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <ctime>
#include <format>
#include <numbers>

#include "Client.hpp"
#include "Client/Language/Language.hpp"

// ---- Fireworks

void Fireworks::customConfig() {
    setDef("keybind-1", std::string("B"));
    setDef("rockets", 6.f);
    setDef("size", 100.f);
}

void Fireworks::customSettings() {
    addHeader("Fireworks");
    addKeybind("Launch", "", "keybind-1", true);
    addSlider("Rockets", "For each press.", "rockets", 20.f, 1.f);
    addSlider("Size", "", "size", 200.f, 40.f);
}

void Fireworks::customInit() { Listen(this, KeyEvent, &Fireworks::onKey) }

void Fireworks::customCleanup() {
    Deafen(this, KeyEvent, &Fireworks::onKey)
    isAsked = false;
    rockets.clear();
    sparks.clear();
}

void Fireworks::onKey(KeyEvent& event) {
    if (!isEnabled() || SDK::getCurrentScreen() != "hud_screen") return;
    if (isKeybind(event.keys, 1) && isKeyPartOfKeybind(event.key, 1)) isAsked = true;
}

void Fireworks::draw(const ImVec2 screen, const float passed) {
    const auto between = [&](const float low, const float high) { return std::uniform_real_distribution(low, high)(random); };
    const float ratio = screen.x / screen.y, size = getOps<float>("size") / 100;
    if (isAsked.exchange(false) && rockets.size() < 60)
        for (int i = 0; i < static_cast<int>(std::lround(getOps<float>("rockets"))); i++) rockets.push_back({between(0.12f, 0.88f) * ratio, 1.02f, between(0.15f, 0.5f), 0.22f * static_cast<float>(i) + between(0, 0.12f)});

    auto* list = ImGui::GetBackgroundDrawList();
    const auto pixel = [&](const ImVec2 place) { return ImVec2(place.x * screen.y, place.y * screen.y); };
    for (Rocket& rocket : rockets) {
        if ((rocket.wait -= passed) > 0) continue;
        rocket.y -= passed * 0.85f;
        list->AddLine(pixel({rocket.x, rocket.y}), pixel({rocket.x, rocket.y + 0.03f}), IM_COL32(255, 226, 150, 220), std::max(1.f, 0.003f * screen.y));
        if (rocket.y > rocket.top || sparks.size() > 1600) continue;
        const float hue = between(0, 360), other = std::fmod(hue + between(30, 180), 360.f);
        for (int i = 0; i < 70; i++) {
            const float angle = between(0, 2 * std::numbers::pi_v<float>), speed = 0.46f * size * std::sqrt(between(0.05f, 1));
            sparks.push_back({{rocket.x, rocket.y}, {std::cos(angle) * speed, std::sin(angle) * speed}, 0, between(0.9f, 1.8f), FlarialGUI::D2DColorToImColor(FlarialGUI::HSVtoColorF(i % 3 ? hue : other, 0.65f, 1))});
        }
    }
    std::erase_if(rockets, [](const Rocket& rocket) { return rocket.wait <= 0 && rocket.y <= rocket.top; });

    for (Spark& spark : sparks) {
        spark.age += passed;
        const float slower = std::exp(-1.9f * passed);
        spark.speed = {spark.speed.x * slower, spark.speed.y * slower + 0.16f * passed};
        spark.place = {spark.place.x + spark.speed.x * passed, spark.place.y + spark.speed.y * passed};
        const float left = std::sqrt(std::clamp(1 - spark.age / spark.life, 0.f, 1.f));
        const ImVec2 from = pixel(spark.place), to = pixel({spark.place.x - spark.speed.x * 0.06f, spark.place.y - spark.speed.y * 0.06f - 0.005f});
        list->AddLine(from, to, (spark.color & ~IM_COL32_A_MASK) | IM_COL32(0, 0, 0, static_cast<int>(255 * left)), std::max(1.f, 0.006f * screen.y * left));
    }
    std::erase_if(sparks, [](const Spark& spark) { return spark.age >= spark.life; });
}

// ---- Analog Clock

void AnalogClock::customConfig() {
    setDef("seconds", true);
    setDef("numbers", true);
    setDef("rounding", 100.f);
    setDef("hands", std::string("fafafa"), 1.f, false);
    setDef("second", std::string("a874ff"), 1.f, false);
}

void AnalogClock::customSettings() {
    addHeader("Clock");
    addToggle("Seconds", "", "seconds");
    addToggle("Marks", "One for each hour.", "numbers");
    extraPadding();
}

void AnalogClock::customColors() {
    addColorPicker("Hands", "", "hands");
    addColorPicker("Seconds", "", "second");
}

void AnalogClock::draw(const Area& area) {
    const std::time_t now = std::time(nullptr);
    std::tm time{};
    localtime_s(&time, &now);
    auto* list = ImGui::GetBackgroundDrawList();
    const ImVec2 middle(area.x + area.width / 2, area.y + area.height / 2);
    const float radius = area.height / 2;
    const auto at = [&](const float turn, const float reach) {
        const float angle = turn * 2 * std::numbers::pi_v<float>;
        return ImVec2(middle.x + std::sin(angle) * reach * radius, middle.y - std::cos(angle) * reach * radius);
    };
    const ImU32 hands = FlarialGUI::D2DColorToImColor(getColor("hands")), second = FlarialGUI::D2DColorToImColor(getColor("second"));
    list->AddCircle(middle, radius * 0.95f, hands, 48, std::max(1.f, radius * 0.035f));
    if (getOps<bool>("numbers")) for (int i = 0; i < 12; i++) list->AddLine(at(static_cast<float>(i) / 12, i % 3 ? 0.82f : 0.74f), at(static_cast<float>(i) / 12, 0.88f), hands, std::max(1.f, radius * (i % 3 ? 0.03f : 0.05f)));
    const float minutes = static_cast<float>(time.tm_min) + static_cast<float>(time.tm_sec) / 60;
    list->AddLine(middle, at((static_cast<float>(time.tm_hour % 12) + minutes / 60) / 12, 0.48f), hands, std::max(1.5f, radius * 0.075f));
    list->AddLine(middle, at(minutes / 60, 0.72f), hands, std::max(1.f, radius * 0.05f));
    if (getOps<bool>("seconds")) list->AddLine(at(static_cast<float>(time.tm_sec) / 60, -0.15f), at(static_cast<float>(time.tm_sec) / 60, 0.8f), second, std::max(1.f, radius * 0.025f));
    list->AddCircleFilled(middle, radius * 0.06f, second, 16);
}

// ---- Days Until

void DaysUntil::customConfig() {
    setDef("text", std::string("{value}"));
    setDef("name", std::string("Christmas"));
    setDef("day", 25.f);
    setDef("month", 12.f);
}

void DaysUntil::customSettings() {
    addHeader("Date");
    addTextBox("Name", "", 30, "name");
    addSlider("Day", "", "day", 31.f, 1.f);
    addSlider("Month", "", "month", 12.f, 1.f);
    extraPadding();
    addHeader("Main");
}

std::string DaysUntil::getDisplayValue() {
    using namespace std::chrono;
    const std::time_t now = std::time(nullptr);
    std::tm time{};
    localtime_s(&time, &now);
    const year_month_day today{year(time.tm_year + 1900), month(static_cast<unsigned>(time.tm_mon + 1)), std::chrono::day(static_cast<unsigned>(time.tm_mday))};
    const auto inYear = [&](const year when) { // The 31st of a month that is shorter is its last day
        const month_day_last last{month(static_cast<unsigned>(std::clamp(std::lround(getOps<float>("month")), 1l, 12l)))};
        const unsigned longest = static_cast<unsigned>(year_month_day(when / last).day()), wanted = static_cast<unsigned>(std::clamp(std::lround(getOps<float>("day")), 1l, 31l));
        return sys_days(when / last.month() / std::min(longest, wanted));
    };
    sys_days date = inYear(today.year());
    if (date < sys_days(today)) date = inYear(today.year() + years(1));
    const auto left = (date - sys_days(today)).count();
    const std::string& name = getOps<std::string>("name");
    if (left == 0) return std::format("{{yellow}}{}{}", name, Language::pick(": it is today!", " : c'est aujourd'hui !"));
    return std::format("{}{}{} {}", name, Language::pick(": ", " : "), left, left == 1 ? Language::pick("day", "jour") : Language::pick("days", "jours"));
}
