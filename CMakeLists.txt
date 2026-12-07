cmake_minimum_required(VERSION 3.20)
project(AuraDesk LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.91.5
)
FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
)
FetchContent_MakeAvailable(imgui nlohmann_json)

add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_dx11.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_win32.cpp
)
target_include_directories(imgui PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
target_link_libraries(imgui PUBLIC d3d11 dxgi dwmapi d3dcompiler)

add_executable(AuraDesk WIN32
    src/main.cpp
)

target_include_directories(AuraDesk PRIVATE src)

if(MSVC)
    target_compile_options(AuraDesk PRIVATE /O2 /GL /W4)
    target_link_options(AuraDesk PRIVATE /LTCG /SUBSYSTEM:WINDOWS /ENTRY:wWinMainCRTStartup)
else()
    target_compile_options(AuraDesk PRIVATE -O2 -Wall)
    target_link_options(AuraDesk PRIVATE -mwindows -municode)
endif()

target_link_libraries(AuraDesk PRIVATE d3d11 dxgi user32 shell32 dwmapi winmm imgui nlohmann_json::nlohmann_json winhttp)