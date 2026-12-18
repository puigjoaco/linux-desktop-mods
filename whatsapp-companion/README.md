# WhatsApp Companion: clean stop

Stops [WhatsApp Companion](https://github.com/puigjoaco/whatsapp-companion-linux) (AppImage) without SIGBUS crashes or DrKonqi "service failure" windows.

Electron's main process moves itself into its own systemd scope. A plain `systemctl --user stop` then kills the AppImage runtime and Electron's children but not the main process; the runtime unmounts `/tmp/.mount_*` under it and it dies with SIGBUS. This happened on every logout, reboot and scripted restart.

The fix sends SIGTERM only to Electron's main process. It closes its children, and the AppImage runtime then unmounts and exits by itself. Chromium's zygotes exit a moment after the main process, so the runtime's keepalive pipe is held until every process from the mount is gone:

- `clean-stop.conf` is a drop-in for every `app-whatsapp\x2dcompanion@….service` unit: the autostart unit made from `~/.config/autostart/whatsapp-companion.desktop`, and the units Plasma starts when Companion is opened from the app launcher. It sets `KillMode=mixed` plus an `ExecStop=` that waits for the runtime. Logout, reboot and `systemctl --user stop` are clean.
- `whatsapp-companion-ctl` is the command for scripts and agents:

| Command | What it does |
| --- | --- |
| `whatsapp-companion-ctl stop` | Closes every running Companion cleanly and waits until it is gone. |
| `whatsapp-companion-ctl start` | Starts the normal hidden Companion. |
| `whatsapp-companion-ctl cdp-start [PORT]` | Stops Companion, starts it hidden with remote debugging on `127.0.0.1` (a free port by default) in the unit `whatsapp-companion-cdp`, and prints the port. The window is never shown. |
| `whatsapp-companion-ctl cdp-stop` | Closes the debugging instance cleanly and starts the normal one. |
| `whatsapp-companion-ctl status` | Lists Companion processes and units. |

It also unmounts leftover `/tmp/.mount_Whats*` mounts from earlier crashes.

## Install

Use these scripts only for the standalone AppImage. The versioned session launcher manages the same command paths. Both installation and rollback stop before making changes if either command is a symlink.

```sh
./whatsapp-companion/install.sh
```

It needs `curl` for `cdp-start`. It copies the command to `~/.local/bin` and the drop-in to `~/.config/systemd/user/` (removing the older autostart-only copy), then reloads systemd. `./whatsapp-companion/rollback.sh` removes both. `tests/install-test.sh` checks both scripts against a temporary home.

Check after a stop: `coredumpctl list --since -5min` shows no `whatsapp-companion` entries.

Tested on Kubuntu 26.04 with systemd 259 and WhatsApp Companion 0.3.1.
