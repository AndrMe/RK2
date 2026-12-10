# CmakeRaylibTemplate

A small raylib 6.0 project template with separate Debug/Release settings, static or dynamic linking, and web builds. No engine dependency.

## Layout

```
CMakeLists.txt        build config, dependency fetch, warnings, web flags
build.bat/build.ps1   Windows build entry point
build.sh              Linux/macOS build entry point
run.bat/run.ps1       Windows build-and-run entry point
run.sh                Linux/macOS build-and-run entry point
src/                  C++ sources (globbed recursively)
include/              headers
assets/               copied next to the executable, preloaded on web
web/minshell.html     Emscripten page shell
_build/               build output, one folder per configuration
third-party/          fetched raylib source
_deps-cache/          fetched archive cache
```

## Build

From the project root:

```
./build.bat debug
./build.bat release static
./build.bat release static web
./build.bat msvc release
./build.bat clang debug
```

`build.sh` takes the same flags on Linux and macOS. Static linking is the default; pass `dynamic` to opt out. `run.bat` and `run.sh` take the same flags, build, then launch the executable or open the web build with `emrun`.

| Flag | Effect |
| --- | --- |
| `debug` | Debug build: `-g`, full warnings, `-Werror` on GCC/Clang, `/W4 /WX` on MSVC |
| `release` | Release build: `-O3`, full warnings without `-Werror`, stripped binary |
| `static` | Static runtime (default) |
| `dynamic` | Dynamic runtime |
| `web` | Emscripten build into `_build/Web/<config>` |
| `msvc` | Visual Studio 17 2022 generator, x64 (Windows) |
| `clang` | Use `clang`/`clang++` instead of the default compiler |
| `--name <app>` | Override the executable name; defaults to `myapp` |
| `-h` | Show usage |

Anything else is passed through to CMake, for example `./build.bat release -DRENDER_API=GRAPHICS_API_OPENGL_33`.

## Renaming

Change `APP_NAME` in `CMakeLists.txt`, start from a clean `_build/`, or pass `--name <app>` to every build and run command. The scripts forward that name to CMake, and `run.bat`/`run.sh` use it to find the executable.

## Web builds

Emscripten must be reachable. The scripts use `$EMSDK` when it is set, otherwise they call `emcmake` from `PATH`. Output goes to `_build/Web/<config>/<app>.html`. Run it with `./run.bat release web`, or serve the folder with any static web server.

## Notes

Sources are globbed with `CONFIGURE_DEPENDS`, so adding or removing a `.cpp` file in `src/` triggers a CMake reconfigure. Raylib itself is compiled with warnings suppressed; the strict warning set applies to `src/` only, and is skipped for web builds to match the reference project.
