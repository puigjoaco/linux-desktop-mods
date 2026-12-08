#!/bin/bash
# Install whatsapp-companion-ctl and the clean-stop drop-in for Companion's autostart unit.
set -euo pipefail
source_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
systemctl_cmd=${WHATSAPP_COMPANION_SYSTEMCTL:-systemctl} # tests only: a stub
bin="$HOME/.local/bin/whatsapp-companion-ctl"
dropin="${XDG_CONFIG_HOME:-$HOME/.config}/systemd/user/app-whatsapp\\x2dcompanion@autostart.service.d/clean-stop.conf"

install -D -m 755 -- "$source_dir/whatsapp-companion-ctl" "$bin"
echo "Installed $bin"
install -D -m 644 -- "$source_dir/clean-stop.conf" "$dropin"
echo "Installed $dropin"
"$systemctl_cmd" --user daemon-reload
echo 'Stop Companion with: whatsapp-companion-ctl stop'
