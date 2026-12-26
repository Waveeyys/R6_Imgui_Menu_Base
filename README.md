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

## Screenshots

### Menu
![Menu](screenshots/Menu.png)

### Visuals — Players
![Players](screenshots/Visuals_Players_tab.png)
### Visuals — Objects
![Players](screenshots/Visuals_Objects_tab.png)

### Aimbot + FOV Circle
![Aimbot](screenshots/Aimbot_tab.png)

### Misc
![Miscellaneous](screenshots/Misc_tab.png)

### FreeCamera
![FreeCamera](screenshots/FreeCamera_Tab.png)

### Settings & Themes
![Settings](screenshots/Settings_Tab.png)
