// swift-tools-version:5.1
//
// Vendored copy of SwiftTerm 1.2.0 (upstream commit
// 55e7cdbeb3f41c80cce7b8a29ce9d17e214b2e77), reduced to the library target.
// The upstream fuzzing executable, tests, demo app and docs are omitted.
// See VENDORED.md.

import PackageDescription

let package = Package(
    name: "SwiftTerm",
    platforms: [
        .iOS(.v13),
        .macOS(.v10_15)
    ],
    products: [
        .library(name: "SwiftTerm", targets: ["SwiftTerm"]),
    ],
    dependencies: [],
    targets: [
        .target(name: "SwiftTerm", dependencies: [], path: "Sources/SwiftTerm"),
    ]
)
