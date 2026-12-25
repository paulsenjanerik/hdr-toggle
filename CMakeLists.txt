cmake_minimum_required(VERSION 3.21)
project(HDRToggle VERSION 1.0.0 LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Link the C++ runtime statically so the exe runs on a clean Windows install.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

configure_file(src/version.h.in generated/version.h @ONLY)

# Everything except the entry point lives in a library so the tests can link it.
add_library(core STATIC
    src/autostart.cpp
    src/hdr.cpp
    src/hotkey.cpp
    src/settings.cpp
)
target_include_directories(core PUBLIC src "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_compile_definitions(core PUBLIC UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN
    WINVER=0x0A00 _WIN32_WINNT=0x0A00 NTDDI_VERSION=0x0A000010)
target_compile_options(core PUBLIC "$<$<COMPILE_LANGUAGE:CXX>:/W4;/WX;/MP;/utf-8;/permissive->")
target_link_libraries(core PUBLIC user32 advapi32 shell32 ole32)

add_executable(HDRToggle WIN32
    src/main.cpp
    src/settings_dialog.cpp
    src/app.rc
    src/app.manifest
)
target_include_directories(HDRToggle PRIVATE res)
target_link_libraries(HDRToggle PRIVATE core comctl32 gdi32)

enable_testing()
add_executable(tests tests/tests.cpp)
target_link_libraries(tests PRIVATE core)
add_test(NAME tests COMMAND tests)
