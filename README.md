# sludgemu-launcher

Launcher and manager for [sludgemu](https://github.com/chvabalo-interactive/sludgemu) on Windows: starts a
game with a chosen sludgemu build and profile of options, environment variables and arguments, keeps and shows
the logs, and purges the shader cache.

Unzip it anywhere and run `sludgemu-launcher.exe`. It asks for a `sludgemu.exe` and a game, neither of which it
comes with. Its settings and logs are in `%LOCALAPPDATA%\sludgemu-launcher`.

## Building

Needs Visual Studio 2022 (Desktop development with C++), CMake 3.25+ and Qt 6.8+ for MSVC 2022 x64.
Point `QT_ROOT` at the Qt kit, e.g. `C:\Qt\6.11.3\msvc2022_64`.

```powershell
cmake --preset msvc
cmake --build --preset release
ctest --preset release
cmake --build --preset package   # portable zip in build\
```

To release, set the version in `CMakeLists.txt` and push a tag for it, such as `v0.1.0`: GitHub Actions
builds and tests it, and drafts a release with the zip.

Licensed under the GNU GPL v3.0 or later.
