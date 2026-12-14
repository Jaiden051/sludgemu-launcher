# sludgemu-launcher

Launcher and manager for [sludgemu](https://github.com/chvabalo-interactive/sludgemu) on Windows.
Early development.

## Building

Needs Visual Studio 2022 (Desktop development with C++), CMake 3.25+ and Qt 6.8+ for MSVC 2022 x64.
Point `QT_ROOT` at the Qt kit, e.g. `C:\Qt\6.11.3\msvc2022_64`.

```powershell
cmake --preset msvc
cmake --build --preset release
ctest --preset release
cmake --build --preset package   # portable zip in build\
```

Licensed under the GNU GPL v3.0 or later.
