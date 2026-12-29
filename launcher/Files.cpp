#include "Files.hpp"

#include <cstdint>
#include <format>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <system_error>

#include <windows.h>
#include <shlobj.h>

#include "resource.h"

namespace {
    std::filesystem::path knownFolder(const KNOWNFOLDERID& id) {
        wchar_t* path = nullptr;
        const HRESULT result = SHGetKnownFolderPath(id, KF_FLAG_DEFAULT, nullptr, &path);
        const std::filesystem::path folder = SUCCEEDED(result) ? path : L"";
        CoTaskMemFree(path);
        if (folder.empty()) throw std::system_error(result, std::system_category());
        return folder;
    }

    std::string_view embeddedClient() {
        const HRSRC resource = FindResourceW(nullptr, MAKEINTRESOURCEW(IDR_CLIENT), RT_RCDATA);
        const HGLOBAL data = resource ? LoadResource(nullptr, resource) : nullptr;
        if (data == nullptr) throw std::runtime_error("The client is missing from the launcher");
        return {static_cast<const char*>(LockResource(data)), SizeofResource(nullptr, resource)};
    }

    /// FNV-1a: only there to give each version of the client its own name.
    uint64_t hash(const std::string_view content) {
        uint64_t value = 0xcbf29ce484222325;
        for (const char c : content) value = (value ^ static_cast<unsigned char>(c)) * 0x100000001b3;
        return value;
    }
}

std::filesystem::path Files::localAppData() { return knownFolder(FOLDERID_LocalAppData); }
std::filesystem::path Files::roamingAppData() { return knownFolder(FOLDERID_RoamingAppData); }
std::filesystem::path Files::dataFolder() { return localAppData() / L"Rekaclient"; }

std::string Files::read(const std::filesystem::path& file) {
    std::ifstream input(file, std::ios::binary);
    if (!input) throw std::runtime_error("Cannot open " + file.string());
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

void Files::write(const std::filesystem::path& file, const std::string_view content) {
    std::filesystem::create_directories(file.parent_path());
    std::filesystem::path temporary = file;
    temporary += L".tmp";
    {
        std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
        output.write(content.data(), static_cast<std::streamsize>(content.size()));
        output.close();
        if (!output) throw std::runtime_error("Cannot write " + temporary.string());
    }
    std::filesystem::rename(temporary, file); // Replaces the previous one in a single step
}

std::filesystem::path Files::extractClient() {
    const std::string_view client = embeddedClient();
    const std::filesystem::path folder = dataFolder() / L"bin";
    const std::filesystem::path target = folder / std::format(L"Rekaclient-{:016x}.dll", hash(client));

    // The previous versions. The one that a running game still uses cannot be deleted: it will be the next time.
    std::error_code error;
    for (const auto& entry : std::filesystem::directory_iterator(folder, error)) {
        std::error_code ignored;
        if (entry.path() != target) std::filesystem::remove(entry.path(), ignored);
    }

    // Compared as a whole: another program may have changed it
    if (std::filesystem::exists(target, error) && read(target) == client) return target;
    write(target, client);
    return target;
}
