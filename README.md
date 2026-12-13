# LazyTODO

A C++ terminal task manager. The installed command is `lazytodo`; it can run from any directory.
For TUI architecture, see [TUI/README.md](TUI/README.md).

## Build dependencies

- CMake 3.20+, Git, a build tool, and a C++23 compiler/standard library supporting `std::expected` and `std::format`.
- Linux: GCC 14+ with a matching libstdc++ (verified here with GCC 16.2), Make or Ninja.
- Windows: a current Visual Studio 2022 C++ desktop workload/Windows SDK with C++23 library support; run from a Developer PowerShell. Visual Studio's multi-config generator and Ninja with the MSVC environment are supported by the script. Windows builds have not been runtime-verified on Linux.
- First configuration needs network access to fetch pinned FTXUI 7.0.3, nlohmann/json 3.12.0, and SQLite 3.54.1 sources. No separate SQLite installation is required.

## Install on Linux

```bash
./install.sh
# Optional custom prefix:
./install.sh "$HOME/apps/LazyTODO"
```

The default executable is `~/.local/bin/lazytodo`. If needed, add `export PATH="$HOME/.local/bin:$PATH"` to your shell configuration. The script prints the applicable PATH instruction and never uses sudo or changes shell files.

## Install on Windows

From Developer PowerShell in the repository:

```powershell
.\install.ps1
# Optional prefix/generator:
.\install.ps1 -Prefix "$env:LOCALAPPDATA\Programs\LazyTODO" -Generator 'Visual Studio 17 2022' -Architecture x64
```

The executable is `%LOCALAPPDATA%\Programs\LazyTODO\bin\lazytodo.exe`. The script adds its bin directory to the user PATH and current session PATH, without modifying machine PATH or execution policies. If your organization restricts scripts, use manual CMake installation instead.

## Manual CMake installation

Both the repository root and `TUI` are CMake entry points. The target remains `LazyTODO`; its output filename is lowercase.

```bash
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --config Release --target LazyTODO --parallel 2
cmake --install build/release --config Release --prefix "$HOME/.local"
lazytodo
```

On Windows, use the same commands in Developer PowerShell with a Windows prefix, for example `--prefix "$env:LOCALAPPDATA\Programs\LazyTODO"`. Manual installation requires adding `<prefix>/bin` to PATH yourself. `--config Release` supports multi-config generators; `CMAKE_BUILD_TYPE` covers single-config generators. Existing Debug builds remain supported (`cmake -S TUI -B build/debug -DCMAKE_BUILD_TYPE=Debug`).

## Application files

| Purpose | Linux default | Windows |
|---|---|---|
| Config | `~/.config/lazytodo/config.json` | `%LOCALAPPDATA%\LazyTODO\config.json` |
| Databases | `~/.local/share/lazytodo/databases/` | `%LOCALAPPDATA%\LazyTODO\data\databases\` |
| State | `~/.local/state/lazytodo/` | `%LOCALAPPDATA%\LazyTODO\state\` |
| Logs | `~/.local/state/lazytodo/logs/` | `%LOCALAPPDATA%\LazyTODO\logs\` |
| Cache | `~/.cache/lazytodo/` | `%LOCALAPPDATA%\LazyTODO\cache\` |

Linux honors absolute, nonempty `XDG_CONFIG_HOME`, `XDG_DATA_HOME`, `XDG_STATE_HOME`, and `XDG_CACHE_HOME`; relative or empty values use the defaults. Windows resolves LocalAppData through Known Folders, not the launch directory.

First launch creates directories and an empty config, **not a database**. The New Connection form suggests `databases/LazyTODO.db`; relative paths entered there resolve under the application databases directory and are stored as absolute UTF-8 paths. Custom absolute paths remain supported. Selecting a directory uses `LazyTODO.db` inside that directory. The existing connection/SQLite implementation creates or opens the database when connecting. A successfully restored last connection opens Overview; otherwise the existing menu/error flow is retained.

Malformed or unreadable configuration causes an explicit startup error; it is never silently replaced. Config saves use a temporary file in the config directory and replace the original only after a successful write.

### Legacy configuration

If the platform config does not yet exist, launching once from the **original legacy working directory** imports its `LazyTODO.conf.json`. Relative database paths are anchored to that legacy directory and converted to absolute paths in the imported copy. A missing legacy relative database produces an error instead of opening a new empty database elsewhere. The original config and databases are never moved, deleted, or overwritten.

If the platform config already exists, it takes precedence and is not automatically replaced. Back it up before manually importing legacy settings. Relative paths in an existing platform config are rejected: edit them to the original absolute database locations. If no legacy file is present in the initial launch directory, a fresh config is created; the app does not search arbitrary directories for old files.

## Updates and removal

Rerun the installation script with the same prefix to update binaries. User configuration, databases, connections, logs, and other user data are outside the installation prefix and are not touched by installation. Do not choose a user-data directory as your binary installation prefix.

To remove the application, delete `<prefix>/bin/lazytodo` (Linux) or the dedicated `%LOCALAPPDATA%\Programs\LazyTODO` installation directory (Windows), then remove its PATH entry if desired. Keep the application-data directories to retain your tasks and connections.

## Runtime dependencies

Core, SQLite, and FTXUI are built as static libraries by default; JSON and SQL statements are compiled into the executable. Linux still needs the compiler's compatible C/C++ runtime libraries. On MSVC Windows, CMake installs the redistributable runtime libraries it locates alongside the executable; do not remove those DLLs. No external SQL files are needed at runtime.

The optional Linux directory picker uses an installed `zenity`, `kdialog`, or `yad` in a graphical session. They are not required: paths remain directly editable. Windows currently uses the editable path field without an external directory-picker dependency.

## Path regression checks

```bash
cmake --build build/release --target LazyTODOApplicationPathsTests --config Release
ctest --test-dir build/release -C Release --output-on-failure
```

The test executable is not installed.
