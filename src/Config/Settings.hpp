#pragma once

#include <concepts>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <utility>

#include <lib/json/json.hpp>
#include <Utils/Logger/Logger.hpp>

using json = nlohmann::json;

class Setting {
public:
    enum class Kind : uint8_t { Bool, Int, Float, Double, String };

    explicit Setting(Kind kind) : kind(kind) {}

    virtual ~Setting() = default;

    [[nodiscard]] virtual json ToJson() const = 0;

    [[nodiscard]] virtual std::unique_ptr<Setting> clone() const = 0;

    template<typename T>
    [[nodiscard]] static constexpr Kind kindOf() {
        if constexpr (std::is_same_v<T, bool>) return Kind::Bool;
        else if constexpr (std::is_same_v<T, int>) return Kind::Int;
        else if constexpr (std::is_same_v<T, float>) return Kind::Float;
        else if constexpr (std::is_same_v<T, double>) return Kind::Double;
        else {
            static_assert(std::is_same_v<T, std::string>, "A setting is a bool, an int, a float, a double or a string");
            return Kind::String;
        }
    }

    const Kind kind;
};

template<typename T>
class SettingType : public Setting {
public:
    SettingType(std::string name, T defaultValue)
        : Setting(kindOf<T>()), name(std::move(name)), value(std::move(defaultValue)) {
    }

    [[nodiscard]] json ToJson() const override {
        return value;
    }

    [[nodiscard]] std::unique_ptr<Setting> clone() const override {
        return std::make_unique<SettingType<T> >(name, value);
    }

    std::string name;
    T value;
};

/// The name of a setting, ready to be looked up. Settings are read hundreds of times per frame, so no string is built
/// for that, and the hash of the names written in the code is computed by the compiler.
class SettingName {
public:
    template<size_t size>
    consteval SettingName(const char (&text)[size]) : SettingName(std::string_view(text, size - 1), {}) {}

    template<typename Text> requires (!std::is_array_v<Text> && std::convertible_to<const Text &, std::string_view>)
    constexpr SettingName(const Text &text) : SettingName(std::string_view(text), {}) {}

    /// The name made of these two parts, such as "text" and "Opacity".
    constexpr SettingName(std::string_view start, std::string_view end) : start(start), end(end), hash(hashOf(end, hashOf(start))) {}

    [[nodiscard]] std::string str() const { return std::string(start).append(end); }

    [[nodiscard]] bool operator==(std::string_view text) const noexcept {
        return text.size() == start.size() + end.size() && text.starts_with(start) && text.ends_with(end);
    }

    /// FNV-1a. The second parameter is the hash of what comes before the text.
    [[nodiscard]] static constexpr uint64_t hashOf(std::string_view text, uint64_t hash = 0xcbf29ce484222325) noexcept {
        for (const char c: text) hash = (hash ^ static_cast<unsigned char>(c)) * 0x100000001b3;
        return hash;
    }

    std::string_view start;
    std::string_view end;
    uint64_t hash;
};

class Settings {
    struct NameHash {
        using is_transparent = void;

        [[nodiscard]] size_t operator()(const std::string &name) const noexcept { return SettingName::hashOf(name); }
        [[nodiscard]] size_t operator()(const SettingName &name) const noexcept { return name.hash; }
    };

    struct NameEqual {
        using is_transparent = void;

        [[nodiscard]] bool operator()(const std::string &a, const std::string &b) const noexcept { return a == b; }
        [[nodiscard]] bool operator()(const std::string &a, const SettingName &b) const noexcept { return b == a; }
        [[nodiscard]] bool operator()(const SettingName &a, const std::string &b) const noexcept { return a == b; }
    };

    using Map = std::unordered_map<std::string, std::unique_ptr<Setting>, NameHash, NameEqual>;

public:
    /// Does nothing when a setting of this type already has this name.
    template<typename T>
    void addSetting(const std::string &name, const T &defaultValue) {
        if (getSettingByName<T>(name) == nullptr)
            settings[name] = std::make_unique<SettingType<T> >(name, defaultValue);
    }

    void deleteSetting(const std::string &name) {
        if (settings.erase(name) == 0) Logger::error("Setting not found: {}", name);
    }

    void reset() {
        settings.clear();
    }

    void copyFrom(const Settings &from) {
        for (const auto &[name, setting]: from.settings) {
            settings[name] = setting->clone();
        }
    }

    /// Returns nullptr when there is no such setting, or when its value cannot be read as a T.
    template<typename T>
    SettingType<T> *getSettingByName(const SettingName &name) {
        const auto it = settings.find(name);
        if (it == settings.end()) return nullptr;

        // The type found in a file depends on how the number was written: 10 is an int, 10.0 is a float.
        if (it->second->kind != Setting::kindOf<T>()) [[unlikely]]
            if (!convertTo<T>(it->first, it->second)) return nullptr;

        return static_cast<SettingType<T> *>(it->second.get());
    }

    template<typename FromType, typename ToType>
    void changeType(const std::string &name) {
        const auto it = settings.find(name);
        if (it != settings.end() && it->second->kind == Setting::kindOf<FromType>()) convertTo<ToType>(name, it->second);
    }

    void renameSetting(const std::string &oldName, const std::string &newName, bool clickguiColor = false) {
        if (clickguiColor) {
            renameSetting(oldName, "o_" + oldName, oldName + "_rgb", newName);
            return;
        }
        if (settings.contains(newName)) return;

        if (auto node = settings.extract(oldName)) {
            node.key() = newName;
            settings.insert(std::move(node));
        }
    }

    void renameSetting(const std::string &oldCol, const std::string &oldOpacity, const std::string &oldRGB,
                       const std::string &newName) {
        renameSetting(oldCol, newName + "Col");
        renameSetting(oldOpacity, newName + "Opacity");
        renameSetting(oldRGB, newName + "RGB");
    }

    /// Never returns nullptr.
    template<typename T>
    SettingType<T> *getOrAddSettingByName(const std::string &name, const T &defaultValue) {
        addSetting(name, defaultValue);
        return getSettingByName<T>(name);
    }

    template<typename T>
    void setValue(const SettingName &name, const T &value) {
        if (auto setting = getSettingByName<T>(name)) setting->value = value;
    }

    [[nodiscard]] json ToJsonObject() const {
        json jsonData = json::object();
        for (const auto &[name, setting]: settings) jsonData[name] = setting->ToJson();
        return jsonData;
    }

    [[nodiscard]] std::string ToJson() const {
        return ToJsonObject().dump(4);
    }

    /// Adds the settings of the file to the current ones.
    /// old: file written by a version that stored a list of names and values. It never replaces a current setting.
    void AppendFromJson(const std::string &jsonString, bool old = false) {
        Map loaded;
        if (!parse(jsonString, old, loaded)) return;

        for (auto &[name, setting]: loaded) {
            if (old) settings.try_emplace(name, std::move(setting));
            else settings[name] = std::move(setting);
        }
    }

    /// Replaces all the settings by those of the file, unless it cannot be read.
    void FromJson(const std::string &jsonString, bool old = false) {
        Map loaded;
        if (parse(jsonString, old, loaded)) settings = std::move(loaded);
    }

    Map settings;

private:
    [[nodiscard]] static std::unique_ptr<Setting> makeSetting(const std::string &name, const json &value) {
        if (value.is_boolean()) return std::make_unique<SettingType<bool> >(name, value.get<bool>());
        if (value.is_number_integer()) return std::make_unique<SettingType<int> >(name, value.get<int>());
        if (value.is_number_float()) return std::make_unique<SettingType<float> >(name, value.get<float>());
        if (value.is_string()) return std::make_unique<SettingType<std::string> >(name, value.get<std::string>());

        Logger::warn("Unsupported value type for setting '{}'", name);
        return nullptr;
    }

    static bool parse(const std::string &jsonString, bool old, Map &result) {
        if (jsonString.empty()) {
            Logger::error("JSON string is empty");
            return false;
        }

        try {
            const json jsonData = json::parse(jsonString);
            if (!old && !jsonData.is_object()) return false;

            const auto add = [&result](const std::string &name, const json &value) {
                if (auto setting = makeSetting(name, value)) result[name] = std::move(setting);
            };
            if (old) for (const auto &item: jsonData) add(item.at("name").get<std::string>(), item.at("value"));
            else for (const auto &[name, value]: jsonData.items()) add(name, value);
            return true;
        } catch (const json::exception &e) {
            Logger::error("An error occurred while parsing settings: {}", e.what());
            return false;
        }
    }

    /// Replaces a number or a boolean by the same value in another type. Returns false when there is no such value.
    template<typename T>
    static bool convertTo(const std::string &name, std::unique_ptr<Setting> &setting) {
        if constexpr (std::is_same_v<T, std::string>) return false;
        else {
            double number;
            switch (setting->kind) {
                case Setting::Kind::Bool: number = static_cast<SettingType<bool> *>(setting.get())->value; break;
                case Setting::Kind::Int: number = static_cast<SettingType<int> *>(setting.get())->value; break;
                case Setting::Kind::Float: number = static_cast<SettingType<float> *>(setting.get())->value; break;
                case Setting::Kind::Double: number = static_cast<SettingType<double> *>(setting.get())->value; break;
                default: return false;
            }
            setting = std::make_unique<SettingType<T> >(name, static_cast<T>(number));
            return true;
        }
    }
};
