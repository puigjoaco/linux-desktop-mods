#!/bin/bash
# Remove whatsapp-companion-ctl and the clean-stop drop-in.
set -euo pipefail
systemctl_cmd=${WHATSAPP_COMPANION_SYSTEMCTL:-systemctl} # tests only: a stub
bin="$HOME/.local/bin/whatsapp-companion-ctl"
dropin="${XDG_CONFIG_HOME:-$HOME/.config}/systemd/user/app-whatsapp\\x2dcompanion@autostart.service.d/clean-stop.conf"

rm -f -- "$dropin" "$bin"
rmdir -- "${dropin%/*}" 2>/dev/null || true
"$systemctl_cmd" --user daemon-reload
echo 'Removed. The autostart unit stops with systemd defaults again.'
