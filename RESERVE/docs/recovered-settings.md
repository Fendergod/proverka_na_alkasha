# Recovered settings behavior

Settings are read from `%APPDATA%\PokerDesktop\poker_settings.json` as UTF-8 JSON.
If reading fails or the stored value is not a JSON object, defaults are used.

Confirmed defaults:
- `muted`: false
- `theme`: `light`
- `orientation`: `landscape`
- `auto_step`: false
- `key_sound`: false

The corresponding accessors read these keys from the settings object. The source also has explicit setters/save logic for the settings; preserve the exact key names and values in the Rust port.
