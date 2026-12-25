# Linux Desktop Mods

Desktop tweaks for KDE Plasma 6 on Wayland, developed on Kubuntu 26.04. Publish to `origin` (`puigjoaco/linux-desktop-mods`) and fetch updates from the original project via `upstream`. Each tweak lives in its own folder with its own installer and rollback.

| Tweak | What it does |
| --- | --- |
| [Screenshot](screenshot/) | Meta+Shift+S / Print freeze the screen and copy a dragged region. Clipboard stack: Ctrl+Alt+C copies and Ctrl+Alt+S screenshots onto a stack, Ctrl+Alt+V pastes it all (oldest first), Ctrl+Alt+X clears it. Ctrl+Alt can stay held throughout. |
| [Mattux](mattux/) | Tray icon with the stack count. Its menu pastes or clears the stack and sets the new-stack-after-paste option, clipboard history, every shortcut above, and an on/off switch. |
| [Portapapeles](clipboard-panel/) | Meta+V opens a clipboard history panel with text and image cards in a stable order. Choosing a card copies it; you paste with Ctrl+V. |
| [Caps Lock](caps-lock-immediate/) | Caps Lock toggles on press for physical keyboards, with keyd crash recovery. |
| [inotify limits](inotify-limits/) | Raises inotify instances to 1024 and watches to 1048576 so many agent sessions, editors and watchers fit. |
| [KWin rules](kwin/) | Keeps WhatsApp Companion in the tray only. |
| [WhatsApp Companion stop](whatsapp-companion/) | Stops WhatsApp Companion without SIGBUS crashes, and starts it with remote debugging for scripts. |

## Install

```sh
sudo apt install git build-essential cmake pkg-config libwayland-dev libwayland-bin qt6-base-dev qt6-wayland libkf6guiaddons-dev liblayershellqtinterface-dev libkf6globalaccel-dev libkf6config-bin libkf6config-dev qdbus-qt6 libkf6service-bin kde-spectacle ydotool jq coreutils gawk sed grep perl util-linux systemd dbus-user-session libkf6statusnotifieritem-dev libkf6xmlgui-dev libkf6widgetsaddons-dev
sudo usermod -aG input "$USER"   # then log out and back in
systemctl --user enable --now ydotool.service
git clone https://github.com/puigjoaco/linux-desktop-mods.git
cd linux-desktop-mods
./screenshot/install.sh
./mattux/install.sh
```

The clipboard stack needs the `input` group (to see held keys and type copy/paste) and the ydotool user service. Each installer checks its requirements and prints the missing `apt` line before changing anything.

## Update

```sh
cd linux-desktop-mods && git pull
./screenshot/install.sh
./mattux/install.sh
```

## Tests

GitHub Actions builds the C++ tweaks and runs every unit and script test on each push to `main` and each pull request (`.github/workflows/ci.yml`). The harnesses that open windows are run by hand:

| Harness | Why it is not in CI |
| --- | --- |
| `screenshot/tests/stack-e2e.py` | Starts a private KWin with the installed Klipper and Konsole, reads the machine's keyboard devices and checks reaction times. |
| `screenshot/tests/stack-shutdown.py` | Starts a private KWin and hands the clipboard to services of the user's systemd. |
| `mattux/tests/isolated-ui.py` | Starts a private KWin with a mock screenshot service; needs `python3-dbus` and `python3-gi`. |
| `screenshot/tests/stack-live.py` | Types on the real desktop. Only the user runs it. |
| `screenshot/measurements/harness/` | Measures the installed capture on the real desktop; `run.py` injects keys and pointer moves through `sudo`. Only the user runs it. |

keyd and the kernel's inotify limits are not changed in tests: those scripts run against temporary folders.

## Uninstall

`./mattux/rollback.sh`, then `./screenshot/rollback.sh` (restores Spectacle's keys). Details are in each folder's README.
