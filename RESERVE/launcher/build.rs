use sha2::{Digest, Sha256};
use std::{env, fs, path::PathBuf, process::Command};

fn main() {
    let source = env::var("POKER_PAYLOAD_ZIP")
        .expect("POKER_PAYLOAD_ZIP must point to the packaged Qt runtime ZIP");
    let payload = fs::read(&source).expect("failed to read packaged Qt runtime ZIP");
    let digest = Sha256::digest(&payload);
    let hash = digest.iter().map(|byte| format!("{byte:02x}")).collect::<String>();

    let output = PathBuf::from(env::var("OUT_DIR").expect("OUT_DIR is missing"))
        .join("payload.zip");
    fs::write(&output, payload).expect("failed to embed packaged Qt runtime ZIP");

    println!("cargo:rustc-env=POKER_PAYLOAD_SHA256={hash}");
    println!("cargo:rerun-if-env-changed=POKER_PAYLOAD_ZIP");
    println!("cargo:rerun-if-changed={source}");
    let icon = PathBuf::from(env::var("CARGO_MANIFEST_DIR").unwrap())
        .join("../reference/assets/dice.ico");
    let rc_file = PathBuf::from(env::var("OUT_DIR").expect("OUT_DIR is missing"))
        .join("poker_app_icon.rc");
    let res_file = rc_file.with_extension("res");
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

}
