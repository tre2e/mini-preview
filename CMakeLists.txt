cmake_minimum_required(VERSION 3.20)
project(MiniPreview LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(MiniPreview
    src/main.cpp
    res/resource.rc
)

target_compile_definitions(MiniPreview PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)

if(MSVC)
    target_link_libraries(MiniPreview PRIVATE dwmapi user32 gdi32 shell32 comctl32)
else()
    # MinGW / GCC: GUI subsystem (no console window)
    set_target_properties(MiniPreview PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
    target_link_libraries(MiniPreview PRIVATE dwmapi user32 gdi32 shell32 comctl32 -static)
endif()
