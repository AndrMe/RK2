#!/bin/bash

set -e

ARGS=("$@")
BUILD_TYPE=Debug
BUILD_DIR_BASE="_build/"
BUILD_DIR=Debug
WEB=False
APP_NAME=myapp

for arg in "${ARGS[@]}"; do
    case "$arg" in
        release|Release) BUILD_TYPE=Release; BUILD_DIR=Release ;;
        debug|Debug) BUILD_TYPE=Debug; BUILD_DIR=Debug ;;
        web|Web) WEB=True; BUILD_DIR_BASE="_build/Web/" ;;
        --name) ;;
        *)
            if [[ "$PREV" == "--name" ]]; then APP_NAME="$arg"; fi
            ;;
    esac
    PREV="$arg"
done

bash "$(dirname "$0")/build.sh" "${ARGS[@]}"
BUILD_PATH="${BUILD_DIR_BASE}${BUILD_DIR}"

if [[ "$WEB" == "True" ]]; then
    emrun "$BUILD_PATH/$APP_NAME.html"
else
    "$BUILD_PATH/$APP_NAME"
fi
