#include "ScreenPet.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <span>
#include <string_view>

#include "Client.hpp"

// Several files are compiled together: these names must stay in here.
namespace ScreenPetDrawings {
namespace {
    /// They look to the right. Each letter is a color, and a dot is empty.
    using Picture = std::array<std::string_view, 12>;

    struct Paint {
        char letter;
        ImU32 color;
    };

    struct Pet {
        std::string_view name;
        std::array<Picture, 2> steps;
        Picture sitting, sleeping;
        std::array<Paint, 6> paints;
    };

    constexpr Picture catStep1{
        "..........#...#.",
        ".#.......#a#.#a#",
        "#a#......#aa#aa#",
        "#a#......#aaaaa#",
        "#a#......#aeaea#",
        "#aa#######aapaa#",
        ".#aaaaaaaa#bbb#.",
        "..#aaaaaaaa###..",
        "..#aaaaaaaaa#...",
        "..#abbbbbbba#...",
        "..#a##a##a#a#...",
        "..##..##.##.##.."};
    constexpr Picture catStep2{
        "..........#...#.",
        "#........#a#.#a#",
        "a#.......#aa#aa#",
        "#a#......#aaaaa#",
        "#a#......#aeaea#",
        "#aa#######aapaa#",
        ".#aaaaaaaa#bbb#.",
        "..#aaaaaaaa###..",
        "..#aaaaaaaaa#...",
        "..#abbbbbbba#...",
        "...#a#a#a#a#....",
        "...##.####.##..."};
    constexpr Picture catSitting{
        ".......#...#....",
        "......#a#.#a#...",
        "......#aa#aa#...",
        "......#aaaaa#...",
        "......#aeaea#...",
        "......#aapaa#...",
        ".......#bbb#....",
        "..#...#aabaa#...",
        ".#a#.#aabbbaa#..",
        ".#a##aaabbbaa#..",
        "..#aaaaab#baa#..",
        "...#########.#.."};
    constexpr Picture catSleeping{
        "................",
        "................",
        "................",
        "................",
        "................",
        ".........#...#..",
        "...#####.#a#.#a#",
        "..#aaaaa##aaaaa#",
        ".#aaaaaaa#a#a#a#",
        "#aaaaaaaa#aapaa#",
        "#aaa##aaaa#bbb#.",
        ".#############.."};
    constexpr Picture duckStep1{
        "................",
        "........####....",
        ".......#aaaa#...",
        ".......#aaea#...",
        ".......#aaappp..",
        ".#.....#aaapp...",
        "#a######aaa#....",
        "#aaaaaaaaaa#....",
        ".#aabbbaaaa#....",
        "..#aaaaaaa#.....",
        "...#######......",
        "....pp..p......."};
    constexpr Picture duckStep2{
        "................",
        "........####....",
        ".......#aaaa#...",
        ".......#aaea#...",
        ".......#aaappp..",
        ".#.....#aaapp...",
        "#a######aaa#....",
        "#aaabbbaaaa#....",
        ".#aaaaaaaaa#....",
        "..#aaaaaaa#.....",
        "...#######......",
        ".....p..pp......"};
    constexpr Picture duckSitting{
        "................",
        "................",
        "........####....",
        ".......#aaaa#...",
        ".......#aaea#...",
        ".......#aaappp..",
        ".#.....#aaapp...",
        "#a######aaa#....",
        "#aaaaaaaaaa#....",
        "#aaabbbbaaa#....",
        ".#aaaaaaaa#.....",
        "..########......"};
    constexpr Picture duckSleeping{
        "................",
        "................",
        "................",
        "................",
        "................",
        "......####......",
        ".....#aaaa#.....",
        ".#..#a##aaa#....",
        "#a##ppaaaaaa#...",
        "#aaaabbbbaaa#...",
        ".#aaaaaaaaa#....",
        "..#########....."};
    constexpr Picture slimeStep1{
        "................",
        "................",
        "................",
        "...########.....",
        "..#bbaaaaaa#....",
        ".#bbaaaaaaaa#...",
        ".#baaaeaaeaa#...",
        ".#aaaaeaaeaa#...",
        ".#aaaaaaaaaa#...",
        ".#aaaaappaaa#...",
        ".#aaaaaaaaaa#...",
        "..##########...."};
    constexpr Picture slimeStep2{
        "................",
        "................",
        "................",
        "................",
        "................",
        "..##########....",
        ".#bbbaaaaaaa#...",
        "#bbaaaaeaaeaa#..",
        "#baaaaaeaaeaa#..",
        "#aaaaaaappaaa#..",
        "#aaaaaaaaaaaa#..",
        ".############..."};
    constexpr Picture slimeSleeping{
        "................",
        "................",
        "................",
        "................",
        "................",
        "................",
        "..##########....",
        ".#bbbaaaaaaa#...",
        "#bbaaa##a##aa#..",
        "#aaaaaaaaaaaa#..",
        "#aaaaaaappaaa#..",
        ".############..."};

    constexpr std::array pets{
        Pet{"Cat", {catStep1, catStep2}, catSitting, catSleeping, {{{'#', IM_COL32(43, 33, 40, 255)}, {'a', IM_COL32(241, 160, 78, 255)}, {'b', IM_COL32(255, 233, 205, 255)}, {'e', IM_COL32(43, 33, 40, 255)}, {'p', IM_COL32(240, 120, 130, 255)}}}},
        Pet{"Black Cat", {catStep1, catStep2}, catSitting, catSleeping, {{{'#', IM_COL32(18, 16, 24, 255)}, {'a', IM_COL32(58, 54, 74, 255)}, {'b', IM_COL32(92, 86, 112, 255)}, {'e', IM_COL32(255, 220, 70, 255)}, {'p', IM_COL32(240, 140, 160, 255)}}}},
        Pet{"White Cat", {catStep1, catStep2}, catSitting, catSleeping, {{{'#', IM_COL32(88, 84, 104, 255)}, {'a', IM_COL32(250, 248, 252, 255)}, {'b', IM_COL32(255, 222, 226, 255)}, {'e', IM_COL32(60, 150, 240, 255)}, {'p', IM_COL32(245, 130, 155, 255)}}}},
        Pet{"Fox", {catStep1, catStep2}, catSitting, catSleeping, {{{'#', IM_COL32(74, 30, 14, 255)}, {'a', IM_COL32(232, 98, 32, 255)}, {'b', IM_COL32(255, 244, 232, 255)}, {'e', IM_COL32(30, 20, 20, 255)}, {'p', IM_COL32(30, 20, 20, 255)}}}},
        Pet{"Ghost", {slimeStep1, slimeStep2}, slimeStep1, slimeSleeping, {{{'#', IM_COL32(150, 160, 200, 200)}, {'a', IM_COL32(236, 240, 255, 190)}, {'b', IM_COL32(255, 255, 255, 220)}, {'e', IM_COL32(40, 40, 70, 255)}, {'p', IM_COL32(90, 90, 130, 255)}}}},
        Pet{"Duck", {duckStep1, duckStep2}, duckSitting, duckSleeping, {{{'#', IM_COL32(92, 60, 20, 255)}, {'a', IM_COL32(255, 216, 70, 255)}, {'b', IM_COL32(240, 180, 40, 255)}, {'e', IM_COL32(30, 24, 20, 255)}, {'p', IM_COL32(255, 130, 40, 255)}}}},
        Pet{"Slime", {slimeStep1, slimeStep2}, slimeStep1, slimeSleeping, {{{'#', IM_COL32(40, 96, 40, 255)}, {'a', IM_COL32(120, 214, 100, 235)}, {'b', IM_COL32(200, 250, 180, 245)}, {'e', IM_COL32(24, 56, 24, 255)}, {'p', IM_COL32(40, 96, 40, 255)}}}},
        Pet{"Purple Slime", {slimeStep1, slimeStep2}, slimeStep1, slimeSleeping, {{{'#', IM_COL32(58, 30, 120, 255)}, {'a', IM_COL32(140, 96, 255, 235)}, {'b', IM_COL32(214, 194, 255, 245)}, {'e', IM_COL32(28, 14, 60, 255)}, {'p', IM_COL32(58, 30, 120, 255)}}}},
    };

    const Pet& petNamed(const std::string_view name) {
        const auto found = std::ranges::find(pets, name, &Pet::name);
        return found == pets.end() ? pets.front() : *found;
    }

    void paint(const Picture& picture, const std::span<const Paint> paints, const ImVec2 corner, const float pixel, const bool isMirrored) {
        auto* list = ImGui::GetBackgroundDrawList();
        for (size_t y = 0; y < picture.size(); y++) {
            const std::string_view line = picture[y];
            for (size_t start = 0, end; start < line.size(); start = end) { // One rectangle for the neighbours of the same color
                end = std::min(line.find_first_not_of(line[start], start), line.size());
                const auto color = std::ranges::find(paints, line[start], &Paint::letter);
                if (line[start] == '.' || color == paints.end()) continue;
                const float from = static_cast<float>(isMirrored ? line.size() - end : start), to = static_cast<float>(isMirrored ? line.size() - start : end);
                list->AddRectFilled(ImVec2(corner.x + from * pixel, corner.y + static_cast<float>(y) * pixel), ImVec2(corner.x + to * pixel, corner.y + static_cast<float>(y + 1) * pixel), color->color);
            }
        }
    }

    void paintZ(const ImVec2 corner, const float pixel, const ImU32 color) {
        auto* list = ImGui::GetBackgroundDrawList();
        const auto box = [&](const float x, const float y, const float width) { list->AddRectFilled(ImVec2(corner.x + x * pixel, corner.y + y * pixel), ImVec2(corner.x + (x + width) * pixel, corner.y + (y + 1) * pixel), color); };
        box(0, 0, 4);
        box(2, 1, 1);
        box(1, 2, 1);
        box(0, 3, 4);
    }
}
}

void ScreenPet::customConfig() {
    setDef("pet", std::string("Cat"));
    setDef("where", std::string("Right"));
    setDef("size", 4.f);
    setDef("height", 0.f);
    setDef("jumps", true);
}

void ScreenPet::customSettings() {
    addHeader("Pet");
    std::vector<std::string> names;
    for (const auto& pet : ScreenPetDrawings::pets) names.emplace_back(pet.name);
    addDropdown("Animal", "", names, "pet", true);
    addDropdown("Where It Lives", "", {"Left", "Right", "Everywhere"}, "where", true);
    addSlider("Size", "", "size", 12.f, 2.f);
    addSlider("Height", "From the bottom of the screen.", "height", 90.f, 0.f, false);
    addToggle("Jumps", "When you click.", "jumps");
}

void ScreenPet::customInit() {
    Listen(this, MouseEvent, &ScreenPet::onMouse)
    Listen(this, KeyEvent, &ScreenPet::onKey)
}

void ScreenPet::customCleanup() {
    Deafen(this, MouseEvent, &ScreenPet::onMouse)
    Deafen(this, KeyEvent, &ScreenPet::onKey)
}

void ScreenPet::onMouse(MouseEvent& event) {
    if (event.getAction() == MouseAction::Press && (event.getButton() == MouseButton::Left || event.getButton() == MouseButton::Right)) ++clicks;
}

void ScreenPet::onKey(KeyEvent& event) {
    if (event.getAction() == ActionType::Pressed) ++keys;
}

void ScreenPet::live(const float passed, const float room) {
    const auto between = [&](const float low, const float high) { return std::uniform_real_distribution(low, high)(random); };
    time += passed;
    moodLeft -= passed;
    quiet += passed;

    const int newClicks = clicks, newKeys = keys;
    if (newClicks != seenClicks || newKeys != seenKeys) {
        quiet = 0;
        if (mood == Mood::Sleep) mood = Mood::Sit, moodLeft = 1.5f;
        if (newClicks != seenClicks && jump >= 1 && getOps<bool>("jumps")) jump = 0;
    }
    seenClicks = newClicks;
    seenKeys = newKeys;
    jump = std::min(1.f, jump + passed * 2.2f);

    if (quiet > 25) mood = Mood::Sleep;
    else if (moodLeft < 0) {
        mood = mood == Mood::Walk ? Mood::Sit : Mood::Walk;
        moodLeft = mood == Mood::Walk ? between(2, 7) : between(1.5f, 5);
        if (mood == Mood::Walk) looksLeft = place > 0.9f || (place > 0.1f && between(0, 1) < 0.5f);
    }
    if (mood == Mood::Walk) {
        walked += passed;
        place += (looksLeft ? -1.f : 1.f) * passed * 22 / std::max(1.f, room); // In pixels of the drawing
        if (place <= 0 || place >= 1) looksLeft = place >= 1;
        place = std::clamp(place, 0.f, 1.f);
    }
}

void ScreenPet::draw(const ImVec2 screen, const float passed) {
    using namespace ScreenPetDrawings;
    const float pixel = std::max(1.f, std::round(getOps<float>("size") * screen.y / 1080));
    const std::string& where = getOps<std::string>("where");
    const float width = 16 * pixel, height = 12 * pixel;
    const float left = where == "Right" ? screen.x * 0.68f : 0, right = where == "Left" ? screen.x * 0.32f : screen.x;
    const float room = std::max(1.f, right - left - width);
    live(passed, room / pixel);

    const Pet& pet = petNamed(getOps<std::string>("pet"));
    const bool isInAir = jump < 1;
    const Picture& picture = isInAir ? pet.steps[0] : mood == Mood::Sleep ? pet.sleeping : mood == Mood::Sit ? pet.sitting : pet.steps[static_cast<size_t>(walked * 5) % 2];
    const float up = std::round(4 * jump * (1 - jump) * 9) * pixel;
    const ImVec2 corner(std::round(left + room * place), std::round(screen.y - height - up - getOps<float>("height") / 100 * (screen.y - height)));
    paint(picture, pet.paints, corner, pixel, looksLeft);
    if (mood == Mood::Sleep && !isInAir) {
        for (int i = 0; i < 2; i++) { // Two letters that go up and fade
            const float age = std::fmod(time * 0.45f + static_cast<float>(i) * 0.5f, 1.f);
            paintZ(ImVec2(corner.x + (looksLeft ? 2 : 11) * pixel + std::sin(age * 6) * pixel, corner.y + (2 - age * 7) * pixel), pixel * (0.6f + 0.4f * age), IM_COL32(255, 255, 255, static_cast<int>(220 * (1 - age))));
        }
    }
}
