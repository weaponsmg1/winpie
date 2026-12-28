# WinPie

![Banner](https://github.com/user-attachments/assets/dc5bd5f3-b630-4d97-9a0f-e3e496b3a6c1)

A lightweight, hardware-accelerated C++ radial launcher for Windows 10 & Windows 11 featuring a native Fluent Design interface inspired by GNOME Pie and Fly-Pie.

# Features
- **Hardware-Accelerated Renderer** — Built with Direct2D 1.1, Direct3D 11, DirectComposition, DirectWrite, and WIC for smooth, crisp animations and multi-monitor Per-Monitor DPI support.
- **Two Menu Modes**:
  - **Fluent Node Chain** — Nested circular node menus connected by breadcrumb trails (arbitrary folder depth).
  - **Fluent Radial Pie** — Refreshed Windows 11 radial slice wheel with icons and labels.
- **Native Windows 11 / 10 Settings UI** — Mica backdrop on Windows 11 with automatic dark/light fallback on Windows 10.
- **Themes & Theme Studio** — 7 built-in themes (including auto Windows Light/Dark + system accent sync), custom theme creation with live preview, and JSON import/export.
- **Windows Icon Picker** — Pick icons from native Windows system icons (`imageres.dll` / `shell32.dll`), Segoe Fluent / MDL2 icons, or custom `.ico` / `.png` / `.exe` files.
- **Custom Hotkey Binding & Menu Folder** — Bind any global hotkey and choose any root folder for your menu.

# Install
- Download `WinPie.exe` from [Releases](https://github.com/weaponsmg1/winpie/releases) and run it
- Press **Alt + Space** to open the menu (customizable in Settings)
- Click **Settings** in the overlay or double-click the tray icon to configure everything
- *(Optional)* Enable **Start with Windows** in Settings or from the tray menu

# Add Apps and Categories
When you first run WinPie, a menu folder (`C:\WinPie` by default, changeable in Settings) is created automatically.

- Manage categories, apps (`.exe`, `.lnk`, `.url`, `.bat`), and custom icons directly in **Settings → Menu & Icons**, or edit folders directly in File Explorer.
- Nested subfolders automatically open as chained submenus.

# Screenshots

### Fluent Node Chain
![Node Chain](assets/nodechain.png)

### Nested Submenu
![Nested Submenu](assets/nodechain-nested.png)

### Native Fluent Settings
![Settings General](assets/settings-general.png)

### Theme Studio & Live Preview
![Theme Studio](assets/settings-studio.png)

### Menu & Windows Icons
![Menu & Icons](assets/settings-icons.png)

# Build from Source
- Open `WinPie.sln` in **Visual Studio 2022** (Desktop development with C++ / `v143` toolset, C++20)
- Build **Release | x64**

# License
Licensed under the [GNU General Public License v3.0](LICENSE).
