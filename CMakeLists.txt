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

# gif-h: запись кадров в GIF. В репозитории нет CMakeLists, поэтому библиотека только
# скачивается: SOURCE_SUBDIR указывает на несуществующий каталог, add_subdirectory не вызывается.
FetchContent_Declare(
    gifh
    URL https://github.com/charlietangora/gif-h/archive/05dd65662f03f10880070f1a673f271a267b2fe8.tar.gz
    URL_HASH SHA256=799A89495C606B80BACB354C0784395684C69D127E0247152A041FD3A5D8FB72
    SOURCE_DIR "${CMAKE_SOURCE_DIR}/third-party/gif-h"
    SOURCE_SUBDIR no-cmake-project
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(gifh)

file(GLOB_RECURSE APP_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

add_executable(${PROJECT_NAME} ${APP_SOURCES})
target_include_directories(${PROJECT_NAME} PRIVATE include "${gifh_SOURCE_DIR}")

# Strict warnings apply to app code only, with configuration-specific settings.
if((CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang") AND NOT EMSCRIPTEN)
    target_compile_options(${PROJECT_NAME} PRIVATE
        $<$<CONFIG:Debug>:
            -g -gdwarf-4
            -Wall -Wextra -Wpedantic
            -Wshadow -Wnon-virtual-dtor -Wold-style-cast
            -Wcast-align -Woverloaded-virtual -Wformat=2
            -Wmisleading-indentation -Wnull-dereference
            -Wdouble-promotion -Wfloat-conversion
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
