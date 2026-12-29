unsafe extern "C" {
    fn poker_qt_probe_run() -> i32;
}

fn main() {
    let result = unsafe { poker_qt_probe_run() };
    std::process::exit(result);
}
