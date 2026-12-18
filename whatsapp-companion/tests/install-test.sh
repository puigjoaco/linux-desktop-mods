#!/bin/bash
# Runs install.sh and rollback.sh against a temporary HOME with a stub systemctl.
set -euo pipefail
dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
export HOME="$work/home" WHATSAPP_COMPANION_SYSTEMCTL="$work/systemctl"
unset XDG_CONFIG_HOME
printf '#!/bin/bash\necho "systemctl $*" >>"%s/systemctl.log"\n' "$work" >"$work/systemctl"
chmod +x "$work/systemctl"
bin="$HOME/.local/bin/whatsapp-companion-ctl"
dropin="$HOME/.config/systemd/user/app-whatsapp\\x2dcompanion@.service.d/clean-stop.conf"
old_dropin="$HOME/.config/systemd/user/app-whatsapp\\x2dcompanion@autostart.service.d/clean-stop.conf"
mkdir -p "${old_dropin%/*}" && cp "$dir/clean-stop.conf" "$old_dropin"
failures=0
expect() { # description, expected, actual
    if [[ $2 == "$3" ]]; then echo "ok   $1"; else echo "FAIL $1: expected [$2], got [$3]"; failures=$((failures + 1)); fi
}

bash -n "$dir/whatsapp-companion-ctl"
expect 'ctl parses' 0 $?
"$dir/install.sh" >/dev/null
expect 'ctl installed' 755 "$(stat -c %a "$bin")"
expect 'drop-in installed' same "$(cmp -s "$dir/clean-stop.conf" "$dropin" && echo same || echo different)"
expect 'drop-in stops only the main process' 'KillMode=mixed' "$(grep '^KillMode=' "$dropin")"
expect 'drop-in waits through the ctl' "ExecStop=%h/.local/bin/whatsapp-companion-ctl exec-stop \$MAINPID" "$(grep '^ExecStop=' "$dropin")"
expect 'older autostart-only drop-in removed' no "$([[ -e ${old_dropin%/*} ]] && echo yes || echo no)"
expect 'daemon reloaded' 'systemctl --user daemon-reload' "$(tail -n1 "$work/systemctl.log")"
expect 'help works' 0 "$("$bin" --help >/dev/null; echo $?)"
expect 'unknown command fails' 2 "$("$bin" nope >/dev/null 2>&1; echo $?)"
expect 'bad port rejected' 2 "$(WHATSAPP_COMPANION_APPIMAGE=/bin/true "$bin" cdp-start x >/dev/null 2>&1; echo $?)"
expect 'exec-stop with no pid returns' 0 "$(WHATSAPP_COMPANION_STOP_WAIT=1 "$bin" exec-stop >/dev/null 2>&1; echo $?)"
"$dir/rollback.sh" >/dev/null
expect 'rollback removes ctl' no "$([[ -e $bin ]] && echo yes || echo no)"
expect 'rollback removes drop-in dir' no "$([[ -e ${dropin%/*} ]] && echo yes || echo no)"

# The session installer in WhatsApp Companion Linux links ctl to the launcher.
app=${bin%-ctl}
ln -s "$HOME/build.test/launcher.cjs" "$app"
ln -s "$app" "$bin"
mkdir -p "${dropin%/*}"
echo preserved >"$dropin"
cp "$work/systemctl.log" "$work/before"
for script in install rollback; do
    if "$dir/$script.sh" >/dev/null 2>&1; then
        echo "FAIL $script accepted versioned launcher"
        failures=$((failures + 1))
    fi
    expect "$script leaves ctl" "$app" "$(readlink "$bin")"
    expect "$script leaves launcher" "$HOME/build.test/launcher.cjs" "$(readlink "$app")"
    expect "$script leaves drop-in" preserved "$(cat "$dropin")"
    expect "$script skips reload" same "$(cmp -s "$work/before" "$work/systemctl.log" && echo same || echo different)"
done

if ((failures)); then echo "$failures failed."; exit 1; fi
echo 'All passed.'
