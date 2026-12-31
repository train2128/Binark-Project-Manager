<div align="center">

<img src="Assets/logo_colored.png" width="96" alt="Binark logo">

# Binark - Project Manager

**Plan projects, track their work, and keep notes and Claude Code sessions in one place, all on your own computer.**

[![Release](https://img.shields.io/github/v/release/train2128/Binark-Project-Manager?color=2563eb)](https://github.com/train2128/Binark-Project-Manager/releases/latest)
[![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)
[![Windows](https://img.shields.io/badge/Windows-installer-0078D6?logo=windows&logoColor=white)](https://github.com/train2128/Binark-Project-Manager/releases/latest)
[![Linux](https://img.shields.io/badge/Linux-deb%20%7C%20AppImage%20%7C%20tar.gz-1793D1?logo=linux&logoColor=white)](https://github.com/train2128/Binark-Project-Manager/releases/latest)
![Qt](https://img.shields.io/badge/Qt-6.9%2B-41cd52?logo=qt&logoColor=white)
![C++20](https://img.shields.io/badge/C%2B%2B-20-00599c?logo=cplusplus&logoColor=white)

[!["Buy Me A Coffee"](https://www.buymeacoffee.com/assets/img/custom_images/orange_img.png)](https://buymeacoffee.com/cheriff)

<img src="docs/screenshots/board.png" alt="The board: projects by status, with links between them" width="900">

</div>

Binark is a native C++/Qt Quick desktop app for people who juggle many projects. It holds what each project is,
what's left to do on it, the notes and sketches around it, and the Claude Code sessions you had about it.
There are no accounts and no servers, and nothing leaves your machine.

## Features

- **Board:** projects in Idea, Active and Waiting columns. Hold a card to move it, drop it on Archive when it's done, or see how projects connect on the links map.
- **Project page:** a spec sheet (current and next version, GitHub link, code folder) and a tracker for tasks, bugs, client requests, feedback and upgrades.
- **Notes, meetings and a canvas:** Markdown notes, meeting minutes for client work, and a canvas with a pen, shapes, text and zones for sketches.
- **Claude Code sessions:** paste a `claude --resume …` command once, give it a name, then copy it back with one click, together with the `cd` into the project folder. It works for bash, cmd and PowerShell.
- **A folder for AI agents:** everything is also kept as plain Markdown files in `~/Binark`, so Claude Code or any other agent can read your plans and add tasks. Edits made there show up in the app within seconds.
- **Inbox and quick capture:** jot a thought from anywhere and sort it later. `bug:`, `idea:` and `@project` file it as you type.
- **Search everything** with `Ctrl K`, plus Paper and Night themes and a tablet mode with bigger touch targets.
- **Private by design:** a local SQLite database, with no telemetry and no sign-in.

<table>
  <tr>
    <td><img src="docs/screenshots/project.png" alt="A project page with its spec sheet and tracker"></td>
    <td><img src="docs/screenshots/sessions.png" alt="Saved Claude Code sessions"></td>
  </tr>
  <tr>
    <td align="center">Project page: spec sheet and tracker</td>
    <td align="center">Saved Claude Code sessions</td>
  </tr>
  <tr>
    <td colspan="2"><img src="docs/screenshots/night.png" alt="The board in the Night theme"></td>
  </tr>
  <tr>
    <td colspan="2" align="center">Night theme</td>
  </tr>
</table>

## Download

Get the latest build from the [Releases page](https://github.com/train2128/Binark-Project-Manager/releases/latest).
Every package brings its own Qt, so nothing else needs to be installed.

| System | File | How to install |
|---|---|---|
| Debian, Ubuntu, Mint, Pop!_OS | `binark-project-manager_<version>_amd64.deb` | `sudo apt install ./binark-project-manager_<version>_amd64.deb` |
| Any Linux | `Binark-Project-Manager-<version>-x86_64.AppImage` | `chmod +x Binark-Project-Manager-*.AppImage` and run it |
| Any Linux, no install | `binark-project-manager-<version>-linux-x86_64.tar.gz` | Unpack it and run `bin/binark-project-manager`. `./install.sh` adds it to your menu. |
| Windows 10 and 11 | `Binark-Project-Manager-Setup-<version>.exe` | Run the installer. It also updates an older version in place. |

The Linux builds need an x86-64 system with glibc 2.38 or newer (Debian 13, Ubuntu 24.04, Fedora 39 and later).

The Windows installer needs 64-bit Windows 10 (version 1809 or newer) or Windows 11, and asks for administrator rights
because it installs to Program Files. It isn't code-signed, so Windows SmartScreen may warn you the first time:
click **More info → Run anyway**. You can check the download against `SHA256SUMS-windows.txt` on the Releases page.

## Where your data lives

| | Linux | Windows |
|---|---|---|
| Database and settings | `~/.local/share/binark-project-manager/` | `%LOCALAPPDATA%\binark-project-manager\` |
| Markdown folder for AI agents | `~/Binark/` | `%USERPROFILE%\Binark\` |

Updating or uninstalling never touches either folder. To back up, copy them. To move the Markdown folder or switch it
off, use Settings. Set `BINARK_HOME` to keep everything in one folder instead, for example on a USB stick.

## The folder for AI agents

```
Binark/
  AGENTS.md                     how an agent should use these files (CLAUDE.md points to it)
  Overview.md                   all projects, with the code folder of each
  Inbox.md
  Projects/<name>/Project.md    status, versions, GitHub, folders
  Projects/<name>/Tasks.md      tasks, bugs and requests, as a checklist
  Projects/<name>/Notes/*.md    plans and notes
  Projects/<name>/Sessions.md, Meetings.md, Canvas.md
  Archive/<name>/
```

**Copy prompt** in Settings, or **Copy prompt for AI** in a project's ⋯ menu, gives you text to paste to an agent.
Binark takes over only the fields that were edited, so a change you make in the app at the same moment is kept.
Removing a line doesn't delete anything; the line comes back. To delete something, write `[-]` in a task's box,
or put `delete: yes` at the top of a note. If Binark was closed, it picks up the edits the next time it starts.

## Keyboard

| Shortcut | |
|---|---|
| `Ctrl K` | Search |
| `Ctrl N` | New project |
| `Ctrl Shift S` | Save a Claude session |
| `Ctrl 1` `2` `3` | Board, Inbox, Sessions |
| `Ctrl ,` | Settings |
| `Ctrl Alt N` | Quick capture. On Windows this works from anywhere. On Linux, add a shortcut that runs `binark-project-manager --capture`. |

## Building from source

You need Qt 6.9 or newer (from [qt.io](https://www.qt.io/download-qt-installer) or your distribution), CMake 3.21+,
Ninja and a C++20 compiler.

```sh
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH=~/Qt/6.11.2/gcc_64
cmake --build build
./build/app/binark-project-manager
```

Packages:

```sh
scripts/build-linux.py              # .deb, .AppImage and .tar.gz in dist/ (needs dpkg-dev)
scripts/build-linux.py appimage     # or just one of: deb, appimage, tar
```

```powershell
scripts\build-windows.ps1           # dist\Binark-Project-Manager-Setup-<version>.exe (Qt MinGW kit and Inno Setup 6)
```

Tests:

```sh
cmake -S . -B build -G Ninja -DBINARK_TESTS=ON -DCMAKE_PREFIX_PATH=<Qt>
cmake --build build && ctest --test-dir build
```

The project also opens in Qt Creator as it is.

## Project layout

| Folder | What it holds |
|---|---|
| `core/` | Records, the local database, queries, the Markdown format, the canvas geometry. Needs Qt Core and SQL only. |
| `core/queries.*` | Every query: the SQL, and the named lists the interface shows |
| `app/src/` | The app's C++: data for QML (`workspace`), the Markdown folder (`mirror`), the canvas, system integration (`platform`) |
| `app/theme/` | `theme.qrc`: colours and sizes (`theme.json`), icons, logos and fonts |
| `app/ui/forms/` | How each screen looks: `.ui.qml` forms without logic |
| `app/ui/screens/`, `dialogs/` | What each screen does. `BoardPage.qml` drives `BoardPageForm.ui.qml`, and so on. |
| `app/ui/controls/` | Shared building blocks: buttons, fields, cards, lists, dragging |
| `tests/` | Core, Markdown folder and interface tests |
| `scripts/`, `installer/` | Packaging for Linux and Windows |

## Support

Binark is free and open source. If it saves you time, you can buy me a coffee:

[!["Buy Me A Coffee"](https://www.buymeacoffee.com/assets/img/custom_images/orange_img.png)](https://buymeacoffee.com/cheriff)

Bug reports and ideas are welcome in [Issues](https://github.com/train2128/Binark-Project-Manager/issues).

## License

[MIT](LICENSE). Binark uses [Qt](https://www.qt.io) under the GNU LGPL v3 and the Noto Sans fonts under the
SIL Open Font License 1.1 (`app/theme/fonts/OFL.txt`).
