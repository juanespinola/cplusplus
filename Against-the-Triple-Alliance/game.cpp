// =====================================================================
// LOGICA DEL JUEGO -> se compila como libgame.so y se recarga en caliente.
// Cambia algo aca (color, velocidad, texto), guarda, y mira el juego:
// se actualiza sin cerrarse y el jugador sigue donde estaba.
// =====================================================================
#include "game.h"
#include "globals.h"
#include "char_letras.h"

#include <cstdio>
#include <string>
#include "math.h"
#include <algorithm>

#include <SDL2/SDL_image.h>

const float PLAYER_SPEED = 250.0f;   // pixeles por segundo
const int   PLAYER_SIZE  = 20;

const int   BULLET_WIDTH  = 10;
const int   BULLET_HEIGHT = 20;
const float BULLET_SPEED = 500.0f;

const float ENEMY_SPEED = 100.0f;

const float MAX_FEAR = 100.0f;
const float FEAR_GAIN_PER_SEC = 35.0f;
const float FEAR_DECAY_PER_SEC = 12.0f;

const float LENGTH_FACING_LINE = 30.0f;

static void renderFacingLine(SDL_Renderer *renderer, const Human &h)
{
    float m = PLAYER_SIZE / 2.0f;
    float inicioX = h.pos.x + h.facing.x * m;
    float inicioY = h.pos.y + h.facing.y * m;

    float finX = h.pos.x + h.facing.x * (m + LENGTH_FACING_LINE);
    float finY = h.pos.y + h.facing.y * (m + LENGTH_FACING_LINE);

    
    SDL_RenderDrawLine(
        renderer, 
        static_cast<int>(inicioX), 
        static_cast<int>(inicioY), 
        static_cast<int>(finX), 
        static_cast<int>(finY)
    );
}

// temporal
static void sync_rect(Human &human)
{
    human.rect.x = (int)human.pos.x - PLAYER_SIZE / 2;
    human.rect.y = (int)human.pos.y - PLAYER_SIZE / 2;
}


extern "C" void game_update(GameMemory* mem, float deltaTime)
{
    if (!mem->initialized)
    {
        mem->player = {
            { 0, 0, 20, 20},
            { SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f },
            { 100.0f, 100.0f, 0.0f },
            { 0.0f, 0.0f },
            true,
            { 0, -1 }
        };

        mem->initialized = true;
        
        for(int i = 0; i < MAX_ENEMIES; i++)
        {
            Human &enemy = mem->enemies[i];
            // if (!enemy.isActive) continue;
            enemy.rect.w = 20;
            enemy.rect.h = 20;
            enemy.pos.x = 100.0f + i*100;
            enemy.pos.y = 100.0f;
            enemy.stats = { 100, 100, 0};
            enemy.velocity = { 0.0f, 0.0f };
            enemy.isActive = true;
            enemy.facing = { 0, -1 };
        }
    }

    // Estado actual del teclado (como Input.GetKey en Unity).
    const Uint8* keys = SDL_GetKeyboardState(nullptr);

    if (keys[SDL_SCANCODE_ESCAPE]) mem->quit = true;

    float dx = 0, dy = 0;
    if (keys[SDL_SCANCODE_LEFT]  || keys[SDL_SCANCODE_A]) dx -= 1;
    if (keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_D]) dx += 1;
    if (keys[SDL_SCANCODE_UP]    || keys[SDL_SCANCODE_W]) dy -= 1;
    if (keys[SDL_SCANCODE_DOWN]  || keys[SDL_SCANCODE_S]) dy += 1;

    Vec2 dir = Normalize({ dx, dy });

    mem->player.pos.x += dir.x * PLAYER_SPEED * deltaTime;
    mem->player.pos.y += dir.y * PLAYER_SPEED * deltaTime;

    if(dx != 0 || dy != 0) mem->player.facing = dir;
    

    if(keys[SDL_SCANCODE_SPACE])
    {
        // se generan las balas
        for(int i = 0; i < 5; i++)
        {
            if(!mem->bullets[i].isActive)
            {
                mem->bullets[i].pos = mem->player.pos;
                mem->bullets[i].rect = { 0, 0, BULLET_WIDTH, BULLET_HEIGHT };
                mem->bullets[i].velocity.x = mem->player.facing.x * BULLET_SPEED; // facing da hacia donde mira y hacia donde debe salir
                mem->bullets[i].velocity.y = mem->player.facing.y * BULLET_SPEED;
                mem->bullets[i].isActive = true;
                break; // solo una bala por pulsación en este frame
            }
        }
    }

    // recorre el array de las balas y las manda en base a la ubicacion del cuadrado
    for (int i = 0; i < 5; ++i) {
        Bullet &b = mem->bullets[i];
        if (!b.isActive) continue;

        // pos manda (float, no pierde decimales); rect la copia para dibujar
        b.pos.x += b.velocity.x * deltaTime;
        b.pos.y += b.velocity.y * deltaTime;
        b.rect.x = static_cast<int>(b.pos.x) - BULLET_WIDTH / 2;
        b.rect.y = static_cast<int>(b.pos.y) - BULLET_HEIGHT / 2;

        bool limitScreen =
            b.rect.y + b.rect.h < 0 ||      // arriba
            b.rect.y > SCREEN_HEIGHT ||     // abajo
            b.rect.x + b.rect.w < 0 ||      // izquierda
            b.rect.x > SCREEN_WIDTH;        // derecha

        if (limitScreen) 
        {
            b.isActive = false;
            continue;
        }

        for(int j = 0; j < MAX_ENEMIES; j++)
        {
            Human &enemy = mem->enemies[j];
            if(enemy.isActive && IsWithinRadius({b.pos.x, b.pos.y }, { static_cast<float>(enemy.pos.x), static_cast<float>(enemy.pos.y) }, 15.0f ))
            {
                enemy.isActive = false;
                enemy.stats.health -= 25.0f;
                b.isActive = false;
                break;
            }
        }
    }

    bool areEnemyClose = false;
    for(int k = 0; k < MAX_ENEMIES; k++)
    {
        Human& enemy = mem->enemies[k];
        if(enemy.isActive && mem->player.isActive && IsWithinRadius( {mem->player.pos.x, mem->player.pos.y }, { static_cast<float>(enemy.pos.x), static_cast<float>(enemy.pos.y) }, 150.0 ))
        {
            areEnemyClose = true;
        } 
        
        if(enemy.isActive)
        {
            float toPlayerX = mem->player.pos.x - enemy.pos.x;
            float toPlayerY = mem->player.pos.y - enemy.pos.y;

            Vec2 toPlayerNormalize = Normalize({ toPlayerX, toPlayerY });
            enemy.pos.x += toPlayerNormalize.x * ENEMY_SPEED * deltaTime;
            enemy.pos.y += toPlayerNormalize.y * ENEMY_SPEED * deltaTime;
            enemy.facing = toPlayerNormalize;
        }
        sync_rect(enemy);
        
    }

    if(areEnemyClose)
    {
        mem->player.stats.fear += FEAR_GAIN_PER_SEC * deltaTime;
    } 
    else 
    {
        mem->player.stats.fear -= FEAR_DECAY_PER_SEC * deltaTime;
    }
    mem->player.stats.fear = std::clamp(mem->player.stats.fear, 0.0f, MAX_FEAR);
    sync_rect(mem->player);
    
}

extern "C" void game_render(GameMemory* mem, SDL_Renderer* renderer)
{
    if(!mem->player_texture)
    {
        mem->player_texture = IMG_LoadTexture(renderer, "assets/prueba/player/soldier1_machine.png");
        if(mem->player_texture == nullptr)
        {
            std::printf("[game] no pude cargar: %s\n", IMG_GetError());
        }
    }
    

    // fondo
    SDL_SetRenderDrawColor(renderer, 30, 40, 30, 255);
    SDL_RenderClear(renderer);

    // se disenha el player
    SDL_SetRenderDrawColor(renderer, 200, 180, 120, 255);
    // SDL_RenderFillRect(renderer, &mem->player.rect);
    SDL_RenderCopy(renderer, mem->player_texture, nullptr, &mem->player.rect);
  

    //crea la linea que indica su direccion
    renderFacingLine(renderer, mem->player);
    // enemigo
    SDL_SetRenderDrawColor(renderer, 200, 180, 120, 255);
    for (int i = 0; i < MAX_ENEMIES; ++i) {
        if (mem->enemies[i].isActive) {
            SDL_RenderFillRect(renderer, &mem->enemies[i].rect);
        }
    }


    // bala
    SDL_SetRenderDrawColor(renderer, 200, 180, 120, 255);
    for (int i = 0; i < 5; ++i) {
        if (mem->bullets[i].isActive) {
            SDL_RenderFillRect(renderer, &mem->bullets[i].rect);
        }
    }


    SDL_Color white = {255, 255, 255, 255};

    char player_fear[32];
    std::snprintf(player_fear, sizeof(player_fear), "FEAR %.1f", mem->player.stats.fear);
    drawText(renderer, player_fear, {50, 50}, 3, 2, white);

    std::string fps = "FPS " + std::to_string(mem->fps);
    drawText(renderer, fps.c_str(), {50, SCREEN_HEIGHT - 50}, 2, 2, white);
}
