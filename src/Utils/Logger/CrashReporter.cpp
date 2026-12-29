#include "CrashReporter.hpp"

#include <atomic>
#include <csignal>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include <windows.h>

#include <fmt/format.h>

#include <Client/Client.hpp>
#include <Client/Hook/Hooks/Render/DirectX/DXGI/SwapchainHook.hpp>
#include <Client/Module/Manager.hpp>
#include <SDK/SDK.hpp>
#include <Utils/BuildInfo.hpp>
#include <Utils/GameSupport.hpp>
#include <Utils/SehGuard.hpp>
#include <Utils/Utils.hpp>

namespace {
    constexpr DWORD heapCorruption = 0xC0000374; // Its name is only defined for drivers

    /// Everything known about the crash. Not on the stack, which may be full at that moment.
    struct Crash {
        std::string reason;
        CONTEXT context{};
        DWORD thread = 0;
    };

    Crash crash;
    std::atomic_flag alreadyCrashed;
    std::atomic<bool> stopping{false};
    std::filesystem::path reportFolder;

    // Not a std::thread: the game can close without stopping the client, and one that is still running when it is
    // destroyed ends the program with an error.
    HANDLE writer = nullptr;
    HANDLE wakeWriter = nullptr;
    HANDLE reportWritten = nullptr;

    PVOID vectoredHandler = nullptr;
    LPTOP_LEVEL_EXCEPTION_FILTER previousFilter = nullptr;

    const char* nameOf(const DWORD code) {
        switch (code) {
            case EXCEPTION_ACCESS_VIOLATION: return "memory access violation";
            case EXCEPTION_STACK_OVERFLOW: return "stack overflow";
            case EXCEPTION_ILLEGAL_INSTRUCTION: return "illegal instruction";
            case EXCEPTION_INT_DIVIDE_BY_ZERO: return "division by zero";
            case EXCEPTION_IN_PAGE_ERROR: return "memory that could not be read from the disk";
            case heapCorruption: return "memory heap corruption";
            case 0xE06D7363: return "unhandled C++ error";
            default: return "exception";
        }
    }

    std::string describe(const EXCEPTION_RECORD& record) {
        std::string text = fmt::format("{} ({:#x}) at {}", nameOf(record.ExceptionCode), record.ExceptionCode,
                                       SehGuard::describeAddress(reinterpret_cast<uintptr_t>(record.ExceptionAddress)));
        if (record.ExceptionCode == EXCEPTION_ACCESS_VIOLATION && record.NumberParameters >= 2) {
            const ULONG_PTR access = record.ExceptionInformation[0];
            text += fmt::format(", {} {:#x}", access == 1 ? "writing" : access == 8 ? "executing" : "reading",
                                record.ExceptionInformation[1]);
        }
        return text;
    }

    /// The addresses of the functions that were running, starting with the last one called.
    std::vector<uintptr_t> readCalls(CONTEXT context) {
        std::vector<uintptr_t> calls;
        while (context.Rip != 0 && calls.size() < 64) {
            calls.push_back(context.Rip);

            DWORD64 imageBase = 0;
            if (auto* function = RtlLookupFunctionEntry(context.Rip, &imageBase, nullptr)) {
                void* handlerData = nullptr;
                DWORD64 frame = 0;
                RtlVirtualUnwind(UNW_FLAG_NHANDLER, imageBase, context.Rip, function, &context, &handlerData, &frame,
                                 nullptr);
            } else { // A small function that does not use the stack: it is on the return address
                context.Rip = *reinterpret_cast<const DWORD64*>(context.Rsp);
                context.Rsp += sizeof(DWORD64);
            }
        }
        return calls;
    }

    void writeSummary(std::ostream& report) {
        report << "Client: " << BuildInfo::version << " (" << BuildInfo::commit << ")\n"
               << "Game: " << Client::version << ", support level: " << GameSupport::levelName() << '\n'
               << "Screen: " << SDK::getCurrentScreen() << '\n'
               << "Display: DirectX " << (SwapchainHook::isDX12 ? "12" : "11") << ", " << MC::GPU << "\n\n"
               << "Reason: " << crash.reason << "\nThread: " << crash.thread << "\n\n";
    }

    void writeCalls(std::ostream& report) {
        report << "Functions that were running:\n";
        for (const uintptr_t address : readCalls(crash.context)) report << "  " << SehGuard::describeAddress(address) << '\n';

        const CONTEXT& c = crash.context;
        report << fmt::format("\nRegisters:\n  rax {:016x}  rbx {:016x}  rcx {:016x}  rdx {:016x}\n"
                              "  rsi {:016x}  rdi {:016x}  rbp {:016x}  rsp {:016x}\n"
                              "  r8  {:016x}  r9  {:016x}  r10 {:016x}  r11 {:016x}\n"
                              "  r12 {:016x}  r13 {:016x}  r14 {:016x}  r15 {:016x}\n",
                              c.Rax, c.Rbx, c.Rcx, c.Rdx, c.Rsi, c.Rdi, c.Rbp, c.Rsp, c.R8, c.R9, c.R10, c.R11, c.R12,
                              c.R13, c.R14, c.R15);
    }

    void writeModules(std::ostream& report) {
        report << "\nModules turned on:\n";
        for (const auto& [name, module] : ModuleManager::moduleMap)
            if (module && module->isEnabled()) report << "  " << module->name << '\n';
    }

    void writeReport() {
        SYSTEMTIME time;
        GetLocalTime(&time);
        const std::string name =
            fmt::format("crash_{:04}-{:02}-{:02}_{:02}-{:02}-{:02}.txt", time.wYear, time.wMonth, time.wDay, time.wHour,
                        time.wMinute, time.wSecond);
        std::ofstream report(reportFolder / name);

        // Reading a damaged game can fail as well. What has already been written is kept.
        using Section = void (*)(std::ostream&);
        for (const Section section : {&writeSummary, &writeCalls, &writeModules}) {
            std::pair arguments(section, &report);
            const bool complete = SehGuard::run(
                [](void* pointer) {
                    const auto& [write, output] = *static_cast<decltype(arguments)*>(pointer);
                    try {
                        write(*output);
                    } catch (const std::exception& error) {
                        *output << "\n(" << error.what() << ")\n";
                    }
                },
                &arguments);
            if (!complete) report << "\n(unreadable: " << SehGuard::lastFault() << ")\n";
            report.flush();
        }
    }

    void onCrash(std::string reason, const CONTEXT* context) {
        if (alreadyCrashed.test_and_set()) return;

        crash.reason = std::move(reason);
        crash.thread = GetCurrentThreadId();
        if (context) crash.context = *context;
        else RtlCaptureContext(&crash.context);

        // Written by another thread, because this one may not have any stack left.
        SetEvent(wakeWriter);
        // While the game closes, Windows has already ended that thread: do not wait for it then.
        const HANDLE ends[] = {reportWritten, writer};
        WaitForMultipleObjects(2, ends, FALSE, 10'000);
    }

    LONG WINAPI onUnhandledException(EXCEPTION_POINTERS* info) {
        onCrash(describe(*info->ExceptionRecord), info->ContextRecord);
        return previousFilter ? previousFilter(info) : EXCEPTION_CONTINUE_SEARCH;
    }

    /// Windows ends the program right after this one, without giving anybody else a chance.
    LONG CALLBACK onAnyException(EXCEPTION_POINTERS* info) {
        if (info->ExceptionRecord->ExceptionCode == heapCorruption)
            onCrash(describe(*info->ExceptionRecord), info->ContextRecord);
        return EXCEPTION_CONTINUE_SEARCH;
    }

    /// Reached by every C++ error that nobody handles in the code of the client.
    void onAbort(int) {
        std::string reason = "the client gave up";
        try {
            if (const auto error = std::current_exception()) std::rethrow_exception(error);
        } catch (const std::exception& error) {
            reason += std::string(": ") + error.what();
        } catch (...) {
            reason += ": unknown C++ error";
        }
        onCrash(std::move(reason), nullptr);
    }

    DWORD WINAPI waitForCrash(void*) {
        WaitForSingleObject(wakeWriter, INFINITE);
        if (stopping) return 0;
        writeReport();
        SetEvent(reportWritten);
        return 0;
    }

    void onInvalidParameter(const wchar_t*, const wchar_t*, const wchar_t*, unsigned int, uintptr_t) {
        onCrash("the client gave an invalid value to a standard function", nullptr);
        std::abort();
    }
}

void CrashReporter::start() {
    if (writer) return;

    reportFolder = Utils::getLogsPath();
    wakeWriter = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    reportWritten = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!wakeWriter || !reportWritten) return;

    writer = CreateThread(nullptr, 0, &waitForCrash, nullptr, 0, nullptr);
    if (!writer) return;

    previousFilter = SetUnhandledExceptionFilter(&onUnhandledException);
    vectoredHandler = AddVectoredExceptionHandler(0, &onAnyException);
    std::signal(SIGABRT, &onAbort);
    _set_invalid_parameter_handler(&onInvalidParameter);
}

void CrashReporter::stop() {
    if (!writer) return;

    // If the game installed another handler in the meantime, that one stays.
    if (const auto current = SetUnhandledExceptionFilter(previousFilter); current != &onUnhandledException)
        SetUnhandledExceptionFilter(current);
    RemoveVectoredExceptionHandler(vectoredHandler);
    std::signal(SIGABRT, SIG_DFL);
    _set_invalid_parameter_handler(nullptr);

    stopping = true;
    SetEvent(wakeWriter);
    WaitForSingleObject(writer, INFINITE);
    for (const HANDLE handle : {writer, wakeWriter, reportWritten}) CloseHandle(handle);
    writer = nullptr;
}
