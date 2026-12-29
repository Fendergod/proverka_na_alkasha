#![windows_subsystem = "windows"]

use std::{
    env,
    ffi::c_void,
    fs::{self, File},
    io::{self, Cursor},
    path::PathBuf,
    process::Command,
};

use zip::ZipArchive;

static PAYLOAD: &[u8] = include_bytes!(concat!(env!("OUT_DIR"), "/payload.zip"));

#[link(name = "user32")]
unsafe extern "system" {
    fn MessageBoxW(
        hwnd: *mut c_void,
        text: *const u16,
        caption: *const u16,
        flags: u32,
    ) -> i32;
}

fn main() {
    match launch() {
        Ok(code) => std::process::exit(code),
        Err(error) => {
            show_error(&error);
            std::process::exit(1);
        }
    }
}

fn launch() -> Result<i32, String> {
    let local_app_data = env::var_os("LOCALAPPDATA")
        .map(PathBuf::from)
        .unwrap_or_else(env::temp_dir);
    let runtime = local_app_data
        .join("PokerOfflineRust")
        .join("runtime")
        .join(env!("POKER_PAYLOAD_SHA256"));
    let executable = runtime.join("poker-offline-qt.exe");
    let ready_marker = runtime.join(".ready");

    if !ready_marker.is_file() || !executable.is_file() {
        if runtime.exists() {
            fs::remove_dir_all(&runtime)
                .map_err(|error| format!("Не удалось очистить старую папку: {error}"))?;
        }
        fs::create_dir_all(&runtime)
            .map_err(|error| format!("Не удалось создать папку приложения: {error}"))?;

        let mut archive = ZipArchive::new(Cursor::new(PAYLOAD))
            .map_err(|error| format!("Повреждён встроенный архив игры: {error}"))?;

        for index in 0..archive.len() {
            let mut entry = archive
                .by_index(index)
                .map_err(|error| format!("Не удалось прочитать файл архива: {error}"))?;
            let relative = entry
                .enclosed_name()
                .ok_or_else(|| "В архиве обнаружен недопустимый путь.".to_string())?
                .to_owned();
            let destination = runtime.join(relative);

            if entry.is_dir() {
                fs::create_dir_all(&destination)
                    .map_err(|error| format!("Не удалось создать папку: {error}"))?;
                continue;
            }

            if let Some(parent) = destination.parent() {
                fs::create_dir_all(parent)
                    .map_err(|error| format!("Не удалось создать папку файла: {error}"))?;
            }
            let mut output = File::create(&destination)
                .map_err(|error| format!("Не удалось создать файл игры: {error}"))?;
            io::copy(&mut entry, &mut output)
                .map_err(|error| format!("Не удалось распаковать файл игры: {error}"))?;
        }

        fs::write(&ready_marker, b"ready")
            .map_err(|error| format!("Не удалось завершить подготовку игры: {error}"))?;
    }

    let status = Command::new(&executable)
        .current_dir(&runtime)
        .status()
        .map_err(|error| format!("Не удалось запустить игровой модуль: {error}"))?;
    Ok(status.code().unwrap_or(1))
}

fn show_error(message: &str) {
    let text = format!(
        "Не удалось запустить Покер Офлайн.\n\n{message}\n\nПапка приложения: {}",
        env::var_os("LOCALAPPDATA")
            .map(PathBuf::from)
            .unwrap_or_else(env::temp_dir)
            .join("PokerOfflineRust")
            .display()
    );
    let text: Vec<u16> = text.encode_utf16().chain(std::iter::once(0)).collect();
    let title: Vec<u16> = "Покер Офлайн".encode_utf16().chain(std::iter::once(0)).collect();
    unsafe {
        MessageBoxW(std::ptr::null_mut(), text.as_ptr(), title.as_ptr(), 0x10);
    }
}
