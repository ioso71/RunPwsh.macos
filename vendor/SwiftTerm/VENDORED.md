# Vendored SwiftTerm

- Upstream: https://github.com/migueldeicaza/SwiftTerm
- Version: 1.2.0, commit `55e7cdbeb3f41c80cce7b8a29ce9d17e214b2e77`
- License: MIT (see `LICENSE`)
- Contents: `Sources/SwiftTerm` copied unmodified from that commit.
  `Package.swift` is a reduced version (library target only; the upstream
  fuzzing executable, tests, demo app and docs are not included).

It is vendored so the plugin builds fully offline (no SwiftPM fetch).
To update: replace `Sources/SwiftTerm` with the new upstream source, update
the version/commit above, and re-check `RunPwshTerminalBridge.swift`.
