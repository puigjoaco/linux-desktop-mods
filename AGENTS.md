# Linux Desktop Mods

Este proyecto mantiene los ajustes de KDE Plasma en Linux. Publica en `origin` (`puigjoaco/linux-desktop-mods`) y recibe las actualizaciones del proyecto original por `upstream`. Envía al proyecto `102-Linux-Crash-Watch` los errores y caídas de Linux que aparezcan aquí; este proyecto es solo para los mods.

En el texto original rigen las reglas generales donde haya conflicto.

- Antes de crear un PR autorizado, verifica que el repositorio base sea `puigjoaco/linux-desktop-mods`. No uses una herramienta que elija el original sin dejarte confirmar el destino. Al integrar cambios del original comprueba si ya incluyen aportes propios.
- No ejecutes `screenshot/tests/stack-live.py`: enfoca una ventana e inyecta teclas, lo que prohíbe `comandos.md`. Si hace falta esa prueba, deja al usuario el comando exacto.
- Antes de cambiar, instalar o revertir ajustes del escritorio, lee `reglas/ajustes.md`.
- Antes de probar entrada o portapapeles, abrir ventanas de prueba o recuperar una pantalla en negro, lee `reglas/pruebas.md`.

El texto que sigue viene del proyecto original.

---

# Agent rules for desktop-config

- When testing, never inject keyboard or pointer input (ydotool, uinput, evdev writes, fake-input) into the user's live desktop session, and never leave a window open there that grabs the keyboard. Installing or running the tweaks themselves, which use ydotool, is fine. `screenshot/tests/stack-live.py` injects live keys: run it only when the user asks and is at the desktop.
- Drive input-dependent UI tests in the isolated nested-KWin harness (`screenshot/tests/stack-e2e.py`). Other live checks are read-only (D-Bus queries, screenshots) or done by the user.
- Ctrl+Alt+F1–F12 switches the virtual terminal and blanks the desktop. If the screen goes blank, check `cat /sys/class/tty/tty0/active` and run `loginctl activate <session>`.
