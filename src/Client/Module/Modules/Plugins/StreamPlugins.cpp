#include "StreamPlugins.hpp"

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <format>
#include <fstream>
#include <iterator>
#include <vector>

#include <imgui/stb.h>

#include "Client.hpp"
#include "Client/Language/Language.hpp"
#include "Modules/ClickGUI/Elements/Menu.hpp"
#include "Utils/BackgroundTasks.hpp"
#include "Utils/Utils.hpp"

void HideBox::customConfig() {
    setDef("width", 30.f);
    setDef("height", 6.f);
    setDef("text", std::string("Hidden"));
    setDef("bg", std::string("17141f"), 1.f, false);
    setDef("letters", std::string("8d84a8"), 1.f, false);
}

void HideBox::customSettings() {
    addHeader("Box");
    addSlider("Width", "In percent of the height of the screen.", "width", 170.f, 2.f);
    addSlider("Height", "", "height", 100.f, 2.f);
    addTextBox("Text", "Leave it empty for a plain box.", 40, "text");
    extraPadding();
}

void HideBox::customColors() { addColorPicker("Text Color", "", "letters"); }

void HideBox::draw(const Area& area) {
    const std::string& text = getOps<std::string>("text");
    if (!text.empty()) Menu::write(text, {area.x + area.width * 0.05f, area.y, area.width * 0.9f, area.height}, std::min(0.03f, 0.4f * area.height / MC::windowSize.y), getColor("letters"));
}

void CustomPicture::customConfig() {
    setDef("opacity", 100.f);
    setDef("showBg", false);
}

void CustomPicture::customSettings() {
    addHeader("Picture");
    addSlider("Opacity", "", "opacity", 100.f, 5.f);
    addButton("Load Again", "After you have changed the file.", "load", [this] { load(); });
    extraPadding();
}

void CustomPicture::load() {
    static int count = 0;
    id = std::format("plugins/picture{}", count++);
    file = std::make_shared<File>();
    BackgroundTasks::run([file = file] {
        for (const char* name : {"picture.png", "picture.jpg", "picture.jpeg", "picture.bmp"}) {
            std::ifstream input(std::filesystem::path(Utils::getClientPath()) / name, std::ios::binary);
            const std::vector<char> bytes{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
            int width = 0, height = 0, channels = 0;
            const auto* source = reinterpret_cast<const stbi_uc*>(bytes.data());
            const int size = static_cast<int>(bytes.size());
            // A very large picture would take the memory of the graphics card for nothing
            if (bytes.empty() || !stbi_info_from_memory(source, size, &width, &height, &channels) || width > 4096 || height > 4096) continue;
            const std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> pixels(stbi_load_from_memory(source, size, &width, &height, &channels, 4), &stbi_image_free);
            if (!pixels) continue;
            file->image = Cosmetics::Image(width, height);
            std::memcpy(file->image.pixels.data(), pixels.get(), file->image.pixels.size() * sizeof(Cosmetics::Rgba));
            break;
        }
        file->isReady = true;
    });
}

Vec2<float> CustomPicture::shape() {
    if (!file || !file->isReady || file->image.pixels.empty()) return Vec2<float>(0.5f, 0.05f);
    const float width = static_cast<float>(file->image.width), height = static_cast<float>(file->image.height);
    const float size = 0.2f / std::max(width, height);
    return Vec2<float>(width * size, height * size);
}

void CustomPicture::draw(const Area& area) {
    if (!file || !file->isReady) return;
    if (file->image.pixels.empty()) return Menu::write(Language::pick("Custom Picture: put picture.png in the folder of Rekaclient", "Mets picture.png dans le dossier de Rekaclient"), {area.x, area.y, area.width, area.height}, 0.018f, D2D1::ColorF(1.f, 1.f, 1.f));
    FlarialGUI::picture(id, file->image, D2D1::RectF(area.x, area.y, area.x + area.width, area.y + area.height), ImVec2(0, 0), ImVec2(1, 1), ImColor(1.f, 1.f, 1.f, std::clamp(getOps<float>("opacity") / 100, 0.f, 1.f)));
}
