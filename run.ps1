$config = & "$PSScriptRoot\build.ps1" -ReturnConfig @args
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
if (-not $config -or -not $config.APP_NAME) {
    Write-Host "Usage: run.bat [debug|release] [static|dynamic] [web] [msvc|clang] [--name <app>]"
    exit 1
}

$BUILD_PATH = "$($config.BUILD_DIR_BASE)$($config.BUILD_DIR)"

if ($config.WEB) {
    & emrun "$BUILD_PATH\$($config.APP_NAME).html"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
else {
    $EXE_DIR = $BUILD_PATH
    if ($config.MSVC) { $EXE_DIR = "$BUILD_PATH\$($config.BUILD_TYPE)" }
    $EXE = "$EXE_DIR\$($config.APP_NAME).exe"
    if (-not (Test-Path $EXE)) {
        Write-Host "Executable not found: $EXE"
        exit 1
    }
    & $EXE
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
