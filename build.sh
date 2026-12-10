#!/bin/bash

set -e

BUILD_TYPE=Debug
STATIC_LINKING=ON
BUILD_DIR_BASE="_build/"
BUILD_DIR=Debug
WEB=False
CLANG=False
APP_NAME=myapp
CMAKE_ARGS=()

usage() {
    echo "Usage: ./build.sh [debug|release] [static|dynamic] [web] [clang] [--name <app>] [extra CMake args]"
    echo "Examples:"
    echo "  ./build.sh debug"
    echo "  ./build.sh release static"
    echo "  ./build.sh release static web"
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        release|Release) BUILD_TYPE=Release; BUILD_DIR=Release; shift ;;
        debug|Debug) BUILD_TYPE=Debug; BUILD_DIR=Debug; shift ;;
        static) STATIC_LINKING=ON; shift ;;
        dynamic) STATIC_LINKING=OFF; shift ;;
        web|Web) WEB=True; BUILD_DIR_BASE="_build/Web/"; shift ;;
        clang|Clang) CLANG=True; shift ;;
        msvc) echo "msvc is Windows-only; use build.bat" >&2; exit 1 ;;
        --name)
            [[ -z "$2" ]] && { echo "--name requires an app name"; exit 1; }
            APP_NAME="$2"
            shift 2
            ;;
        -h|--help|help) usage; exit 0 ;;
        *) CMAKE_ARGS+=("$1"); shift ;;
    esac
done

BUILD_PATH="${BUILD_DIR_BASE}${BUILD_DIR}"

if [[ "$WEB" == "True" ]]; then
    echo "Building $BUILD_TYPE configuration for Web..."
    BASE_ARGS=(-S . -B "$BUILD_PATH" -G "Unix Makefiles" "-DCMAKE_BUILD_TYPE=$BUILD_TYPE" "-DPLATFORM=Web" "-DAPP_NAME=$APP_NAME")
    if [[ -n "$EMSDK" ]]; then
        BASE_ARGS+=("-DCMAKE_TOOLCHAIN_FILE=$EMSDK/upstream/emscripten/cmake/Modules/Platform/Emscripten.cmake")
        cmake "${BASE_ARGS[@]}" "${CMAKE_ARGS[@]}"
    else
        emcmake cmake "${BASE_ARGS[@]}" "${CMAKE_ARGS[@]}"
    fi
    cmake --build "$BUILD_PATH" --parallel
else
    echo "Building $BUILD_TYPE configuration..."
    BASE_ARGS=(-S . -B "$BUILD_PATH" -G "Unix Makefiles" "-DCMAKE_BUILD_TYPE=$BUILD_TYPE" "-DIS_STATIC=$STATIC_LINKING" "-DAPP_NAME=$APP_NAME")
    if [[ "$CLANG" == "True" ]]; then
        BASE_ARGS+=("-DCMAKE_C_COMPILER=clang" "-DCMAKE_CXX_COMPILER=clang++")
    fi
    cmake "${BASE_ARGS[@]}" "${CMAKE_ARGS[@]}"
    cmake --build "$BUILD_PATH" --config "$BUILD_TYPE" --parallel
fi
