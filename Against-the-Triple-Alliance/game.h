#pragma once
#include <SDL2/SDL.h>
#include "types.h"

// =====================================================================
// CONTRATO entre el host (main.cpp) y la logica (libgame.so).
//
// GameMemory vive en el HOST: sobrevive a cada recarga de la .so.
// Reglas (ver main.txt):
//   - solo datos simples (int, float, bool, arrays, structs de eso)
//   - nada de punteros a objetos con virtual (su vtable vive en la .so vieja)
//   - nada de variables static/globales con estado dentro de la .so
//   - si cambias la FORMA de este struct, hay que reiniciar el host
//     (el script lo hace solo al guardar este archivo)
// =====================================================================

const int MAX_ENEMIES = 10;


struct GameMemory
{
    bool initialized;   // false la primera vez: game_update inicializa
    bool quit;          // la .so lo pone en true para cerrar el juego

    int fps;            // lo escribe el host, la .so lo dibuja


    Bullet bullets[5]{};
    Human player;
    Human enemies[MAX_ENEMIES]{};


    SDL_Texture* player_texture;
    SDL_Texture* enemy_texture;

};



// Firmas de las funciones que exporta la .so.
// extern "C": sin "name mangling", asi el host las encuentra por nombre con dlsym.
extern "C"
{
    void game_update(GameMemory* mem, float deltaTime);
    void game_render(GameMemory* mem, SDL_Renderer* renderer);
}

// Tipos "puntero a funcion" para guardar lo que devuelve dlsym.
typedef void (*GameUpdateFn)(GameMemory*, float);
typedef void (*GameRenderFn)(GameMemory*, SDL_Renderer*);
