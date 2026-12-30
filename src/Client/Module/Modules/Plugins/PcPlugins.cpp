#include <winsock2.h>
#include <ws2ipdef.h>
#include <iphlpapi.h>
#include <netioapi.h>
#include <icmpapi.h>

#include "PcPlugins.hpp"

#include <algorithm>
#include <array>
#include <format>
#include <string_view>

#include <dxgi1_4.h>

#include "Client.hpp"
#include "Utils/BackgroundTasks.hpp"

using namespace std::chrono_literals;

// Compiled on its own: see CMakeLists.txt

// ---- Network Speed

std::string NetworkSpeed::getDisplayValue() {
    const auto now = std::chrono::steady_clock::now();
    if (now > nextQuestion && !answer->isAsking.exchange(true)) {
        nextQuestion = now + 1s;
        BackgroundTasks::run([answer = answer] {
            MIB_IF_TABLE2* cards = nullptr;
            if (GetIfTable2(&cards) == NO_ERROR) {
                unsigned long long received = 0, sent = 0;
                for (ULONG i = 0; i < cards->NumEntries; i++) {
                    const MIB_IF_ROW2& card = cards->Table[i];
                    // The programs add cards of their own, which count the same bytes again
                    if (!card.InterfaceAndOperStatusFlags.HardwareInterface || card.InterfaceAndOperStatusFlags.FilterInterface || card.OperStatus != IfOperStatusUp) continue;
                    received += card.InOctets;
                    sent += card.OutOctets;
                }
                FreeMibTable(cards);
                answer->received = received;
                answer->sent = sent;
                answer->isNew = true;
            }
            answer->isAsking = false;
        });
    }
    if (answer->isNew.exchange(false)) {
        const unsigned long long received = answer->received, sent = answer->sent;
        const float passed = std::chrono::duration<float>(now - lastAnswer).count();
        // A card that was unplugged takes its bytes away
        const auto speed = [&](const unsigned long long current, const unsigned long long before) { return current > before ? static_cast<float>(current - before) / passed : 0.f; };
        if (lastReceived != 0 && passed > 0.1f) down = speed(received, lastReceived), up = speed(sent, lastSent);
        lastReceived = received;
        lastSent = sent;
        lastAnswer = now;
    }
    const auto readable = [](const float bytes) { return bytes >= 1e6f ? std::format("{:.1f} MB/s", bytes / 1e6f) : std::format("{:.0f} KB/s", bytes / 1e3f); };
    return readable(down) + ", up " + readable(up);
}

// ---- Internet Ping

std::string InternetPing::getDisplayValue() {
    const auto now = std::chrono::steady_clock::now();
    if (now > nextQuestion && !answer->isAsking.exchange(true)) {
        nextQuestion = now + 3s;
        BackgroundTasks::run([answer = answer] {
            int time = -1;
            if (const HANDLE echo = IcmpCreateFile(); echo != INVALID_HANDLE_VALUE) {
                char question[] = "ping";
                std::array<std::byte, sizeof(ICMP_ECHO_REPLY) + sizeof(question) + 8> reply{};
                constexpr IPAddr server = 0x01010101; // 1.1.1.1, which answers from everywhere
                if (IcmpSendEcho(echo, server, question, sizeof(question), nullptr, reply.data(), static_cast<DWORD>(reply.size()), 1000) > 0) {
                    const auto* received = reinterpret_cast<const ICMP_ECHO_REPLY*>(reply.data());
                    if (received->Status == IP_SUCCESS) time = static_cast<int>(received->RoundTripTime);
                }
                IcmpCloseHandle(echo);
            }
            answer->time = time;
            answer->isAsking = false;
        });
    }
    const int time = answer->time;
    if (time < 0) return "?";
    return std::format("{}{} ms", time > 100 ? "{red}" : time > 50 ? "{yellow}" : "{green}", time);
}

// ---- Video Memory

std::string VideoMemory::getDisplayValue() {
    const auto now = std::chrono::steady_clock::now();
    if (now > nextQuestion && !answer->isAsking.exchange(true)) {
        nextQuestion = now + 2s;
        BackgroundTasks::run([answer = answer] {
            // The game uses the card where it has the most memory
            unsigned long long used = 0, available = 0;
            winrt::com_ptr<IDXGIFactory1> factory;
            if (SUCCEEDED(CreateDXGIFactory1(IID_PPV_ARGS(factory.put())))) {
                winrt::com_ptr<IDXGIAdapter1> adapter;
                for (UINT i = 0; factory->EnumAdapters1(i, adapter.put()) == S_OK; i++) {
                    DXGI_QUERY_VIDEO_MEMORY_INFO memory{};
                    if (const auto card = adapter.try_as<IDXGIAdapter3>(); card && SUCCEEDED(card->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &memory)) && memory.CurrentUsage > used)
                        used = memory.CurrentUsage, available = memory.Budget;
                    adapter = nullptr;
                }
            }
            answer->used = used;
            answer->available = available;
            answer->isAsking = false;
        });
    }
    constexpr float gigabyte = 1024.f * 1024.f * 1024.f;
    const float used = static_cast<float>(answer->used) / gigabyte, available = static_cast<float>(answer->available) / gigabyte;
    if (available <= 0) return "?";
    return std::format("{}{:.1f} of {:.1f} GB", used > available * 0.95f ? "{red}" : "", used, available);
}

// ---- World Clock

namespace {
    struct City {
        const char* name;
        const wchar_t* zone; ///< The name that Windows gives to it
    };
    constexpr std::array<City, 16> cities{{
        {"Paris", L"Romance Standard Time"}, {"London", L"GMT Standard Time"}, {"Montreal", L"Eastern Standard Time"}, {"New York", L"Eastern Standard Time"},
        {"Los Angeles", L"Pacific Standard Time"}, {"Sao Paulo", L"E. South America Standard Time"}, {"Casablanca", L"Morocco Standard Time"}, {"Algiers", L"W. Central Africa Standard Time"},
        {"Dakar", L"Greenwich Standard Time"}, {"Istanbul", L"Turkey Standard Time"}, {"Dubai", L"Arabian Standard Time"}, {"Reunion", L"Mauritius Standard Time"},
        {"Delhi", L"India Standard Time"}, {"Beijing", L"China Standard Time"}, {"Tokyo", L"Tokyo Standard Time"}, {"Sydney", L"AUS Eastern Standard Time"},
    }};
}

void WorldClock::customConfig() {
    setDef("city", std::string("New York"));
    setDef("twelveHours", false);
}

void WorldClock::customSettings() {
    addHeader("Main");
    std::vector<std::string> names;
    for (const City& city : cities) names.emplace_back(city.name);
    addDropdown("City", "", names, "city", true);
    addToggle("12 Hours", "With AM and PM.", "twelveHours");
}

std::string WorldClock::getDisplayValue() {
    const std::string& name = getOps<std::string>("city");
    if (loaded != name) {
        loaded = name;
        zone.reset();
        const auto city = std::ranges::find(cities, name, [](const City& candidate) { return std::string_view(candidate.name); });
        DYNAMIC_TIME_ZONE_INFORMATION candidate{};
        for (DWORD i = 0; city != cities.end() && !zone && EnumDynamicTimeZoneInformation(i, &candidate) == ERROR_SUCCESS; i++)
            if (std::wstring_view(candidate.TimeZoneKeyName) == city->zone) zone = candidate;
    }
    SYSTEMTIME now{}, there{};
    GetSystemTime(&now);
    TIME_ZONE_INFORMATION rules{}; // The ones of this year: some countries change them
    if (!zone || !GetTimeZoneInformationForYear(now.wYear, &*zone, &rules) || !SystemTimeToTzSpecificLocalTime(&rules, &now, &there)) return name + ": ?";
    if (!getOps<bool>("twelveHours")) return std::format("{} {:02}:{:02}", name, there.wHour, there.wMinute);
    return std::format("{} {}:{:02} {}", name, there.wHour % 12 == 0 ? 12 : there.wHour % 12, there.wMinute, there.wHour < 12 ? "AM" : "PM");
}
