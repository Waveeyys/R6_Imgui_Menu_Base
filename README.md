# Wavey // Overlay

A modern, animated Dear ImGui overlay UI framework built with Win32 + DirectX 11 for Windows.

> **Note:** This repository is a **UI / menu base only**. It does not hook, inject into, or interact with any game. It is designed as a reusable menu framework and visual overlay base.

## Features

- **Custom modern UI** drawn with `ImDrawList` (no default ImGui widgets)
- **Transparent DX11 overlay** (layered window with chroma-key transparency)
- **Animated sidebar navigation** with:
  - Smooth sliding selection pill
  - Collapsible `Visuals` sub-tabs (`Players`, `Objects`)
  - Custom vector icons drawn without icon fonts
- **Attached child panels** that open beside the menu when clicking `>` arrows
- **Full page set:**
  - Visuals → Players (2-column Enemy ESP / Allies ESP cards)
  - Visuals → Objects (Drones, Probes, Claymores, Defuser, Bombs, Barbed Wire, Mute Jammer)
  - Aimbot (Activation + FOV cards)
  - Miscellaneous (Movement + Utility)
  - Free Camera (Camera + Controls)
  - Settings (Configuration + Appearance/About)
- **Theme system:** Violet, Crimson, Neon Cyan, Emerald — changes sidebar selection, accents, checkboxes, sliders, child panel borders, watermark, and FOV colors
- **Obfuscated `.config` save/load** (binary magic header + XOR, not intended for manual editing; shareable)
- **Animated gradient FOV circle** with:
  - Continuous spin
  - Toggleable fill + outline
  - Adjustable opacity
  - 4 gradient presets (Rainbow, Neon, Sunset, Crimson)
- **Smooth animations** using frame-rate-independent damping
- **Watermark** showing `WAVEY // OVERLAY | W4vers | HH:MM:SS`
- **Hotkeys:**
  - `F4` — show / hide menu
  - `END` — exit

## Requirements

- Windows 10 / 11
- Visual Studio 2022 (Desktop development with C++)
- CMake 3.16+
- GLFW not required (uses Win32 + DX11)
- Internet on first configure (CMake fetches Dear ImGui v1.91.0)

## Build

```powershell
cmake -S . -B build
cmake --build build --config Release
```

## Discord

https://discord.gg/qUm2SvMqRz

## Project Structure

```text
.
├── CMakeLists.txt
├── README.md
├── LICENSE
├── .gitignore
├── screenshots/
│   ├── menu.png
│   ├── visuals_players.png
│   ├── visuals_objects.png
│   ├── aimbot.png
│   ├── misc.png
│   ├── free_camera.png
│   └── settings.png
└── src/
    ├── main.cpp      # DX11 transparent overlay, window management, hotkeys
    ├── menu.cpp      # Custom UI, themes, animations, config system, FOV circle
    └── menu.h        # Menu / watermark / FOV / streamproof declarations
```

## Configuration

Configs are saved next to the executable as `<name>.config` using a 4-byte magic header (`R6CF`) followed by XOR-obfuscated key/value pairs.

- Create new configs in **Settings → Configuration → Create Config**
- Share `.config` files with others
- Set a default config via **Set Selected as Default**

## Screenshots

### Menu
![Menu](screenshots/menu.png)

### Visuals — Players
![Players](screenshots/visuals_players.png)

### Visuals — Objects
![Objects](screenshots/visuals_objects.png)

### Aimbot + FOV Circle
![Aimbot](screenshots/aimbot.png)

### Misc
![Miscellaneous](screenshots/misc.png)

### Free Camera
![Free Camera](screenshots/free_camera.png)

### Settings & Themes
![Settings](screenshots/settings.png)

## Credits

- **Wavey** (`W4vers`) — design, UI base
- [Dear ImGui](https://github.com/ocornut/imgui) by Omar Cornut

## License

MIT License
```
