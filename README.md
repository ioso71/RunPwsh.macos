# RunPwsh for Nextpad++

[![License: MIT](https://img.shields.io/github/license/ioso71/RunPwsh.macos?style=flat-square)](https://github.com/ioso71/RunPwsh.macos/blob/main/LICENSE)
[![Latest release](https://img.shields.io/github/v/release/ioso71/RunPwsh.macos?style=flat-square)](https://github.com/ioso71/RunPwsh.macos/releases)
![macOS 12+](https://img.shields.io/badge/macOS-12%2B-000000?style=flat-square&logo=apple&logoColor=white)
![Nextpad++ plugin](https://img.shields.io/badge/Nextpad%2B%2B-Plugin-2d6cdf?style=flat-square)
[![PowerShell 7](https://img.shields.io/badge/PowerShell-7-5391FE?style=flat-square&logo=powershell&logoColor=white)](https://github.com/PowerShell/PowerShell)
[![Stars](https://img.shields.io/github/stars/ioso71/RunPwsh.macos?style=flat-square)](https://github.com/ioso71/RunPwsh.macos/stargazers)

**Version:** 4.1.0 — see [CHANGELOG.md](CHANGELOG.md) for the version history.

A PowerShell-ISE-like panel for Nextpad++ on macOS. Run the current script or just the selection in one persistent `pwsh` session, inside a real embedded terminal.

![RunPwsh docked at the bottom of Nextpad++](docs/panel-bottom.png)

## Features

- One persistent session: variables and functions survive between runs, like in the ISE
- A real terminal: type directly, arrow-key history, tab completion, masked credential prompts
- Interrupt a running command without losing the session, restart when you want a clean slate
- PowerShell not installed? Install it with one click via Homebrew
- Behaves like the PowerShell terminal of the PowerShell extension for Visual Studio Code
- Built on the same native Nextpad++ plugin API for macOS as the [Finder plugin](https://github.com/ioso71/Finder.macos), with the same conventions (panel docking, SF-Symbol panel buttons, German/English localization)

## Requirements

- macOS 12 or later (universal binary, arm64 and x86_64)
- PowerShell 7 (`pwsh`), the plugin offers to install it via Homebrew if it is missing
- To build: a Mac with Xcode or the Command Line Tools (Objective-C++ and the Swift toolchain), plus CMake. It cannot be built on Linux. SwiftTerm is vendored, no network needed

## Install

See [Building (on a Mac)](#building-on-a-mac) below.

Changes: [CHANGELOG](CHANGELOG.md) · Security: [SECURITY](SECURITY.md) · MIT license: [LICENSE](LICENSE) · More projects: [wendelken.net/projekte](https://wendelken.net/projekte/)

## Building (on a Mac)

Prerequisite: Nextpad++ has already been built from
`nextpad-plus-plus-macos` (or installed) — this plugin builds
independently of that, but has to be loaded by a running Nextpad++ instance
at runtime.

Also requires the **Swift toolchain** (ships with Xcode / the Command Line
Tools — `swift build` must be on PATH). **No network access is needed**:
`cmake --build` shells out to `swift build` for the
`swift/RunPwshTerminalBridge/` SwiftPM package, which uses the vendored copy of
[SwiftTerm](https://github.com/migueldeicaza/SwiftTerm) in `vendor/SwiftTerm/`.

```sh
git clone https://github.com/ioso71/RunPwsh.macos.git
cd RunPwsh.macos
cmake -S . -B build
cmake --build build
cmake --build build --target install_plugin
```

Result: `build/RunPwsh.dylib` (universal binary, arm64 + x86_64) plus
`swift/RunPwshTerminalBridge/.build/universal/libRunPwshTerminalBridge.dylib`
(itself built as arm64+x86_64 and combined with `lipo` — see "Note on the
Swift bridge's build" below), copied by `install_plugin` to
`~/Library/Application Support/Nextpad++/plugins/RunPwsh/` (both files,
alongside `resources/`) — RunPwsh.dylib finds the Swift bridge dylib next to
itself via an `@loader_path` rpath. Restart Nextpad++ to load it.

**Universal Swift bridge:** `swift build` without `--arch` only builds the
host's architecture, so the CMake target builds the bridge for arm64 and
x86_64 separately and combines them with `lipo`. SwiftTerm 1.2.0 is
vendored in `vendor/SwiftTerm/` and referenced from `Package.swift`; the bridge's `@objc` surface
(start/feed/typeText/interrupt/killSession/onProcessExited) is what
`RunPwshPanelView.mm` relies on.

## Using it

The embedded terminal hosts one **persistent** interactive
`pwsh -NoLogo -NoProfile -ExecutionPolicy Bypass` session. Since v4.0.0 it
**starts as soon as the panel is shown**, so the banner and the
`PS <path>>` prompt are there and you can type right away. `$variables` and
functions defined by one run are still there for the next.

How "ready" is detected (since v4.1.0): the session subscribes to
PowerShell's `OnIdle` event and sets PSReadLine's `AddToHistoryHandler`.
Both write an invisible escape sequence (OSC 7710 `idle` / `busy`) that the
terminal reports to the plugin, so it knows when a command starts — also one
you typed by hand — and when `pwsh` is waiting for input again. This keeps
working when a script replaces the `prompt` function. Runs requested earlier
(while `pwsh` is still starting, or while another command is running) wait in
a single queue slot and are sent once `pwsh` is idle; there are no timers.
Without PSReadLine, the OSC 7 sequence from the session's own `prompt`
function serves as a fallback.

A Run first empties the input line: anything typed but not yet confirmed with
Enter is discarded. The session binds F12 to this.

- **Run Script** (green play button): saves the current file (if the buffer
  is untitled, the host's Save dialog appears first), then dot-sources it
  (`. '<path>'`, after a `Set-Location` into its folder) so top-level
  variables/functions stay in the session.
- **Run Selection** (green rectangle button): types the selected text into
  the session. With no selection it runs the current line (like F8 in VS
  Code). Multi-line text is typed with a real Enter (`\r`) after each line.
- **Stop** (gray/red square): Ctrl+C — interrupts the running command and
  drops anything still queued. The session stays alive.
- **Restart Session** (circular arrow): ends the `pwsh` process (SIGTERM,
  then SIGKILL after a short grace period) and starts a fresh one.
- If `pwsh` exits (`exit`, crash), the terminal prints "Session ended" and
  **Restart Session** starts a new one.
- All commands are also in the editor's right-click menu under
  **Plugin Commands → RunPwsh**.
- **Open/closed state is remembered.** The panel is not opened on its own at
  first launch; open it with the toolbar button or **Plugins → RunPwsh →
  Toggle RunPwsh Panel**. From then on it comes back the way you left it
  (open stays open, closed stays closed, including closing it with the
  panel's X). No `pwsh` runs while the panel is closed. The state is kept in
  `runpwsh-plugin-prefs.json` in the plugin config folder.
- **Keyboard shortcuts:** the host ignores shortcuts proposed by plugins.
  Assign F5 / F8 (or any key) yourself under **Edit → Shortcut Mapper… →
  Plugins**.
- If no `pwsh` binary can be found, a banner appears with an **Install via
  Homebrew** button (runs `brew install powershell`, which also pulls in
  Homebrew's `dotnet`). If Homebrew is
  missing too, the banner points to <https://brew.sh>.
- **The console is a real, typeable terminal:** click into it and type
  directly — arrow-key history, tab completion and masked prompts
  (`Get-Credential`, `Read-Host -AsSecureString`, …) work as in any terminal,
  because the widget is SwiftTerm. The console always uses a fixed dark
  background with light text.

## The panel

![RunPwsh panel docked at the bottom](docs/panel-bottom.png)

The panel can be docked at the side or at the bottom of the window (as in the
screenshot). Use the dock buttons in the panel's title bar at the top right to
move it. Its own toolbar has four buttons, from left to right:

| Button | Action |
|---|---|
| Green play | **Run Script**: save and dot-source the current file |
| Green play in a rectangle | **Run Selection**: run the selection, or the current line |
| Gray square | **Stop**: Ctrl+C (greyed out while nothing is running) |
| Orange circular arrow | **Restart Session**: start a fresh `pwsh` |

Next to the buttons the panel shows the `pwsh` binary in use. The plugin's
main-toolbar icon (`resources/toolbar.png`, with a dark-mode variant) toggles
the panel.

## Dependencies

The plugin itself (Cocoa/AppKit, Foundation) has no third-party
dependencies. Since v2.0.0 it also embeds a small Swift bridge
(`swift/RunPwshTerminalBridge/`, its own SwiftPM package) around
[SwiftTerm](https://github.com/migueldeicaza/SwiftTerm) for the terminal
widget itself. SwiftTerm 1.2.0 is vendored in `vendor/SwiftTerm/`, so the
build needs no network access (see "Building" below). Security-relevant
behavior is documented in [SECURITY.md](SECURITY.md).
Beyond that, it shells out to `pwsh`, `/usr/bin/open`, and (only when the
user explicitly clicks "Install via Homebrew") `brew` — none of these are
build-time dependencies, just runtime executables the plugin looks for and,
in the `pwsh` case, offers to install.

## Structure

```
RunPwsh.macos/
├── CMakeLists.txt              Build configuration (produces RunPwsh.dylib;
│                                also shells out to `swift build` for
│                                swift/RunPwshTerminalBridge/ and links it in)
├── resources/
│   ├── toolbar.png              Main toolbar/menu-band icon (light mode)
│   └── toolbar_dark.png         Main toolbar/menu-band icon (dark mode)
├── docs/
│   └── panel-bottom.png         Screenshot used in this README
├── tests/
│   └── RunPwshSessionTests.mm   Unit tests for the session state machine
├── SECURITY.md                  Network hosts, executed programs, stored data
├── vendor/SwiftTerm/            Vendored SwiftTerm 1.2.0 (unmodified, MIT)
├── THIRD-PARTY-NOTICES.md       License of the bundled SwiftTerm library
├── vendor/
│   ├── NppPluginInterfaceMac.h  Unmodified copy of the plugin ABI from the host repo
│   └── README.md                Provenance/sync note for the vendored file
├── swift/
│   └── RunPwshTerminalBridge/   SwiftPM package: @objc wrapper around
│                                SwiftTerm's LocalProcessTerminalView (the
│                                actual terminal widget embedded in the panel)
└── src/
    ├── RunPwshPlugin.mm         Mandatory exports (setInfo/getName/getFuncsArray/
    │                            beNotified/messageProc), panel registration,
    │                            menu commands, auto-save-before-run, selection
    │                            text retrieval via Scintilla SCI_GETSELTEXT,
    │                            lazy persistent-session startup
    ├── RunPwshPanelView.h/.mm   Toolbar (Run Script / Run Selection / Stop /
    │                            Restart Session),
    │                            install-via-Homebrew banner, embedded
    │                            terminal (RunPwshTerminalBridge)
    ├── RunPwshPreferences.h/.mm Remembers whether the panel was open (JSON file)
    ├── RunPwshSession.h/.mm     Session state machine (Idle → Starting → Ready
    │                            ⇄ Running → Ended); "ready" = pwsh printed a prompt
    ├── RunPwshEngine.h/.mm      pwsh/brew discovery,
    │                            Homebrew install (non-interactive NSTask)
    └── RunPwshLocalization.h/.mm  DE/EN localization (same pattern as the
                                    Finder plugin's FinderLocalization)
```

## Running the unit tests

The session state machine has plain assert-style tests (no XCTest, no host
needed):

```sh
cmake -S . -B build
cmake --build build --target run_session_tests
```

Everything else (terminal, docking, focus, keyboard input) is verified by hand
in the running Nextpad++: open the panel, type, run a line and a selection,
Stop, Restart Session, hide and show the panel, and dock it at the side and at
the bottom.

## Known limitations

See [CHANGELOG.md](CHANGELOG.md). Notably: only one terminal session (no
terminal list like VS Code), and the panel is docked wherever the host puts it
(side or bottom, via the dock buttons in the panel's title bar).

## License

MIT — see [LICENSE](LICENSE). The bundled SwiftTerm library is also MIT
licensed, see [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md).
