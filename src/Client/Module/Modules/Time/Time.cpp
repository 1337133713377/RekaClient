#include "Time.hpp"
#include "Client.hpp"

/// hour: from 0 to 23
static std::string formatTime(const int hour, const int minute, const bool military) {
    if (military) return std::format("{}:{:02}", hour, minute);
    return std::format("{}:{:02} {}", hour % 12 == 0 ? 12 : hour % 12, minute, hour < 12 ? "AM" : "PM");
}

std::string Time::getDisplayValue() {
    if (getOps<bool>("igTime")) return formatMCTime(curTime, getOps<bool>("24"));

    const std::tm now = localtime_xp(std::time(nullptr));
    const std::string time = formatTime(now.tm_hour, now.tm_min, getOps<bool>("24"));
    if (!getOps<bool>("showDate")) return time;

    const bool monthFirst = getOps<bool>("donaldTrumpMode");
    const int month = now.tm_mon + 1;
    const int year = now.tm_year + (getOps<bool>("4letterYear") ? 1900 : -100);
    const std::string date = std::format("{}/{}/{}", monthFirst ? month : now.tm_mday, monthFirst ? now.tm_mday : month, year);

    return getOps<bool>("timeBeforeDate") ? time + "\n" + date : date + "\n" + time;
}

void Time::customConfig() {
    setDef("textscale", 0.80f);
    setDef("24", false);
    setDef("igTime", false);
    setDef("showDate", true);
    setDef("4letterYear", false);
    setDef("timeBeforeDate", false);
    setDef("donaldTrumpMode", false);
}

void Time::customSettings() {
    addHeader("Module Settings");
    addToggle("24 Hour Format", "", "24");
    addToggle("In Game Time Mode", "", "igTime");
    addConditionalToggle(!getOps<bool>("igTime"), "Show Date", "", "showDate");
    addConditionalToggle(!getOps<bool>("igTime"), "4 Letter Year", "2026 instead of 26", "4letterYear");
    addConditionalToggle(!getOps<bool>("igTime"), "Show Time Before Date", "", "timeBeforeDate");
    addConditionalToggle(!getOps<bool>("igTime") && getOps<bool>("showDate"), "mm/dd/yyyy mode", "", "donaldTrumpMode");
    extraPadding();
}

void Time::onSetup() {
    Listen(this, TimeEvent, &Time::onTimeEvent)
}

void Time::onTimeEvent(TimeEvent& event) {
    Time::curTime = event.getTime();
}

std::string Time::formatMCTime(const float time, const bool military) {
    // The day of the game starts at noon
    const int minutes = static_cast<int>(time * 24 * 60) + 12 * 60;
    return formatTime(minutes / 60 % 24, minutes % 60, military);
}
