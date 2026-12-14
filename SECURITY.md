# Security overview — RunPwsh

This document lists everything the plugin connects to, executes, reads and
stores. Version 4.0.2.

## Network

The plugin itself opens **no network connections** and has no telemetry,
update check or analytics. The build is fully offline (SwiftTerm is vendored
in `vendor/SwiftTerm/`; no fetch at build time, no prebuilt binaries).

The only network activity that can result from the plugin:

- **Optional, user-triggered:** the "Install via Homebrew" button runs
  `brew install powershell`. Homebrew contacts its own hosts
  (GitHub / Homebrew bottles and the PowerShell release download). The plugin
  does not choose or contact these hosts itself.
- Whatever the user's own PowerShell commands do inside the terminal panel.

## Executed programs

| What | When |
|------|------|
| `/bin/zsh -l -c "<lookup>"` (`command -v pwsh` / `command -v brew`) | Discovery of `pwsh` and `brew` via the login-shell PATH |
| Probing fixed paths: `/opt/homebrew/bin/pwsh`, `/usr/local/bin/pwsh`, `/usr/local/microsoft/powershell/7/pwsh`, `/usr/local/microsoft/powershell/7-preview/pwsh`, `/opt/homebrew/bin/brew`, `/usr/local/bin/brew` | Discovery (existence checks only) |
| `pwsh` in a pty via SwiftTerm `LocalProcessTerminalView` | One persistent interactive session per panel, started lazily; the editor script is run in it ("Run" saves the script and dot-sources it) |
| Session setup inside that `pwsh` (`-Command`, see `RunPwshSession.initCommand`) | Once per session: overrides `prompt`, subscribes to `PowerShell.OnIdle` (`-SupportEvent`), sets PSReadLine's `AddToHistoryHandler` (keeps PSReadLine's default history decision) the inline-prediction colour and an F12 key handler that empties the input line. These hooks only write invisible terminal escape sequences (OSC 7 / OSC 7710) so the panel knows when a command starts and when pwsh is idle; they read, store or send nothing else |
| `$SHELL -l -c 'printf %s "$PATH"'` (3 s timeout) | Merges the login-shell PATH into the pwsh environment |
| `/usr/bin/open <temp .command script>` | Only for "Open in Terminal": launches Terminal.app with an interactive `pwsh` |
| `brew install powershell` | Only on explicit user request |

No other processes are started. User-supplied paths are single-quote-escaped
when embedded in the temporary launch script.

## Read and stored data

- **Preferences:** `runpwsh-plugin-prefs.json` in the host's plugin config
  directory (`NPPM_GETPLUGINSCONFIGDIR`). It holds only the "panel was
  visible" flag; unknown keys are written back unchanged.
- **Temporary file:** `RunPwsh-launch-<UUID>.command` in
  `NSTemporaryDirectory()`, created for "Open in Terminal" (contains the
  working directory and the pwsh path).
- **Reads:** the host's `NSUserDefaults` key `language` (DE/EN UI), the
  active editor document (to run it), and the file system paths above.
- **Credentials:** none are stored, read or transmitted by the plugin.
  Anything entered (e.g. `Get-Credential`) stays inside the user's own
  `pwsh` session. The macOS Keychain is not used.

## Third-party code

SwiftTerm 1.2.0 (MIT), vendored unmodified in `vendor/SwiftTerm/` — see
`vendor/SwiftTerm/VENDORED.md` and `THIRD-PARTY-NOTICES.md`.

## Reporting

Please open an issue at https://github.com/ioso71/RunPwsh.macos/issues.
