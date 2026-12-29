use std::{env, path::PathBuf};

fn main() {
    let qt_dir = PathBuf::from(env::var("QT_DIR").expect("QT_DIR must point to Qt 6"));
    let include = qt_dir.join("include");
    let lib = qt_dir.join("lib");
    println!("cargo:rustc-link-search=native={}", lib.display());
    println!("cargo:rustc-link-lib=dylib=winmm");
    for name in ["Qt6Widgets", "Qt6Gui", "Qt6Core"] {
        println!("cargo:rustc-link-lib=dylib={name}");
    }
    cc::Build::new()
        .cpp(true)
        .file("src/qt_bridge.cpp")
        .include(&include)
        .include(include.join("QtWidgets"))
        .include(include.join("QtGui"))
        .include(include.join("QtCore"))
        .flag_if_supported("/std:c++17")
        .flag_if_supported("/utf-8")
        .flag_if_supported("/Zc:__cplusplus")
        .flag_if_supported("/permissive-")
        .compile("poker_qt_widgets");
    println!("cargo:rerun-if-env-changed=QT_DIR");
    println!("cargo:rerun-if-changed=src/qt_bridge.cpp");
}
