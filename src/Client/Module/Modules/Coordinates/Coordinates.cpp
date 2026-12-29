#include "Coordinates.hpp"
#include <cmath>
#include <Utils/PlatformUtils.hpp>


void Coordinates::onEnable() {
    Listen(this, RenderEvent, &Coordinates::onRender)
    Listen(this, KeyEvent, &Coordinates::onKey)
    Module::onEnable();
}

void Coordinates::onDisable() {
    Deafen(this, RenderEvent, &Coordinates::onRender)
    Deafen(this, KeyEvent, &Coordinates::onKey)
    Module::onDisable();
}

void Coordinates::defaultConfig() {
    settings.changeType<float, int>("decimalCount");
    setDef("responsivewidth", true);
    setDef("text", (std::string) "{D} X: {X} Y: {Y} Z: {Z}");
    setDef("textscale", 0.80f);
    Module::defaultConfig("all");
    setDef("showDecimals", false);
    setDef("decimalCount", 2);
    setDef("verticalMode", false);
    setDef("showVelocity", true);
    setDef("showYvelocity", true);
    setDef("showDimName", false);
    setDef("useSameDimensionFormat", true);
    setDef("defaultDimFormat", (std::string) "{dim}");
    setDef("OverworldFormat", (std::string) "{dim}");
    setDef("NetherFormat", (std::string) "{dim}");
    setDef("TheEndFormat", (std::string) "{dim}");
    setDef("showOtherDimCoords", false);
    setDef("keybind-1", std::string("")); // Copy-to-clipboard
    
}

void Coordinates::settingsRender(float settingsOffset) {
    initSettingsPage();

    defaultAddSettings("main");
    extraPadding();

    addHeader("Text");
    defaultAddSettings("text");
    addToggle("Show Decimals", "", "showDecimals");
    addConditionalSliderInt(getOps<bool>("showDecimals"), "Number of Decimals", "", "decimalCount", 6, 1);
    extraPadding();

    addHeader("Module Settings");
    addToggle("Vertical Mode", "", "verticalMode");
    addConditionalToggle(getOps<bool>("verticalMode"), "Show Velocity", "+ or -", "showVelocity");
    addConditionalToggle(getOps<bool>("verticalMode") && getOps<bool>("showVelocity"), "Show Y-axis Velocity", "", "showYvelocity");
    addConditionalToggle(!getOps<bool>("verticalMode"), "Show Dimension Name", "Shows the dimension name.", "showDimName");
    addConditionalToggle(!getOps<bool>("verticalMode"), "Use Same Dimension Format", "Uses the same format for all dimensions.", "useSameDimensionFormat");
    addConditionalTextBox(!getOps<bool>("verticalMode") && getOps<bool>("useSameDimensionFormat"), "Dimension Format", "",
                          getOps<std::string>("defaultDimFormat"));
    addConditionalTextBox(!getOps<bool>("verticalMode") && !getOps<bool>("useSameDimensionFormat"), "Overworld Dimension Format", "",
                          getOps<std::string>("OverworldFormat"));
    addConditionalTextBox(!getOps<bool>("verticalMode") && !getOps<bool>("useSameDimensionFormat"), "Nether Dimension Format", "",
                          getOps<std::string>("NetherFormat"));
    addConditionalTextBox(!getOps<bool>("verticalMode") && !getOps<bool>("useSameDimensionFormat"), "TheEnd Dimension Format", "",
                          getOps<std::string>("TheEndFormat"));
    addConditionalToggle(!getOps<bool>("verticalMode"), "Show Other Dimension Coords",
              "Shows the other dimension\'s coordinates along with overworld coordinates.", "showOtherDimCoords");
    extraPadding();

    addHeader("Colors");
    defaultAddSettings("colors");
    extraPadding();

    addHeader("Misc");
    defaultAddSettings("misc");

    addKeybind("Copy to cliboard", "Lets you copy your coordinates to your clipboard with a key", "keybind-1", true);


    FlarialGUI::UnsetScrollView();
    resetPadding();
}

std::optional<Vec3<float>> Coordinates::getFeet() {
    LocalPlayer* player = SDK::localPlayer.load();
    const Vec3<float>* eyes = player ? player->getPosition() : nullptr;
    if (!eyes) return std::nullopt;

    return Vec3<float>(eyes->x, eyes->y - 1.62f, eyes->z);
}

std::string Coordinates::getDimensionName() {
    BlockSource* region = SDK::clientInstance ? SDK::clientInstance->getBlockSource() : nullptr;
    Dimension* dimension = region ? region->getDimension() : nullptr;
    return dimension ? dimension->getName() : "";
}

std::string Coordinates::formatNumber(float value) {
    if (!getOps<bool>("showDecimals")) return std::to_string(static_cast<int>(std::floor(value)));

    // Cut rather than rounded: 12.999 is still in block 12
    constexpr int allDecimals = 6;
    std::string text = std::to_string(value);
    text.resize(text.size() - (allDecimals - std::clamp(getOps<int>("decimalCount"), 1, allDecimals)));
    return text;
}

std::string Coordinates::formatDimension(const std::string& dimension) {
    if (dimension.empty()) return "";

    const bool hasOwnFormat = dimension == "Overworld" || dimension == "Nether" || dimension == "TheEnd";
    const bool useOwnFormat = hasOwnFormat && !getOps<bool>("useSameDimensionFormat");

    std::string text = getOps<std::string>(useOwnFormat ? dimension + "Format" : "defaultDimFormat");
    String::replaceAll(text, "{dim}", dimension);
    return text;
}

std::string Coordinates::formatLine(const Vec3<float>& position, const std::string& dimension) {
    std::string text = getOps<std::string>("text");
    String::replaceAll(text, "{X}", formatNumber(position.x));
    String::replaceAll(text, "{Y}", formatNumber(position.y));
    String::replaceAll(text, "{Z}", formatNumber(position.z));
    String::replaceAll(text, "{D}", getOps<bool>("showDimName") ? formatDimension(dimension) : "");
    return text;
}

std::string Coordinates::formatColumn(const Vec3<float>& position) {
    std::string x = "X " + formatNumber(position.x);
    std::string y = "Y " + formatNumber(position.y);
    std::string z = "Z " + formatNumber(position.z);

    LocalPlayer* player = SDK::localPlayer.load();
    const StateVectorComponent* state = player ? player->getStateVectorComponent() : nullptr;
    if (state && getOps<bool>("showVelocity")) {
        const auto getSign = [](float speed) { return speed < 0 ? "-" : speed > 0 ? "+" : " "; };
        x = getSign(state->velocity.x) + x;
        y = (getOps<bool>("showYvelocity") ? getSign(state->velocity.y) : " ") + y;
        z = getSign(state->velocity.z) + z;
    }
    return x + "\n" + y + "\n" + z;
}

void Coordinates::onRender(RenderEvent &event) {
    if (!this->isEnabled() || SDK::getCurrentScreen() != "hud_screen") return;

    const auto feet = getFeet();
    if (!feet) return;

    std::string text;
    if (getOps<bool>("verticalMode")) {
        text = formatColumn(*feet);
    } else {
        const std::string dimension = getDimensionName();
        text = formatLine(*feet, dimension);

        if (getOps<bool>("showOtherDimCoords")) {
            // A block in the Nether is worth eight in the Overworld, but heights are the same
            if (dimension == "Overworld") text += "\n" + formatLine(Vec3<float>(feet->x / 8.f, feet->y, feet->z / 8.f), "Nether");
            if (dimension == "Nether") text += "\n" + formatLine(Vec3<float>(feet->x * 8.f, feet->y, feet->z * 8.f), "Overworld");
        }
    }
    this->normalRenderCore(33, text);
}

void Coordinates::onKey(KeyEvent& event) {
    if (event.getAction() != ActionType::Pressed || SDK::getCurrentScreen() != "hud_screen") return;
    if (!this->isKeybind(event.keys, 1) || !this->isKeyPartOfKeybind(event.key, 1)) return;

    const auto feet = getFeet();
    if (!feet) return;

    PlatformUtils::setClipboard(std::format("{:.0f}, {:.0f}, {:.0f}", std::floor(feet->x), std::floor(feet->y), std::floor(feet->z)));
}
