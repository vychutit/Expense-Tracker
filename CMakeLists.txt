cmake_minimum_required(VERSION 3.16)
project(ExpenseTracker VERSION 3.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

# Tai tu dong GLFW va Dear ImGui bang FetchContent
include(FetchContent)

set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

FetchContent_Declare(
    glfw
    URL https://github.com/glfw/glfw/archive/refs/tags/3.4.zip
)

FetchContent_Declare(
    imgui
    URL https://github.com/ocornut/imgui/archive/refs/tags/v1.91.8.zip
)

FetchContent_MakeAvailable(glfw imgui)
find_package(OpenGL REQUIRED)

add_library(imgui_lib STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)
target_include_directories(imgui_lib PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)
target_link_libraries(imgui_lib PUBLIC glfw OpenGL::GL)

# Ung dung Desktop chinh (ExpenseTracker)
add_executable(ExpenseTracker
    src/main.cpp
    src/transaction.cpp
    src/storage.cpp
    src/validation.cpp
    src/ui.cpp
)
target_include_directories(ExpenseTracker PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(ExpenseTracker PRIVATE imgui_lib)

if(MSVC)
    target_compile_options(ExpenseTracker PRIVATE /utf-8 /W4)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(ExpenseTracker PRIVATE -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8)
else()
    target_compile_options(ExpenseTracker PRIVATE -Wall -Wextra)
endif()

if(WIN32)
    target_sources(ExpenseTracker PRIVATE assets/app_icon.rc)
    target_link_libraries(ExpenseTracker PRIVATE comdlg32)
    if(MSVC)
        target_link_options(ExpenseTracker PRIVATE /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup)
    elseif(MINGW)
        target_link_options(ExpenseTracker PRIVATE -static -mwindows $<$<CONFIG:Release>:-s>)
    endif()
endif()
