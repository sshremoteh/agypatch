# Antigravity Patcher (`agypatch`)

A native Omarchy desktop GUI for checking, patching, and restoring Antigravity binaries using `manager.py`. Built with C++ and Qt Quick, following your Omarchy theme, Hyprland window rounding, and language live.

## Features

- Scans and displays real status for every detected Antigravity target:
  - **Antigravity CLI (system)** (`/usr/bin/agy`)
  - **Antigravity CLI (local)** (`~/.local/bin/agy.real`, when present)
  - **Antigravity Manager** (`/opt/Antigravity/resources/bin/language_server`)
  - **Antigravity IDE** and **Antigravity Extension**
- Updated `MANAGER_GATE_X64` signature for the current Linux x64 `language_server` (`mov rdx, [rsp+0x90]`).
- Async `QProcess` execution with live monospace activity log.
- Automatically elevates via `pkexec` when modifying root-owned system binaries.
- Follows Omarchy's live color palette (light and dark), Hyprland rounding, and English/Russian language catalogs.

## Keyboard Shortcuts

| Key | Action |
|---|---|
| `Up` / `Down` | Select target |
| `Space` | Patch selected target |
| `Shift + Space` | Restore selected backup |
| `A` | Patch all unpatched targets |
| `R` | Refresh target statuses |
| `?` | Show shortcuts overlay |
| `Q` | Quit |

## Build & Install

```bash
./bin/build
./bin/test
cmake --install build --prefix ~/.local
```

## CLI Usage (`manager.py`)

`manager.py` is bundled in the repository and can also be run standalone (Python standard library only):

```bash
python3 manager.py status
python3 manager.py patch manager
python3 manager.py --path-cli ~/.local/bin/agy.real status cli
```

## License

MIT
