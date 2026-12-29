#pragma once

#include <atomic>
#include <filesystem>
#include <functional>
#include <string>

#include <winrt/Windows.UI.Core.h>

struct Version {
    int major = 0;
    int minor = 0;
    int build = 0;
    std::string error;
};

class WinrtUtils {
public:
    class impl {
    public:
        static Version getGameVersion();
        static std::string toRawString(const Version& version);
    };

    /// The version as the game shows it.
    static std::string getFormattedVersion();

    /// Cursor that the menu wants to show.
    inline static std::atomic<winrt::Windows::UI::Core::CoreCursorType> currentCursorType{winrt::Windows::UI::Core::CoreCursorType::Arrow};
    static void setCursorTypeThreaded(winrt::Windows::UI::Core::CoreCursorType cursor) { currentCursorType = cursor; }

    /// Asks the player for files, then copies them into a folder of the client.
    /// @param extension Such as L".json", or L"*" for any file.
    /// @param overwrite When false, a file that has the name of an existing one gets another name.
    /// @param onImported Called from another thread with the name of each copy.
    static void importFiles(const std::wstring& extension, const std::filesystem::path& folder, bool overwrite,
                            const std::function<void(const std::string& name)>& onImported);

    // For the Universal Windows Platform only, see PlatformUtils
    static void launchURI(const std::string& uri);
    static void openFolder(const std::filesystem::path& folder);
    static void setClipboard(const std::string& text);
    static std::string getClipboard();
};
