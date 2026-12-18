# Pruebas del escritorio

- Pide autorización antes de abrir cualquier ventana visible de prueba en el escritorio real. Limítate allí a observación pasiva o a comprobar los efectos de las acciones del usuario. Instalar una utilidad que usa entrada sintética no autoriza a inyectarla durante una prueba.
- Para comprobar atajos y la pila con entrada simulada usa KWin anidado con `screenshot/tests/stack-e2e.py` y sigue antes el particular general `kde.md`. Comprueba que el guion cree un HOME temporal y verifique que su bus interior de `dbus-run-session` no permita activaciones antes de iniciar KDE. Si no puedes aislar HOME y ese bus interior, no lo ejecutes. Comprueba que la entrada va al simulador del entorno aislado. Para acotar a los atajos usa `QRO_SHORTCUT_ONLY=1`.
- Ante una pantalla negra sigue la comprobación de terminal virtual del original. Confirma la sesión gráfica del usuario antes de reactivarla.
