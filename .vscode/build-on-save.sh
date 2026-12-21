#!/usr/bin/env bash
# Hot reload para un proyecto CMake con dos targets:
#   - "host"  : ejecutable (ventana, loop, estado). No se recarga.
#   - "game"  : libreria dinamica (libgame.so) con la logica. Se recarga en caliente.
#
# Al guardar:
#   - main.cpp / game.h / globals.h / timer.* / CMake -> recompila todo y REINICIA el host
#     (son cosas que usa el host, o la forma de GameMemory).
#   - cualquier otro .cpp / .h -> recompila solo "game" y publica libgame_hot.so;
#     el host nota que cambio y la recarga sin cerrarse.
#
# Uso: build-on-save.sh <carpeta-del-proyecto>

cd "$1" || exit 1
PROYECTO="$(pwd)"
BUILD="build/linux"
HOST="$BUILD/host"
LIB="$BUILD/libgame.so"
LIB_HOT="$BUILD/libgame_hot.so"   # la que carga el host
PID_HOST=""

cerrar_host() {
    if [ -n "$PID_HOST" ] && kill -0 "$PID_HOST" 2>/dev/null; then
        kill "$PID_HOST"
        wait "$PID_HOST" 2>/dev/null
    fi
    PID_HOST=""
}

host_corriendo() {
    [ -n "$PID_HOST" ] && kill -0 "$PID_HOST" 2>/dev/null
}

abrir_host() {
    if [ ! -x "$HOST" ]; then
        echo "[aviso] no encontre $HOST (¿el target se llama 'host'?)"
        return
    fi
    # Se ejecuta desde la carpeta del proyecto: las rutas relativas
    # (por ejemplo "assets/soldado.png") se buscan desde ahi.
    (cd "$PROYECTO" && exec "$PROYECTO/$HOST") &
    PID_HOST=$!
    echo "[host abierto] $HOST"
}

# Copia la .so recien compilada y la "publica" con mv, que es atomico:
# el host nunca ve un archivo a medio escribir.
publicar_lib() {
    if [ ! -f "$LIB" ]; then
        echo "[aviso] no encontre $LIB (¿el target se llama 'game'?)"
        return 1
    fi
    cp "$LIB" "$LIB_HOT.tmp" && mv -f "$LIB_HOT.tmp" "$LIB_HOT"
}

configurar_si_hace_falta() {
    if [ ! -f "$BUILD/build.ninja" ]; then
        cmake --preset linux
    fi
}

build_todo() {
    echo "[compilando] todo $(date +%H:%M:%S)"
    configurar_si_hace_falta
    if cmake --build --preset linux && publicar_lib; then
        echo "[listo]"
        cerrar_host
        abrir_host
    else
        echo "[listo] (con errores: el host no se reinicia)"
    fi
}

build_game() {
    echo "[compilando] game $(date +%H:%M:%S)"
    configurar_si_hace_falta
    if cmake --build --preset linux --target game && publicar_lib; then
        echo "[listo] (hot reload)"
        host_corriendo || abrir_host
    else
        echo "[listo] (con errores: se mantiene la version anterior)"
    fi
}

trap cerrar_host EXIT
trap "exit" INT TERM   # si matan la tarea, salir (y EXIT cierra el host)

build_todo

while read -r archivo; do
    case "$archivo" in
        */main.cpp|*/game.h|*/globals.h|*/timer.cpp|*/timer.h|*CMakeLists.txt|*CMakePresets.json) build_todo ;;
        *.cpp|*.h) build_game ;;
    esac
done < <(inotifywait -m -r -q -e close_write -e moved_to --exclude '/build/' --format '%w%f' .)
