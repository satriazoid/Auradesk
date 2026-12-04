cmake_minimum_required(VERSION 3.20)
project(AuraDesk LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(AuraDesk WIN32
    src/main.cpp
)

target_include_directories(AuraDesk PRIVATE src)

target_compile_options(AuraDesk PRIVATE /O2 /GL /W4)
target_link_options(AuraDesk PRIVATE /LTCG /SUBSYSTEM:WINDOWS /ENTRY:wWinMainCRTStartup)

target_link_libraries(AuraDesk PRIVATE d3d11 dxgi user32 shell32 dwmapi)