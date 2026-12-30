#!/usr/bin/env bash
# Hot reload para un proyecto CMake con dos targets:
#   - "host"  : ejecutable (ventana, loop, estado). No se recarga.
#   - "game"  : libreria dinamica (libgame.so / libgame.dll) con la logica. Se recarga en caliente.
#
# Al guardar:
#   - main.cpp / game.h / globals.h / timer.* / CMake -> recompila todo y REINICIA el host
#     (son cosas que usa el host, o la forma de GameMemory).
#   - cualquier otro .cpp / .h -> recompila solo "game" y publica libgame_hot.(so|dll);
#     el host nota que cambio, saca una copia (libgame_loaded_N) y carga esa,
#     sin cerrarse.
#
# Funciona en Linux y en Windows (bash de MSYS2, toolchain UCRT64).
#
# Si cerras la ventana del juego, la tarea termina. Si el juego se cae (crash),
# la tarea sigue: arreglas, guardas, y se vuelve a abrir.
#
# Uso: build-on-save.sh <carpeta-del-proyecto> [--sin-host]
#   --sin-host : compila y vigila, pero NO abre el juego (lo abre el depurador, F5).

# --- Plataforma -------------------------------------------------------
# $OSTYPE es una variable de bash (no necesita ningun programa en el PATH).
case "$OSTYPE" in
    msys*|cygwin*) WINDOWS=1 ;;
    *)             WINDOWS=0 ;;
esac

if [ "$WINDOWS" = 1 ]; then
    # Bash de MSYS2 lanzado desde VS Code: el PATH puede no tener /usr/bin
    # (y entonces "find" seria el find.exe de Windows). Ponemos primero
    # las herramientas de MSYS2 y el toolchain UCRT64 (g++, cmake, ninja, SDL2.dll).
    export PATH="/ucrt64/bin:/usr/bin:$PATH"
    PRESET="windows"
    EXE=".exe"
    EXT="dll"
else
    PRESET="linux"
    EXE=""
    EXT="so"
fi

SIN_HOST=0
[ "$2" = "--sin-host" ] && SIN_HOST=1

cd "$1" || exit 1
PROYECTO="$(pwd)"
BUILD="build/$PRESET"
HOST="$BUILD/host$EXE"
LIB="$BUILD/libgame.$EXT"
LIB_HOT="$BUILD/libgame_hot.$EXT"   # la que carga el host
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
    [ "$SIN_HOST" = 1 ] && return   # el host lo abre el depurador
    if [ ! -f "$HOST" ]; then
        echo "[aviso] no encontre $HOST (¿el target se llama 'host'?)"
        return
    fi
    # Se ejecuta desde la carpeta del proyecto: las rutas relativas
    # (por ejemplo "assets/soldado.png") se buscan desde ahi.
    (cd "$PROYECTO" && exec "$PROYECTO/$HOST") &
    PID_HOST=$!
    echo "[host abierto] $HOST"
}

# Copia la lib recien compilada y la "publica" con mv, que es atomico:
# el host nunca ve un archivo a medio escribir.
# El host no carga libgame_hot directamente (carga una copia), asi que nadie
# la deja bloqueada. Solo puede coincidir justo con el instante en que el
# host la esta copiando: por eso se reintenta unas veces.
publicar_lib() {
    if [ ! -f "$LIB" ]; then
        echo "[aviso] no encontre $LIB (¿el target se llama 'game'?)"
        return 1
    fi
    cp "$LIB" "$LIB_HOT.tmp" || return 1
    for intento in 1 2 3 4 5; do
        mv -f "$LIB_HOT.tmp" "$LIB_HOT" 2>/dev/null && return 0
        sleep 0.2
    done
    echo "[aviso] no pude reemplazar $LIB_HOT (¿algo la tiene abierta?)"
    rm -f "$LIB_HOT.tmp"
    return 1
}

configurar_si_hace_falta() {
    if [ ! -f "$BUILD/build.ninja" ]; then
        cmake --preset "$PRESET"
    fi
}

build_todo() {
    # Con el depurador, el host.exe esta abierto por gdb: no se puede
    # reescribir ni reiniciar desde aca. Se recompila solo la logica.
    if [ "$SIN_HOST" = 1 ] && [ "$PRIMERA_VEZ" = 0 ]; then
        echo "[aviso] cambiaste algo del host: reinicia la depuracion (Ctrl+Shift+F5)"
        build_game
        return
    fi
    echo "[compilando] todo $(date +%H:%M:%S)"
    configurar_si_hace_falta
    # Cerrar el host ANTES de compilar: en Windows un .exe abierto
    # esta bloqueado y el linker no lo puede reescribir.
    [ "$WINDOWS" = 1 ] && cerrar_host
    if cmake --build --preset "$PRESET" && publicar_lib; then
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
    if cmake --build --preset "$PRESET" --target game && publicar_lib; then
        echo "[listo] (hot reload)"
        host_corriendo || abrir_host
    else
        echo "[listo] (con errores: se mantiene la version anterior)"
    fi
}

# --- Vigilar archivos -------------------------------------------------
# Imprime una ruta por cada cambio detectado.
#   - Linux con inotifywait: avisos instantaneos del sistema.
#   - Windows (o sin inotify-tools): "polling", mira cada medio segundo
#     que archivos son mas nuevos que una marca de tiempo.
vigilar() {
    if command -v inotifywait >/dev/null 2>&1; then
        inotifywait -m -r -q -e close_write -e moved_to --exclude '/build/' --format '%w%f' .
        return
    fi

    # $$ = numero de este proceso: si hay dos copias del script, no se pisan la marca.
    local marca="$BUILD/.marca_vigilar_$$"
    trap 'rm -f "$marca" "$marca.nueva"' EXIT
    mkdir -p "$BUILD"
    touch "$marca"
    while sleep 0.5; do
        touch "$marca.nueva"
        cambios=$(find . -path ./build -prune -o -type f \
            \( -name '*.cpp' -o -name '*.h' -o -name CMakeLists.txt -o -name CMakePresets.json \) \
            -newer "$marca" -print)
        mv -f "$marca.nueva" "$marca"
        [ -z "$cambios" ] && continue
        # Varios archivos a la vez (ej: "guardar todo"): una sola compilacion.
        # Si alguno pide recompilar todo, gana ese.
        todo=$(echo "$cambios" | grep -E '/(main\.cpp|game\.h|globals\.h|types\.h|timer\.cpp|timer\.h|CMakeLists\.txt|CMakePresets\.json)$' | head -n 1)
        echo "${todo:-$(echo "$cambios" | head -n 1)}"
    done
}

trap cerrar_host EXIT
trap "exit" INT TERM   # si matan la tarea, salir (y EXIT cierra el host)

# Si el host termino SOLO (no lo cerramos nosotros):
#   - salio con 0 (cerraste la ventana) -> terminar la tarea
#   - salio con otro codigo (crash)     -> avisar y seguir vigilando
revisar_host() {
    if [ -n "$PID_HOST" ] && ! kill -0 "$PID_HOST" 2>/dev/null; then
        wait "$PID_HOST"
        local codigo=$?
        PID_HOST=""
        if [ "$codigo" = 0 ]; then
            echo "[host cerrado] fin de la tarea"
            exit 0
        fi
        echo "[aviso] el host termino con error ($codigo). Arregla y guarda: se vuelve a abrir."
    fi
}

# Restos del truco viejo (renombrar la DLL a un costado): ya no se usan.
rm -f "$BUILD"/libgame_old_*."$EXT" "$BUILD"/.marca_vigilar "$BUILD"/.marca_vigilar.nueva 2>/dev/null

PRIMERA_VEZ=1
build_todo
PRIMERA_VEZ=0

while true; do
    # read -t 1: espera un cambio como mucho 1 segundo; si no llega ninguno,
    # aprovecha para fijarse si cerraste la ventana.
    if read -r -t 1 archivo; then
        case "$archivo" in
            */main.cpp|*/game.h|*/globals.h|*/types.h|*/timer.cpp|*/timer.h|*CMakeLists.txt|*CMakePresets.json) build_todo ;;
            *.cpp|*.h) build_game ;;
        esac
    elif [ $? -le 128 ]; then
        break   # se corto el vigilante (no fue timeout)
    fi
    revisar_host
done < <(vigilar)
