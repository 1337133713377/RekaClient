#include "SehGuard.hpp"

#include <Windows.h>
#include <cstdint>
#include <format>

namespace {
    struct FaultInfo {
        uintptr_t instruction = 0;
        uintptr_t target = 0;
        ULONG_PTR access = 0;
        DWORD code = 0;
    };

    thread_local int guardDepth = 0;
    thread_local FaultInfo fault;

    int filterFault(EXCEPTION_POINTERS* info) noexcept {
        const EXCEPTION_RECORD* record = info->ExceptionRecord;

        switch (record->ExceptionCode) {
            case EXCEPTION_ACCESS_VIOLATION:
            case EXCEPTION_IN_PAGE_ERROR:
            case EXCEPTION_ILLEGAL_INSTRUCTION:
            case EXCEPTION_PRIV_INSTRUCTION:
            case EXCEPTION_DATATYPE_MISALIGNMENT:
            case EXCEPTION_INT_DIVIDE_BY_ZERO:
                break;
            default:
                // C++ exceptions, breakpoints and stack overflows are not ours to swallow.
                return EXCEPTION_CONTINUE_SEARCH;
        }

        fault.code = record->ExceptionCode;
        fault.instruction = reinterpret_cast<uintptr_t>(record->ExceptionAddress);
        fault.access = record->NumberParameters > 0 ? record->ExceptionInformation[0] : 0;
        fault.target = record->NumberParameters > 1 ? record->ExceptionInformation[1] : 0;
        return EXCEPTION_EXECUTE_HANDLER;
    }
}

bool SehGuard::run(Function function, void* context) noexcept {
    bool completed = true;
    ++guardDepth;

    __try {
        function(context);
    } __except (filterFault(GetExceptionInformation())) {
        completed = false;
    }

    --guardDepth;
    return completed;
}

bool SehGuard::isActive() noexcept {
    return guardDepth > 0;
}

std::string SehGuard::lastFault() {
    const char* access = fault.access == 1 ? "writing" : fault.access == 8 ? "executing" : "reading";
    return std::format("code {:#x} at {} {} {:#x}", fault.code, describeAddress(fault.instruction), access, fault.target);
}

std::string SehGuard::describeAddress(const uintptr_t address) {
    HMODULE module = nullptr;
    char path[MAX_PATH] = "";
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(address), &module))
        GetModuleFileNameA(module, path, MAX_PATH);

    std::string name = path;
    if (const auto slash = name.find_last_of('\\'); slash != std::string::npos) name.erase(0, slash + 1);
    if (name.empty()) return std::format("{:#x}", address);
    return std::format("{}+{:#x}", name, address - reinterpret_cast<uintptr_t>(module));
}
