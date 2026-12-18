#!/bin/bash
# Install whatsapp-companion-ctl and the clean-stop drop-in for Companion's units.
set -euo pipefail
source_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
systemctl_cmd=${WHATSAPP_COMPANION_SYSTEMCTL:-systemctl} # tests only: a stub
bin="$HOME/.local/bin/whatsapp-companion-ctl"
# The versioned session launcher owns both links, even during an update.
if [[ -L "$bin" || -L "${bin%-ctl}" ]]; then
    echo "Companion launcher links found. Leave the versioned installation intact." >&2
    exit 1
fi
# The template drop-in covers the autostart unit and units started from the app launcher.
dropin="${XDG_CONFIG_HOME:-$HOME/.config}/systemd/user/app-whatsapp\\x2dcompanion@.service.d/clean-stop.conf"
old_dropin="${XDG_CONFIG_HOME:-$HOME/.config}/systemd/user/app-whatsapp\\x2dcompanion@autostart.service.d/clean-stop.conf"

install -D -m 755 -- "$source_dir/whatsapp-companion-ctl" "$bin"
echo "Installed $bin"
install -D -m 644 -- "$source_dir/clean-stop.conf" "$dropin"
echo "Installed $dropin"
if [[ -e $old_dropin ]]; then
    rm -f -- "$old_dropin"
    rmdir -- "${old_dropin%/*}" 2>/dev/null || true
    echo "Removed the older $old_dropin"
fi
"$systemctl_cmd" --user daemon-reload
echo 'Stop Companion with: whatsapp-companion-ctl stop'
