use sha2::{Digest, Sha256};
use std::{env, fs, path::PathBuf};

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
}
