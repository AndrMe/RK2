cmake_minimum_required(VERSION 3.14)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
if(POLICY CMP0091)
    cmake_policy(SET CMP0091 NEW)
endif()

# Rename the executable here, or pass -DAPP_NAME=<name> from a build script.
set(APP_NAME "myapp" CACHE STRING "Executable name")
project(${APP_NAME} LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_C_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

option(IS_STATIC "Link the C/C++ runtime statically" ON)

if(IS_STATIC AND NOT EMSCRIPTEN)
    if(MSVC)
        set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>" CACHE STRING "" FORCE)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        if(MINGW)
            add_link_options(-static)
        else()
            add_link_options(-static-libgcc -static-libstdc++)
        endif()
    endif()
endif()

# Sources anchor to the project, so deleting _build does not re-download them.
set(FETCHCONTENT_BASE_DIR "${CMAKE_SOURCE_DIR}/_deps-cache" CACHE PATH "" FORCE)
include(FetchContent)
set(FETCHCONTENT_QUIET OFF CACHE BOOL "" FORCE)
set(CMAKE_WARN_DEPRECATED OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    raylibLib
    URL https://github.com/raysan5/raylib/archive/refs/tags/6.0.tar.gz
    URL_HASH SHA256=2B3EE1E2120C7A0796B33062C7E9A694DD8A8CAA56A96319AC8C8ECF54A90D0B
    SOURCE_DIR "${CMAKE_SOURCE_DIR}/third-party/raylib"
    BINARY_DIR "${CMAKE_BINARY_DIR}/_deps/raylib-build"
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
if(EMSCRIPTEN)
    set(GRAPHICS GRAPHICS_API_OPENGL_ES3 CACHE STRING "" FORCE)
endif()
FetchContent_MakeAvailable(raylibLib)

# Raylib has its own warnings; keep them out of our build output.
if(TARGET raylib)
    if(MSVC)
        target_compile_options(raylib PRIVATE /W0)
    else()
        target_compile_options(raylib PRIVATE -w)
    endif()
endif()

file(GLOB_RECURSE APP_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

add_executable(${PROJECT_NAME} ${APP_SOURCES})
target_include_directories(${PROJECT_NAME} PRIVATE include)
target_link_libraries(${PROJECT_NAME} PRIVATE raylib)

# Strict warnings apply to app code only, with configuration-specific settings.
if((CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang") AND NOT EMSCRIPTEN)
    target_compile_options(${PROJECT_NAME} PRIVATE
        $<$<CONFIG:Debug>:
            -g -gdwarf-4
            -Wall -Wextra -Wpedantic
            -Wshadow -Wnon-virtual-dtor -Wold-style-cast
            -Wcast-align -Woverloaded-virtual -Wformat=2
            -Wmisleading-indentation -Wnull-dereference
            -Wdouble-promotion -Wfloat-conversion -Werror
        >
        $<$<CONFIG:Release>:
            -O3
            -Wall -Wextra -Wpedantic
            -Wshadow -Wnon-virtual-dtor -Wold-style-cast
            -Wcast-align -Woverloaded-virtual -Wformat=2
            -Wmisleading-indentation -Wnull-dereference
            -Wdouble-promotion -Wfloat-conversion
        >
    )
    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        target_compile_options(${PROJECT_NAME} PRIVATE
            -Wduplicated-cond -Wduplicated-branches -Wlogical-op -Wuseless-cast
            -Wchanges-meaning
        )
    endif()
    target_link_options(${PROJECT_NAME} PRIVATE $<$<CONFIG:Release>:-s>)
elseif(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE
        $<$<CONFIG:Debug>:
            /W4
            /WX
            /permissive-
        >
        $<$<CONFIG:Release>:
            /O1
            /Ob2
            /W4
            /permissive-
        >
    )
endif()

# Assets live beside the executable on desktop and are preloaded on web.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets")
    if(CMAKE_CONFIGURATION_TYPES)
        set(ASSETS_DIR "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>/assets")
    else()
        set(ASSETS_DIR "${CMAKE_CURRENT_BINARY_DIR}/assets")
    endif()
    add_custom_target(copy-assets
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets" "${ASSETS_DIR}"
        COMMENT "Copying assets to build directory"
    )
    add_dependencies(${PROJECT_NAME} copy-assets)
endif()

if(EMSCRIPTEN)
    set_target_properties(${PROJECT_NAME} PROPERTIES SUFFIX ".html")
    target_link_options(${PROJECT_NAME} PRIVATE
        -sUSE_GLFW=3
        -sGL_ENABLE_GET_PROC_ADDRESS=1
        -sWASM=1
        -sMAX_WEBGL_VERSION=2
        -sALLOW_MEMORY_GROWTH=1
        --shell-file "${CMAKE_SOURCE_DIR}/web/minshell.html"
    )
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets")
        target_link_options(${PROJECT_NAME} PRIVATE --preload-file assets)
    endif()
endif()

if(APPLE)
    target_link_libraries(${PROJECT_NAME} PRIVATE "-framework IOKit" "-framework Cocoa" "-framework OpenGL")
endif()
