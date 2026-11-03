// swift-tools-version:5.7
//
// RunPwshTerminalBridge — thin Swift/Obj-C bridge around SwiftTerm's
// LocalProcessTerminalView, so the (Objective-C++) RunPwsh plugin can embed a
// real terminal widget instead of a read-only NSTextView + separate input
// field. Built as its own SwiftPM package (not folded into the main CMake
// ObjC++ target) because CMake's native Swift language support is flaky
// outside Xcode's own toolchain; the main CMakeLists.txt instead shells out
// to `swift build` for this package as a custom pre-build step and links the
// resulting dynamic library — see the "Swift terminal bridge" section in
// ../../CMakeLists.txt.
//
// IMPORTANT: this file uses the vendored SwiftTerm 1.2.0. The call sites in
// RunPwshTerminalBridge.swift were checked against the real 1.2.0 source
// (v2.0.1); if the pin is ever bumped, re-check them against the new source.
import PackageDescription

let package = Package(
    name: "RunPwshTerminalBridge",
    platforms: [.macOS(.v12)],
    products: [
        // Dynamic library so the ObjC++ plugin dylib can link/dlopen it at
        // runtime rather than needing to statically re-link Swift's runtime
        // into a MODULE library (which -Wl,-undefined,dynamic_lookup makes
        // awkward). See CMakeLists.txt's "install_plugin" target: this
        // library is copied next to RunPwsh.dylib and found via @loader_path.
        .library(name: "RunPwshTerminalBridge", type: .dynamic, targets: ["RunPwshTerminalBridge"]),
    ],
    dependencies: [
        // SwiftTerm 1.2.0, vendored in vendor/SwiftTerm (see VENDORED.md
        // there) so the build needs no network access. If the vendored copy
        // is ever updated, re-check RunPwshTerminalBridge.swift against the
        // new source.
        .package(path: "../../vendor/SwiftTerm"),
    ],
    targets: [
        .target(
            name: "RunPwshTerminalBridge",
            dependencies: [.product(name: "SwiftTerm", package: "SwiftTerm")],
            swiftSettings: [
                // Generates an Obj-C compatibility header
                // (.build/.../RunPwshTerminalBridge-Swift.h) that
                // RunPwshPanelView.mm imports directly — the whole point of
                // this package. Requires every @objc-exposed symbol in
                // RunPwshTerminalBridge.swift to be reachable from Obj-C
                // (NSObject subclass, @objc members only using
                // Obj-C-representable types).
                .unsafeFlags([
                    "-emit-objc-header-path",
                    "\(URL(fileURLWithPath: #filePath).deletingLastPathComponent().path)/include/RunPwshTerminalBridge-Swift.h",
                ])
            ]
        ),
    ]
)
