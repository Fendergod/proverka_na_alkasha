# Rust port architecture decision

## Source UI technology

The original desktop UI is PyQt6/Qt Widgets, not QML. Its widget tree, layout policies, custom-painted controls, and QSS styles are part of the required behavior and appearance.

## Viable implementation route

Use a Rust executable and keep game state, scoring, validation, persistence, settings, and application logic in Rust. Recreate the original Qt Widgets surface through a small C++ Qt Widgets compatibility layer called from Rust.

Reason: the maintained CXX-Qt project bridges Rust and Qt and supports Rust-defined QObject types inside Qt applications, but its own project documentation describes direct QWidgets support as limited: C++ Qt Widgets code can consume Rust QObject subclasses, while CXX-Qt does not provide a complete Rust API for the QWidgets surface. A pure QML replacement would change the original UI technology and would not be a faithful widget-for-widget port.

## Build requirements

A Windows build therefore needs:
- Rust stable toolchain;
- MSVC C++ build tools and CMake;
- Qt 6 Widgets development libraries and runtime deployment;
- a narrow C++ shim for QWidget/QGridLayout/QLabel/QDialog/custom-painted widgets;
- Rust-owned model and all game/application logic.

The build pipeline must install or provision the same Qt major version and architecture, compile the shim, link the Rust executable, and package the Qt runtime DLLs/plugins beside the EXE (or deploy them in an application bundle). A successful Cargo-only build without Qt Widgets is not evidence that the faithful port builds.

## Fidelity rule

Do not replace the original widget tree with egui or QML merely to obtain a quick executable. Preserve the original Qt widget hierarchy and object names, reproduce the QSS and custom-painted controls, and compare the resulting Windows screenshots against the original at identical display sizes and orientations.

## References

- CXX-Qt getting started: https://kdab.github.io/cxx-qt/book/getting-started/index.html
- CXX-Qt project capability comparison: https://github.com/KDAB/cxx-qt
- Qt's current comparison of Rust bindings: https://www.qt.io/blog/rust-bindings-cxx-qt-vs-qt-bridge
