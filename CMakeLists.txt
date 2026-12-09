cmake_minimum_required(VERSION 3.16)
project(ExpenseTracker VERSION 3.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

# Ham gan co bien dich UTF-8 va canh bao chi cho target cua du an
function(configure_project_target target_name)
    if(MSVC)
        target_compile_options(${target_name} PRIVATE /utf-8 /W4)
    elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        target_compile_options(${target_name} PRIVATE -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8)
    else()
        target_compile_options(${target_name} PRIVATE -Wall -Wextra)
    endif()

    if(MINGW)
        target_link_options(${target_name} PRIVATE -static)
    endif()
endfunction()

# ==========================================================
# 1. Thu vien logic doc lap (khong phu thuoc GUI)
# ==========================================================
add_library(expense_core STATIC
    src/transaction.cpp
    src/storage.cpp
    src/validation.cpp
)
target_include_directories(expense_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
configure_project_target(expense_core)

# ==========================================================
# 2. Tai tu dong GLFW va Dear ImGui bang FetchContent
# ==========================================================
include(FetchContent)

set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)

# Tuong thich CMake 4.x voi CMakeLists.txt cua GLFW 3.4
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

# ==========================================================
# 3. Ung dung Desktop chinh (ExpenseTracker)
# ==========================================================
add_executable(ExpenseTracker
    src/main.cpp
    src/ui.cpp
)
target_link_libraries(ExpenseTracker PRIVATE
    expense_core
    imgui_lib
)
if(WIN32)
    target_link_libraries(ExpenseTracker PRIVATE comdlg32)
    if(MSVC)
        target_link_options(ExpenseTracker PRIVATE /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup)
    elseif(MINGW)
        target_link_options(ExpenseTracker PRIVATE -mwindows $<$<CONFIG:Release>:-s>)
    endif()
endif()
configure_project_target(ExpenseTracker)

# ==========================================================
# 4. Chuong trinh tu kiem thu logic (khong phu thuoc GUI)
# ==========================================================
add_executable(test_logic
    tests/test_logic.cpp
)
target_link_libraries(test_logic PRIVATE
    expense_core
)
configure_project_target(test_logic)

enable_testing()
add_test(NAME LogicUnitTests COMMAND test_logic)
