#include "Game.hpp"

#include <algorithm>
#include <cwctype>
#include <memory>

#include <aclapi.h>
#include <sddl.h>
#include <shellapi.h>
#include <tlhelp32.h>

namespace {
    constexpr const wchar_t* gameProcess = L"Minecraft.Windows.exe";
    constexpr const wchar_t* gameWindowClass = L"Bedrock";    // Windows version (GDK)
    constexpr const wchar_t* storeWindowClass = L"Windows.UI.Core.CoreWindow"; // Older Store versions (UWP)

    struct HandleCloser {
        using pointer = HANDLE;
        void operator()(const HANDLE handle) const {
            if (handle != nullptr && handle != INVALID_HANDLE_VALUE) CloseHandle(handle);
        }
    };
    using Handle = std::unique_ptr<void, HandleCloser>;

    bool isValid(const Handle& handle) { return handle != nullptr && handle.get() != INVALID_HANDLE_VALUE; }

    DWORD findProcess() {
        const Handle snapshot(CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0));
        PROCESSENTRY32W process{.dwSize = sizeof(process)};
        if (!isValid(snapshot) || !Process32FirstW(snapshot.get(), &process)) return 0;
        do {
            if (_wcsicmp(process.szExeFile, gameProcess) == 0) return process.th32ProcessID;
        } while (Process32NextW(snapshot.get(), &process));
        return 0;
    }

    /// The window that the game draws in. It appears once the game has started for good.
    bool hasWindow(DWORD process) {
        struct Search {
            DWORD process;
            bool found;
        } search{process, false};

        const auto check = [](const HWND window, const LPARAM parameter) -> BOOL {
            auto& search = *reinterpret_cast<Search*>(parameter);
            DWORD owner = 0;
            GetWindowThreadProcessId(window, &owner);
            if (owner != search.process || !IsWindowVisible(window)) return TRUE;

            wchar_t name[64]{};
            GetClassNameW(window, name, static_cast<int>(std::size(name)));
            search.found = wcscmp(name, gameWindowClass) == 0 || wcscmp(name, storeWindowClass) == 0;
            return !search.found;
        };
        EnumWindows(check, reinterpret_cast<LPARAM>(&search));
        if (search.found) return true;

        // The window of a Store application belongs to a host process, with the one of the application inside
        for (HWND frame = nullptr; (frame = FindWindowExW(nullptr, frame, L"ApplicationFrameWindow", nullptr)) != nullptr;) {
            DWORD owner = 0;
            if (const HWND inside = FindWindowExW(frame, nullptr, storeWindowClass, nullptr)) GetWindowThreadProcessId(inside, &owner);
            if (owner == process) return true;
        }
        return false;
    }

    enum class Modules { None, Rekaclient, Other, Unreadable };

    Modules findClients(DWORD process) {
        // The list changes while the game loads its libraries: Windows then asks to try again
        Handle snapshot;
        for (int attempt = 0; attempt < 10; attempt++) {
            snapshot.reset(CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, process));
            if (isValid(snapshot) || GetLastError() != ERROR_BAD_LENGTH) break;
        }
        MODULEENTRY32W module{.dwSize = sizeof(module)};
        if (!isValid(snapshot) || !Module32FirstW(snapshot.get(), &module)) return Modules::Unreadable;

        Modules result = Modules::None;
        do {
            std::wstring name = module.szModule;
            std::ranges::transform(name, name.begin(), std::towlower);
            if (name.starts_with(L"rekaclient")) return Modules::Rekaclient;
            if (name.contains(L"flarial") || name.contains(L"latite") || name.contains(L"onix")) result = Modules::Other;
        } while (Module32NextW(snapshot.get(), &module));
        return result;
    }

    /// The older Store versions run in a sandbox, which only reads the files that allow it.
    void allowSandboxedApps(const std::filesystem::path& file) {
        PSECURITY_DESCRIPTOR descriptor = nullptr;
        PACL oldList = nullptr;
        if (GetNamedSecurityInfoW(file.c_str(), SE_FILE_OBJECT, DACL_SECURITY_INFORMATION, nullptr, nullptr, &oldList, nullptr, &descriptor) != ERROR_SUCCESS) return;

        PSID allPackages = nullptr;
        if (ConvertStringSidToSidW(L"S-1-15-2-1", &allPackages)) {
            EXPLICIT_ACCESSW access{};
            access.grfAccessPermissions = GENERIC_READ | GENERIC_EXECUTE;
            access.grfAccessMode = GRANT_ACCESS;
            access.grfInheritance = NO_INHERITANCE;
            access.Trustee.TrusteeForm = TRUSTEE_IS_SID;
            access.Trustee.TrusteeType = TRUSTEE_IS_WELL_KNOWN_GROUP;
            access.Trustee.ptstrName = static_cast<LPWSTR>(allPackages);

            PACL newList = nullptr;
            if (SetEntriesInAclW(1, &access, oldList, &newList) == ERROR_SUCCESS) {
                SetNamedSecurityInfoW(const_cast<LPWSTR>(file.c_str()), SE_FILE_OBJECT, DACL_SECURITY_INFORMATION, nullptr, nullptr, newList, nullptr);
                LocalFree(newList);
            }
            LocalFree(allPackages);
        }
        LocalFree(descriptor);
    }

    bool isSandboxed(HANDLE process) {
        HANDLE token = nullptr;
        if (!OpenProcessToken(process, TOKEN_QUERY, &token)) return false;
        const Handle owner(token);

        DWORD value = 0;
        DWORD size = sizeof(value);
        return GetTokenInformation(token, TokenIsAppContainer, &value, sizeof(value), &size) && value != 0;
    }

    std::wstring describeError(const wchar_t* step) {
        const DWORD error = GetLastError();
        wchar_t text[256]{};
        FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, error, 0, text, static_cast<DWORD>(std::size(text)), nullptr);
        std::wstring message = std::wstring(step) + L" (" + std::to_wstring(error) + L"): " + text;
        while (!message.empty() && std::iswspace(message.back())) message.pop_back();
        return message;
    }
}

Game::State Game::getState() {
    const DWORD process = findProcess();
    if (process == 0) return State::Closed;

    switch (findClients(process)) {
        case Modules::Rekaclient: return State::ClientInside;
        case Modules::Other: return State::OtherClient;
        case Modules::Unreadable: return hasWindow(process) ? State::NoAccess : State::Starting;
        default: return hasWindow(process) ? State::Ready : State::Starting;
    }
}

bool Game::start() {
    return reinterpret_cast<INT_PTR>(ShellExecuteW(nullptr, L"open", L"minecraft:", nullptr, nullptr, SW_SHOWNORMAL)) > 32;
}

std::optional<std::wstring> Game::inject(const std::filesystem::path& library) {
    constexpr DWORD rights = PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION | PROCESS_VM_OPERATION | PROCESS_VM_READ | PROCESS_VM_WRITE;
    const Handle process(OpenProcess(rights, FALSE, findProcess()));
    if (!isValid(process)) return describeError(L"OpenProcess");
    if (isSandboxed(process.get())) allowSandboxedApps(library);

    // The game loads the library itself: it only needs its path, in its own memory
    const std::wstring path = library.wstring();
    const SIZE_T size = (path.size() + 1) * sizeof(wchar_t);
    void* remotePath = VirtualAllocEx(process.get(), nullptr, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (remotePath == nullptr) return describeError(L"VirtualAllocEx");

    std::optional<std::wstring> error;
    if (!WriteProcessMemory(process.get(), remotePath, path.c_str(), size, nullptr)) {
        error = describeError(L"WriteProcessMemory");
    } else {
        // Windows puts this library at the same address in every process
        const auto loadLibrary = reinterpret_cast<LPTHREAD_START_ROUTINE>(GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "LoadLibraryW"));
        const Handle thread(CreateRemoteThread(process.get(), nullptr, 0, loadLibrary, remotePath, 0, nullptr));
        if (!isValid(thread)) {
            error = describeError(L"CreateRemoteThread");
        } else if (WaitForSingleObject(thread.get(), 30'000) != WAIT_OBJECT_0) {
            return L"LoadLibrary: no answer"; // It may still read the path
        } else {
            DWORD module = 0;
            GetExitCodeThread(thread.get(), &module);
            if (module == 0) error = L"LoadLibrary: refused";
        }
    }
    VirtualFreeEx(process.get(), remotePath, 0, MEM_RELEASE);
    return error;
}
