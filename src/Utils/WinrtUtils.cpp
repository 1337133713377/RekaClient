#include "WinrtUtils.hpp"

#include <sstream>
#include <thread>
#include <vector>

#include <windows.h>
#include <shobjidl.h>

#include <winrt/base.h>
#include <winrt/Windows.ApplicationModel.Core.h>
#include <winrt/Windows.ApplicationModel.DataTransfer.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Storage.Pickers.h>
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.System.h>

#include <Utils/BackgroundTasks.hpp>
#include <Utils/Logger/Logger.hpp>
#include <Utils/PlatformUtils.hpp>

using OnImported = std::function<void(const std::string&)>;

namespace {
    Version readGameVersion() {
        wchar_t path[MAX_PATH];
        GetModuleFileNameW(nullptr, path, MAX_PATH);

        std::vector<char> data(GetFileVersionInfoSizeW(path, nullptr));
        VS_FIXEDFILEINFO* info = nullptr;
        UINT length = 0;
        if (data.empty() || !GetFileVersionInfoW(path, 0, static_cast<DWORD>(data.size()), data.data())
            || !VerQueryValueW(data.data(), L"\\", reinterpret_cast<void**>(&info), &length)) return {};

        return {HIWORD(info->dwFileVersionMS), LOWORD(info->dwFileVersionMS), HIWORD(info->dwFileVersionLS), {}};
    }

    /// Shows the dialog of Windows and returns the files that the player chose.
    std::vector<std::filesystem::path> askForFiles(const std::wstring& extension) {
        const auto dialog = winrt::create_instance<IFileOpenDialog>(__uuidof(FileOpenDialog));
        const std::wstring pattern = extension == L"*" ? extension : L"*" + extension;
        const COMDLG_FILTERSPEC filter{pattern.c_str(), pattern.c_str()};
        dialog->SetFileTypes(1, &filter);
        // Without the last flag, the dialog changes the current folder of the whole game
        dialog->SetOptions(FOS_FORCEFILESYSTEM | FOS_FILEMUSTEXIST | FOS_ALLOWMULTISELECT | FOS_NOCHANGEDIR);
        if (dialog->Show(nullptr) != S_OK) return {}; // Cancelled

        winrt::com_ptr<IShellItemArray> items;
        DWORD count = 0;
        winrt::check_hresult(dialog->GetResults(items.put()));
        winrt::check_hresult(items->GetCount(&count));

        std::vector<std::filesystem::path> files;
        for (DWORD i = 0; i < count; i++) {
            winrt::com_ptr<IShellItem> item;
            wchar_t* path = nullptr;
            if (FAILED(items->GetItemAt(i, item.put())) || FAILED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) continue;
            files.emplace_back(path);
            CoTaskMemFree(path);
        }
        return files;
    }

    /// "name.json", or the first free name of "name-2.json", "name-3.json"…
    std::filesystem::path findFreeName(const std::filesystem::path& file) {
        std::filesystem::path candidate = file;
        for (int number = 2; std::filesystem::exists(candidate); number++) {
            candidate = file.parent_path() / (file.stem().native() + L"-" + std::to_wstring(number) + file.extension().native());
        }
        return candidate;
    }

    void importWithDialog(const std::wstring& extension, const std::filesystem::path& folder, bool overwrite, const OnImported& onImported) {
        winrt::init_apartment(winrt::apartment_type::single_threaded);
        try {
            for (const std::filesystem::path& file : askForFiles(extension)) {
                std::filesystem::path copy = folder / file.filename();
                if (!overwrite) copy = findFreeName(copy);

                std::filesystem::copy_file(file, copy, std::filesystem::copy_options::overwrite_existing);
                onImported(winrt::to_string(copy.filename().native()));
            }
        } catch (const winrt::hresult_error& e) {
            LOG_ERROR("Failed to choose files: {}", winrt::to_string(e.message()));
        } catch (const std::exception& e) {
            LOG_ERROR("Failed to import files: {}", e.what());
        }
        winrt::uninit_apartment();
    }

    winrt::fire_and_forget importWithPicker(std::wstring extension, std::filesystem::path folder, bool overwrite, OnImported onImported) {
        using namespace winrt::Windows::Storage;
        try {
            Pickers::FileOpenPicker picker;
            picker.SuggestedStartLocation(Pickers::PickerLocationId::Downloads);
            picker.FileTypeFilter().Append(extension);

            const auto files = co_await picker.PickMultipleFilesAsync();
            const StorageFolder target = co_await StorageFolder::GetFolderFromPathAsync(folder.c_str());
            for (const StorageFile& file : files) {
                const auto option = overwrite ? NameCollisionOption::ReplaceExisting : NameCollisionOption::GenerateUniqueName;
                const StorageFile copy = co_await file.CopyAsync(target, file.Name(), option);
                onImported(winrt::to_string(copy.Name()));
            }
        } catch (const winrt::hresult_error& e) {
            LOG_ERROR("Failed to import files: {}", winrt::to_string(e.message()));
        }
    }

    winrt::Windows::System::DispatcherQueue interfaceThread() {
        return winrt::Windows::ApplicationModel::Core::CoreApplication::MainView().CoreWindow().DispatcherQueue();
    }
}

Version WinrtUtils::impl::getGameVersion() {
    static const Version version = readGameVersion();
    return version;
}

std::string WinrtUtils::impl::toRawString(const Version& version) {
    if (!version.error.empty()) return version.error;
    return fmt::format("{}.{}.{}", version.major, version.minor, version.build);
}

std::string WinrtUtils::getFormattedVersion() {
    const Version version = impl::getGameVersion();
    std::string build = std::to_string(version.build);

    // The number of the revision used to follow the one of the build
    if (build.length() == 3) build.resize(1);
    else if (build.length() > 3) build.resize(3);
    return fmt::format("{}.{}.{}", version.major, version.minor, build);
}

void WinrtUtils::importFiles(const std::wstring& extension, const std::filesystem::path& folder, bool overwrite, const OnImported& onImported) {
    std::error_code error;
    std::filesystem::create_directories(folder, error);

    if (PlatformUtils::isUWP()) {
        importWithPicker(extension, folder, overwrite, onImported);
        return;
    }

    // The game must go on while the dialog is open. It gets a thread of its own because of what it asks from COM.
    BackgroundTasks::run([=] { std::thread([&] { importWithDialog(extension, folder, overwrite, onImported); }).join(); });
}

void WinrtUtils::launchURI(const std::string& uri) {
    interfaceThread().TryEnqueue([uri] {
        winrt::Windows::System::Launcher::LaunchUriAsync(winrt::Windows::Foundation::Uri(winrt::to_hstring(uri)));
    });
}

void WinrtUtils::openFolder(const std::filesystem::path& folder) {
    interfaceThread().TryEnqueue([folder] { winrt::Windows::System::Launcher::LaunchFolderPathAsync(folder.c_str()); });
}

void WinrtUtils::setClipboard(const std::string& text) {
    interfaceThread().TryEnqueue([text] {
        winrt::Windows::ApplicationModel::DataTransfer::DataPackage content;
        content.SetText(winrt::to_hstring(text));
        winrt::Windows::ApplicationModel::DataTransfer::Clipboard::SetContent(content);
    });
}

std::string WinrtUtils::getClipboard() {
    using namespace winrt::Windows::ApplicationModel::DataTransfer;
    try {
        const DataPackageView content = Clipboard::GetContent();
        if (content.Contains(StandardDataFormats::Text())) return winrt::to_string(content.GetTextAsync().get());
    } catch (const winrt::hresult_error& e) {
        LOG_ERROR("Failed to read the clipboard: {}", winrt::to_string(e.message()));
    }
    return "";
}
