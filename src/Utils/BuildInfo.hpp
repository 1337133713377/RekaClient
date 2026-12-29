#pragma once

/// What identifies this build of the client. CMake gives the values.
namespace BuildInfo {
    extern const char* const version;
    extern const char* const commit;
    extern const char* const date;
}
