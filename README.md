# huz-c62manip

[日本語](./README_jp.md)

Application manipulator for Huz on HuC62 chipset Emulation System

A GUI application that sets up and launches the emulator (`huz`). You can play and develop without touching environment variables or configuration files. The screens are in Japanese.

This is an unofficial project made by fans. It is not affiliated with, endorsed by, or supported by the rights holders of the original hardware and software. Company and product names belong to their respective owners. No original ROM, SDK binary or manual is included.

## Repositories
| Repository | Contents | License |
|---|---|---|
| [huz-c62emu](https://github.com/nekonekotaiyaki/huz-c62emu) | The emulator, `huz` | GPLv3 or later |
| **huz-c62manip** | GUI application for settings and launching | GPLv3 or later |
| [huz-c62env](https://github.com/nekonekotaiyaki/huz-c62env) | ROMs, configuration templates, and `make_huz.sh`, which collects everything | GPLv3 or later |
| [huz-c62dev](https://github.com/nekonekotaiyaki/huz-c62dev) | Development tools (compiler, assembler, linker, debugger) | GPLv3 or later |
| [huz-c62sdk](https://github.com/nekonekotaiyaki/huz-c62sdk) | Libraries, headers and sample games that go into your game | zlib |
| [huz-c62tool](https://github.com/nekonekotaiyaki/huz-c62tool) | Image, audio and movie converters, and the CD image builder | GPLv3 or later |

To play or to write a game, start from [huz-c62env](https://github.com/nekonekotaiyaki/huz-c62env): its `make_huz.sh` collects the output of every repository into one `huz/` folder that is ready to use.

## Features
- **Play:** starts with `bios.bin`. A menu appears
- **Develop:** starts with `rom.bin` and waits for the debugger (`huzdb`)
- **Command prompt for development:** opens a command prompt with `huz/bin` on the PATH
- **CD:** registers `.cde` files in a list to choose from. You can also drop them on the window
- **Changing discs:** changes or ejects the CD while the machine runs. A disc dropped while it runs is inserted at once
- **Reset:** restarts what is running in "play"
- **Pad:** assigns the keyboard or a controller to 1P and 2P by actually pressing the buttons
- **Save data:**
  - Makes as many cards as you like and swaps them (128KB each)
  - Backs up the internal memory and all cards, and restores them later. The state before restoring is also backed up automatically
  - To list, copy or delete the saves of each game, use the file maintenance (ファイルメンテナンス) in the menu of `bios.bin`

## Usage
Put `manip.exe` in the `huz` folder (the one with `bin/`, `rom/` and `user/`) and start it.
`tools/make_huz.sh` in huz-c62env makes that folder.

    manip                       # uses the folder of the executable
    manip <huz folder>          # to give the place

## Configuration files
| File | Contents |
|---|---|
| `user/play.cfg` | Settings of "play" (a configuration file of `huz`) |
| `user/dev.cfg` | Settings of "develop" (same) |
| `user/manip.cfg` | List of CDs |
| `user/cards/` | The cards you made. To rename or delete one, handle the file directly |
| `user/backup/` | Backups, one folder per date and time. Delete a folder when you no longer need it |
| `user/huz.log` | Output of `huz` when run by "play" |

Only the CD, pad and card parts of `play.cfg` and `dev.cfg` are rewritten (`control`, used to change discs, is added if missing). Other items keep what you edited by hand.
Comments are lost when a file is rewritten.

The mouse and the multitap cannot be set up on the screen. If they are written in the configuration file, they are used as they are.

## Build
In the UCRT64 shell of MSYS2:

    pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-SDL2
    tools/rebuild.sh

This makes `bin/manip.exe`. The font and the pictures are inside the executable.

## License
GNU General Public License v3.0 or later (GPL-3.0-or-later). You may use this under the terms of version 3, or, at your option, any later version. It comes with no warranty.
See [`LICENSE`](./LICENSE) for the full text.

The licenses of third-party software are in [`THIRD_PARTY_LICENSES.txt`](./THIRD_PARTY_LICENSES.txt).

(C)2026 Huz Project

---
*This document is an English translation of [README_jp.md](./README_jp.md). In case of any discrepancy, the Japanese version takes precedence.*
