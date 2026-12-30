cmake_minimum_required(VERSION 3.20)
project(against_triple_alliance LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(SDL2 REQUIRED CONFIG)
# Windows (MSYS2) trae el Config; Ubuntu 22.04 solo trae el .pc (pkg-config)
find_package(SDL2_image CONFIG QUIET)
if(NOT TARGET SDL2_image::SDL2_image)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(SDL2_IMAGE REQUIRED IMPORTED_TARGET SDL2_image)
    add_library(SDL2_image::SDL2_image ALIAS PkgConfig::SDL2_IMAGE)
endif()

# ---------------------------------------------------------------------
# game: la LOGICA, como biblioteca dinamica (libgame.so). Se recarga en caliente.
# ---------------------------------------------------------------------
add_library(game SHARED
    game.cpp
    char_letras.cpp
)
target_link_libraries(game PRIVATE SDL2::SDL2 SDL2_image::SDL2_image)
# Sin esto g++ puede marcar la .so como "no descargable" y dlclose
# no hace nada: seguirias viendo el codigo viejo sin ningun error.
target_compile_options(game PRIVATE -fno-gnu-unique)

# ---------------------------------------------------------------------
# host: el EJECUTABLE (ventana, loop, memoria). NO linkea game:
# la carga en tiempo de ejecucion con dlopen.
# ---------------------------------------------------------------------
add_executable(host
    main.cpp
    timer.cpp
)
if(TARGET SDL2::SDL2main)
    target_link_libraries(host PRIVATE SDL2::SDL2main)
endif()
target_link_libraries(host PRIVATE SDL2::SDL2 ${CMAKE_DL_LIBS})
