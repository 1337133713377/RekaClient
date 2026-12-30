cmake_minimum_required(VERSION 3.24.0)
project(Rekaclient VERSION 1.9.0 LANGUAGES C CXX RC)

# Where the players find the source code of this version, as the license requires
set(CLIENT_SOURCE_URL "https://github.com/1337133713377/RekaClient")

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded") # Part of the client, so that there is nothing else to install

add_compile_options(/bigobj /utf-8 /Zi)
add_link_options(/DEBUG /NODEFAULTLIB:MSVCRTD) # The crash reports need the .pdb file

# The files name their source in the error messages: start at the project folder, so that nothing tells who built it
file(TO_NATIVE_PATH "${CMAKE_SOURCE_DIR}" NATIVE_SOURCE_DIR)
add_compile_options("/d1trimfile:${CMAKE_SOURCE_DIR}" "/d1trimfile:${NATIVE_SOURCE_DIR}")
add_link_options(/PDBALTPATH:%_PDB%)

if (CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_compile_definitions(__DEBUG__)
else ()
    add_compile_definitions(__RELEASE__)
    add_compile_options(/O2 /Ob2 /Oi /Gy /Gw /GF /fp:fast)
    add_link_options(/OPT:REF /OPT:ICF /INCREMENTAL:NO)
endif ()

# ---- Libraries

include(FetchContent)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5) # CMake 4 refuses some of these libraries without it

FetchContent_Declare(
        entt
        GIT_REPOSITORY https://github.com/skypjack/entt.git
        GIT_TAG        303801c23bf116404fc687bdc103a3a696c17d97
)

FetchContent_Declare(
        libhat
        GIT_REPOSITORY https://github.com/BasedInc/libhat.git
        GIT_TAG        d6297514b05fd238f5b46d003325f108c22741e3
)

FetchContent_Declare(
        fmt
        GIT_REPOSITORY https://github.com/fmtlib/fmt.git
        GIT_TAG        12.1.0
)

FetchContent_Declare(
        magic_enum
        GIT_REPOSITORY https://github.com/Neargye/magic_enum.git
        GIT_TAG        7d87efb4a3dddbbe8caa9ca14eff05ede1102ab8
)

FetchContent_Declare(
        LuaBridge
        GIT_REPOSITORY https://github.com/kunitoki/LuaBridge3.git
        GIT_TAG        d6ff443436eeba6ee9840d22d89f8fbdda08580b
)

FetchContent_Declare(
        safetyhook
        GIT_REPOSITORY https://github.com/cursey/safetyhook.git
        GIT_TAG        755a4a08aa7d0d7143331dc854235ebc2d1570f9
)

FetchContent_Declare(
        jsoncpp
        GIT_REPOSITORY https://github.com/EquinoxHouse/jsoncpp.git
        GIT_TAG        3000d0b3ee1a9c3dbe0c37129f3602442c1ccf97
)

set(FMT_MODULE OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(libhat entt fmt magic_enum LuaBridge safetyhook jsoncpp)

# ---- The cosmetics: used by the launcher and by the menu in the game

# The knives that have a 3D model are written as numbers in a source file, to be inside of the programs
file(GLOB KNIFE_FILES CONFIGURE_DEPENDS "cosmetics/models/*.knife")
set(KNIFE_SOURCE "// Made by CMakeLists.txt\n#include <cstddef>\nnamespace Cosmetics {\nstruct KnifeFile { const char* name; const unsigned char* data; size_t size; };\n")
set(KNIFE_LIST "")
foreach (KNIFE_FILE ${KNIFE_FILES})
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${KNIFE_FILE}")
    get_filename_component(KNIFE_NAME "${KNIFE_FILE}" NAME_WE)
    file(READ "${KNIFE_FILE}" KNIFE_BYTES HEX)
    string(REGEX REPLACE "(................................)" "\\1\n" KNIFE_BYTES "${KNIFE_BYTES}")
    string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," KNIFE_BYTES "${KNIFE_BYTES}")
    string(APPEND KNIFE_SOURCE "static const unsigned char ${KNIFE_NAME}[] = {\n${KNIFE_BYTES}};\n")
    string(APPEND KNIFE_LIST "{\"${KNIFE_NAME}\", ${KNIFE_NAME}, sizeof(${KNIFE_NAME})}, ")
endforeach ()
string(APPEND KNIFE_SOURCE "extern const KnifeFile knifeFiles[] = {${KNIFE_LIST}};\nextern const size_t knifeFileCount = sizeof(knifeFiles) / sizeof(KnifeFile);\n}\n")
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/cosmetics/KnifeFiles.cpp" CONTENT "${KNIFE_SOURCE}" @ONLY) # Only written again when it changes

file(GLOB COSMETICS_FILES "cosmetics/*.cpp" "cosmetics/*.hpp")
add_library(Cosmetics STATIC ${COSMETICS_FILES} "${CMAKE_BINARY_DIR}/cosmetics/KnifeFiles.cpp" "lib/miniz/miniz.c")
target_include_directories(Cosmetics PRIVATE "lib")
target_compile_definitions(Cosmetics PRIVATE MINIZ_NO_STDIO MINIZ_NO_TIME MINIZ_NO_ZLIB_COMPATIBLE_NAMES)

# ---- The client: a library that the launcher loads into the game

file(GLOB_RECURSE CLIENT_FILES "src/*.cpp" "src/*.hpp")
file(GLOB CLIENT_LIB_FILES "lib/ImGui/*.cpp" "lib/ImGui/*.h" "lib/kiero/*.cpp" "lib/kiero/*.h")
add_library(Rekaclient SHARED main.cpp ${CLIENT_FILES} ${CLIENT_LIB_FILES} src/Assets/Assets.rc)

target_include_directories(Rekaclient PRIVATE
        "."
        "src"
        "src/Client"
        "src/Client/Module"
        "lib"
        "lib/lua/lua-5.4.7/include"
)

add_subdirectory(lib/lua)
add_subdirectory(lib/freetype) # Adds its headers to the client

target_link_libraries(Rekaclient PRIVATE
        Cosmetics
        EnTT::EnTT fmt::fmt jsoncpp libhat lua_static LuaBridge magic_enum safetyhook
        "${CMAKE_CURRENT_SOURCE_DIR}/lib/curl/libcurl.lib"
        "${CMAKE_CURRENT_SOURCE_DIR}/lib/freetype/libs/freetype.lib" # Contains zlib, which curl needs too
        "${CMAKE_CURRENT_SOURCE_DIR}/lib/minhook/minhook.lib"
        crypt32 normaliz wldap32 ws2_32         # curl
        iphlpapi                                # The network plugin
        d2d1 d3d11 d3d12 dwrite dxgi windowscodecs
        runtimeobject setupapi version
)

target_link_options(Rekaclient PRIVATE /ENTRY:clientEntry) # In main.cpp
target_precompile_headers(Rekaclient PRIVATE "src/PCH.hpp")

set_target_properties(Rekaclient PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/client")
if (NOT CMAKE_BUILD_TYPE STREQUAL "Debug")
    set_target_properties(Rekaclient PROPERTIES UNITY_BUILD ON UNITY_BUILD_BATCH_SIZE 16)
endif ()

# The headers of Windows for the music and for the network do not mix with the ones of the other files
set_source_files_properties(
        src/Client/Module/Modules/Plugins/NowPlaying.cpp
        src/Client/Module/Modules/Plugins/PcPlugins.cpp
        PROPERTIES SKIP_UNITY_BUILD_INCLUSION ON
)

# Only one file knows these values, or every commit would compile the whole client again
execute_process(
        COMMAND git rev-parse --short HEAD
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        OUTPUT_VARIABLE CLIENT_COMMIT
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET
)
if (NOT CLIENT_COMMIT)
    set(CLIENT_COMMIT "unknown")
endif ()
string(TIMESTAMP CLIENT_BUILD_DATE "%Y-%m-%d" UTC)
set_source_files_properties(src/Utils/BuildInfo.cpp PROPERTIES
        SKIP_UNITY_BUILD_INCLUSION ON
        COMPILE_DEFINITIONS "CLIENT_VERSION=\"${PROJECT_VERSION}\";CLIENT_COMMIT=\"${CLIENT_COMMIT}\";CLIENT_BUILD_DATE=\"${CLIENT_BUILD_DATE}\""
)

# Optional: see src/Client/Module/Modules/Doom/README.md
if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/compiledoom.txt")
    message(WARNING "The Doom module is experimental: the game may freeze or crash.")
    file(GLOB_RECURSE DOOM_FILES "src/Client/Module/Modules/Doom/doomgeneric/*.c" "src/Client/Module/Modules/Doom/doomgeneric/*.h")
    add_library(Doom STATIC ${DOOM_FILES})
    target_compile_definitions(Rekaclient PRIVATE COMPILE_DOOM)
    target_link_libraries(Rekaclient PRIVATE Doom)
endif ()

# ---- The launcher: a single file, which contains the client

file(GLOB LAUNCHER_FILES "launcher/*.cpp" "launcher/*.hpp")
add_executable(launcher WIN32 ${LAUNCHER_FILES} launcher/launcher.rc launcher/launcher.manifest)
set_target_properties(launcher PROPERTIES OUTPUT_NAME Rekaclient)

target_include_directories(launcher PRIVATE "." "lib" "${CMAKE_BINARY_DIR}/client") # launcher.rc looks for the client there
set_source_files_properties(launcher/launcher.rc PROPERTIES OBJECT_DEPENDS "${CMAKE_BINARY_DIR}/client/Rekaclient.dll")
add_dependencies(launcher Rekaclient)

target_compile_definitions(launcher PRIVATE
        UNICODE _UNICODE NOMINMAX
        CLIENT_VERSION="${PROJECT_VERSION}"
        CLIENT_VERSION_NUMBERS=${PROJECT_VERSION_MAJOR},${PROJECT_VERSION_MINOR},${PROJECT_VERSION_PATCH},0
        CLIENT_SOURCE_URL="${CLIENT_SOURCE_URL}"
)
target_link_libraries(launcher PRIVATE Cosmetics advapi32 bcrypt comctl32 comdlg32 dwmapi gdi32 gdiplus ole32 shell32 user32 winhttp)
