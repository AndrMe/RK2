param(
    [switch]$ReturnConfig,
    [Parameter(ValueFromRemainingArguments = $true)]
    [string[]]$BuildArgs
)

$BUILD_TYPE = "Debug"
$STATIC_LINKING = "ON"
$BUILD_DIR_BASE = "_build\"
$BUILD_DIR = "Debug"
$WEB = $false
$MSVC = $false
$CLANG = $false
$APP_NAME = "myapp"

$START_TIME = Get-Date
$CMakeArgs = [System.Collections.Generic.List[string]]::new()

function Show-Usage {
    Write-Host "Usage: build.bat [debug|release] [static|dynamic] [web] [msvc|clang] [--name <app>] [extra CMake args]"
    Write-Host "Examples:"
    Write-Host "  ./build.bat debug"
    Write-Host "  ./build.bat release static"
    Write-Host "  ./build.bat release static web"
    Write-Host "  ./build.bat msvc release"
}

$i = 0
while ($i -lt $BuildArgs.Count) {
    $arg = $BuildArgs[$i].ToString()
    switch ($arg.ToLower()) {
        "release" { $BUILD_TYPE = "Release"; $BUILD_DIR = "Release" }
        "debug" { $BUILD_TYPE = "Debug"; $BUILD_DIR = "Debug" }
        "static" { $STATIC_LINKING = "ON" }
        "dynamic" { $STATIC_LINKING = "OFF" }
        "web" { $WEB = $true; $BUILD_DIR_BASE = "_build\Web\" }
        "msvc" { $MSVC = $true }
        "clang" { $CLANG = $true }
        "--name" {
            if ($i + 1 -ge $BuildArgs.Count) { Write-Host "--name requires an app name"; exit 1 }
            $APP_NAME = $BuildArgs[++$i].ToString()
        }
        "-h" { Show-Usage; exit 0 }
        "help" { Show-Usage; exit 0 }
        default { $CMakeArgs.Add($arg) }
    }
    $i++
}

if ($MSVC) { $BUILD_DIR = "msvc-$BUILD_DIR" }

$BUILD_PATH = "$BUILD_DIR_BASE$BUILD_DIR"
$APP_ARG = "-DAPP_NAME=$APP_NAME"
$CMAKE_PASSTHROUGH = $CMakeArgs.ToArray()

if ($WEB) {
    Write-Host "Building $BUILD_TYPE configuration for Web..."
    if ($env:EMSDK) {
        $TOOLCHAIN = "$env:EMSDK\upstream\emscripten\cmake\Modules\Platform\Emscripten.cmake"
        & cmake -S . -B $BUILD_PATH -G "MinGW Makefiles" "-DCMAKE_BUILD_TYPE=$BUILD_TYPE" "-DPLATFORM=Web" "-DCMAKE_TOOLCHAIN_FILE=$TOOLCHAIN" $APP_ARG @CMAKE_PASSTHROUGH 2>&1 | Write-Host
    }
    else {
        & emcmake cmake -S . -B $BUILD_PATH -G "MinGW Makefiles" "-DCMAKE_BUILD_TYPE=$BUILD_TYPE" "-DPLATFORM=Web" $APP_ARG @CMAKE_PASSTHROUGH 2>&1 | Write-Host
    }
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    & cmake --build $BUILD_PATH --parallel 2>&1 | Write-Host
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
elseif ($MSVC) {
    Write-Host "Building $BUILD_TYPE configuration with MSVC..."
    & cmake -S . -B $BUILD_PATH -G "Visual Studio 17 2022" -A x64 "-DIS_STATIC=$STATIC_LINKING" $APP_ARG @CMAKE_PASSTHROUGH 2>&1 | Write-Host
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    & cmake --build $BUILD_PATH --config $BUILD_TYPE --parallel 2>&1 | Write-Host
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
else {
    Write-Host "Building $BUILD_TYPE configuration..."
    $COMPILER_ARGS = @()
    if ($CLANG) { $COMPILER_ARGS = @("-DCMAKE_C_COMPILER=clang", "-DCMAKE_CXX_COMPILER=clang++") }

    & cmake -S . -B $BUILD_PATH -G "MinGW Makefiles" "-DCMAKE_BUILD_TYPE=$BUILD_TYPE" "-DIS_STATIC=$STATIC_LINKING" $APP_ARG @COMPILER_ARGS @CMAKE_PASSTHROUGH 2>&1 | Write-Host
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    & cmake --build $BUILD_PATH --config $BUILD_TYPE --parallel 2>&1 | Write-Host
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

$END_TIME = Get-Date
$elapsed = $END_TIME - $START_TIME
Write-Host ""
Write-Host ("Total time: {0:hh\:mm\:ss\.fff} s" -f $elapsed)

if ($ReturnConfig) {
    return @{
        APP_NAME       = $APP_NAME
        BUILD_TYPE     = $BUILD_TYPE
        BUILD_DIR      = $BUILD_DIR
        BUILD_DIR_BASE = $BUILD_DIR_BASE
        WEB            = $WEB
        MSVC           = $MSVC
    }
}
