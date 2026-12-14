# sludgemu-launcher

A launcher and manager for [sludgemu](https://github.com/chvabalo-interactive/sludgemu) on Windows. It is a
separate project, and comes with neither sludgemu nor any game.

- **Play** a game with the sludgemu build and profile you pick, and see how the last run ended.
- **Profiles** of sludgemu options, environment variables, arguments and a working folder. The exact command is
  shown as you edit, and can be copied for PowerShell.
- **Logs** of every run, live while the game runs, with search and a level filter.
- **Shortcuts** to the save data and game folders, and a shader cache purge.

## Getting started

Needs 64-bit Windows 10 or 11 and whatever sludgemu itself needs. There is nothing else to install.

1. Unzip the launcher into a folder of its own and run `sludgemu-launcher.exe`. It isn't signed, so Windows may
   warn about it the first time.
2. Choose your `sludgemu.exe`.
3. Add your game: its folder, its executable or its `MicrosoftGame.Config`.
4. Press **Play**.

To update, close the launcher and replace its folder with the new one. Settings are kept elsewhere, see below.

## Good to know

- **Builds:** add more sludgemu builds in Settings and switch between them next to Play.
- **Profiles:** there are two to start with, "Default" and "Debug / Logging". An option left at "Default" isn't
  passed to sludgemu. Changes are saved as you make them.
- **Output folders:** variables such as `SLUDGE_SHADER_DUMP` need a full path. sludgemu would put a relative one
  in the game's folder, so the launcher doesn't start the game with it.
- **Purging the shader cache** also deletes the recorded pipelines, so expect stutter in the next run. Saves are
  kept. It can't be done while sludgemu runs.
- **Data folder:** the one in Settings only says where to look for saves and the shader cache. sludgemu keeps
  using its own.
- **Closing the launcher** doesn't close the game.

## Where things are kept

| What | Where |
|---|---|
| Settings | `%LOCALAPPDATA%\sludgemu-launcher\config.json`, with the previous version in `config.json.bak` |
| Logs | `%LOCALAPPDATA%\sludgemu-launcher\logs`, the last 10 runs of each game (`keepLogsPerGame` in `config.json`) |
| Saves and shader cache | `%LOCALAPPDATA%\sludgemu\<title ID>`, which is sludgemu's |

The launcher never writes to a game's folder. To uninstall it, delete its folder and
`%LOCALAPPDATA%\sludgemu-launcher`.

## Building

Needs Visual Studio 2022 (Desktop development with C++), CMake 3.25+ and Qt 6.8+ for MSVC 2022 x64; releases use
Qt 6.11.3. Point `QT_ROOT` at the Qt kit:

```powershell
$env:QT_ROOT = "C:\Qt\6.11.3\msvc2022_64"
cmake --preset msvc
cmake --build --preset release
ctest --preset release
cmake --build --preset package   # portable zip in build\
```

To release, set the version in `CMakeLists.txt` and push a tag for it, such as `v0.1.0`. GitHub Actions builds and
tests it, and drafts a release with the zip.

## License

GNU GPL v3.0 or later, see [LICENSE](LICENSE). The zip includes [Qt](https://www.qt.io/), used under the GNU
LGPL v3, and the Microsoft Visual C++ runtime.
