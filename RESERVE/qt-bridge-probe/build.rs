use std::{env, path::PathBuf};

fn main() {
    let qt_dir = PathBuf::from(env::var("QT_DIR").expect("QT_DIR must point to the Qt installation"));
    let msvc_dir = qt_dir.join("lib");
    let include = qt_dir.join("include");

    for name in ["QtWidgets", "QtGui", "QtCore"] {
        println!("cargo:rustc-link-search=native={}", msvc_dir.display());
        println!("cargo:rustc-link-lib=dylib={name}");
        println!("cargo:rerun-if-changed={}", include.join(name).display());
    }

    cc::Build::new()
        .cpp(true)
        .file("src/qt_bridge.cpp")
        .include(&include)
        .include(include.join("QtWidgets"))
        .include(include.join("QtGui"))
        .include(include.join("QtCore"))
        .flag_if_supported("/std:c++17")
        .compile("poker_qt_bridge");

    println!("cargo:rerun-if-env-changed=QT_DIR");
}
