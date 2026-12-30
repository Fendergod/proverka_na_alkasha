use std::{env, fs, path::PathBuf, process::Command};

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
    let icon = PathBuf::from(env::var("CARGO_MANIFEST_DIR").unwrap())
        .join("../reference/assets/dice.ico");
    let out = PathBuf::from(env::var("OUT_DIR").expect("OUT_DIR is missing"));
    let rc_file = out.join("poker_app_icon.rc");
    let res_file = out.join("poker_app_icon.res");
    let icon_path = icon.display().to_string().replace('\\', "/");
    fs::write(&rc_file, format!("IDI_ICON1 ICON \"{}\"\n", icon_path))
        .expect("failed to write Windows icon resource script");
    let status = Command::new("llvm-rc.exe")
        .arg("/nologo")
        .arg(format!("/fo{}", res_file.display()))
        .arg(&rc_file)
        .status()
        .expect("LLVM Windows resource compiler llvm-rc.exe is required");
    assert!(status.success(), "failed to compile the original application icon");
    println!("cargo:rustc-link-arg={}", res_file.display());
    println!("cargo:rerun-if-changed={}", icon.display());
    println!("cargo:rerun-if-env-changed=QT_DIR");
    println!("cargo:rerun-if-changed=src/qt_bridge.cpp");
}
