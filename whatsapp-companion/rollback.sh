#!/bin/bash
# Remove whatsapp-companion-ctl and the clean-stop drop-in.
set -euo pipefail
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

rm -f -- "$dropin" "$old_dropin" "$bin"
rmdir -- "${dropin%/*}" "${old_dropin%/*}" 2>/dev/null || true
"$systemctl_cmd" --user daemon-reload
echo 'Removed. Companion units stop with systemd defaults again.'
