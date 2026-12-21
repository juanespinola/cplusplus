// =====================================================================
// LOGICA DEL JUEGO -> se compila como libgame.so y se recarga en caliente.
// Cambia algo aca (color, velocidad, texto), guarda, y mira el juego:
// se actualiza sin cerrarse y el jugador sigue donde estaba.
// =====================================================================
#include "game.h"
#include "globals.h"
#include "char_letras.h"

#include <string>

const float PLAYER_SPEED = 250.0f;   // pixeles por segundo
const int   PLAYER_SIZE  = 20;

extern "C" void game_update(GameMemory* mem, float deltaTime)
{
    if (!mem->initialized)
    {
        mem->playerX = SCREEN_WIDTH / 2.0f;
        mem->playerY = SCREEN_HEIGHT / 2.0f;
        mem->initialized = true;
        mem->fear = 0.0f;
    }

    // Estado actual del teclado (como Input.GetKey en Unity).
    const Uint8* keys = SDL_GetKeyboardState(nullptr);

    if (keys[SDL_SCANCODE_ESCAPE]) mem->quit = true;

    float dx = 0, dy = 0;
    if (keys[SDL_SCANCODE_LEFT]  || keys[SDL_SCANCODE_A]) dx -= 1;
    if (keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_D]) dx += 1;
    if (keys[SDL_SCANCODE_UP]    || keys[SDL_SCANCODE_W]) dy -= 1;
    if (keys[SDL_SCANCODE_DOWN]  || keys[SDL_SCANCODE_S]) dy += 1;

    mem->playerX += dx * PLAYER_SPEED * deltaTime;
    mem->playerY += dy * PLAYER_SPEED * deltaTime;


    if(keys[SDL_SCANCODE_SPACE])
    {
        for(int i = 0; i < 5; i++)
        {
            if(!mem->bullets[i].active)
            {
                mem->bullets[i].rect = {
                    static_cast<int>(mem->playerX) - 5,
                    static_cast<int>(mem->playerY) - 10,
                    10,
                    20
                };
                mem->bullets[i].velocity.vx = 0.0f;
                mem->bullets[i].velocity.vy = -500.0f;
                mem->bullets[i].active = true;
                break; // solo una bala por pulsación en este frame
            }
        }
    }

    for (int i = 0; i < 5; ++i) {
        Bullet& b = mem->bullets[i];
        if (!b.active) continue;
        b.rect.x += static_cast<int>(b.velocity.vx * deltaTime);
        b.rect.y += static_cast<int>(b.velocity.vy * deltaTime);
        if (b.rect.y + b.rect.h < 0) b.active = false;
    }

    Position p = {}

    if(DistanceAB())

}

extern "C" void game_render(GameMemory* mem, SDL_Renderer* renderer)
{
    // fondo
    SDL_SetRenderDrawColor(renderer, 30, 40, 30, 255);
    SDL_RenderClear(renderer);

    // soldado (por ahora un cuadrado)
    SDL_Rect player = {
        (int)mem->playerX - PLAYER_SIZE / 2,
        (int)mem->playerY - PLAYER_SIZE / 2,
        PLAYER_SIZE, 
        PLAYER_SIZE
    };
    SDL_SetRenderDrawColor(renderer, 200, 180, 120, 255);
    SDL_RenderFillRect(renderer, &player);


    // enemigo
    Enemy enemy = {
        { 50, 50, 50, 50},
        { 0, 0 },
        true
    };

    SDL_SetRenderDrawColor(renderer, 200, 180, 120, 255);
    SDL_RenderFillRect(renderer, &enemy.rect);


    // bala
    SDL_SetRenderDrawColor(renderer, 200, 180, 120, 255);
    for (int i = 0; i < 5; ++i) {
        if (mem->bullets[i].active) {
            SDL_RenderFillRect(renderer, &mem->bullets[i].rect);
        }
    }


    SDL_Color white = {255, 255, 255, 255};
    // drawText(renderer, "HOT RELOAD", {50, 50}, 3, 2, white);

    std::string fps = "FPS " + std::to_string(mem->fps);
    drawText(renderer, fps.c_str(), {50, SCREEN_HEIGHT - 50}, 2, 2, white);
}
