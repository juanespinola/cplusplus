// =====================================================================
// HOST (el "escenario"): ventana, loop y memoria del juego.
// Nunca se recarga. Cada frame se fija si libgame_hot.so cambio;
// si cambio, la suelta y carga la nueva SIN perder GameMemory.
// =====================================================================
#include <SDL2/SDL.h>
#include <dlfcn.h>        // dlopen / dlsym / dlclose / dlerror
#include <filesystem>     // last_write_time
#include <iostream>
#include <string>

#include "game.h"
#include "globals.h"
#include "timer.h"

namespace fs = std::filesystem;

// Lo que tenemos "enchufado" de la .so en este momento.
struct GameApi
{
    void* handle = nullptr;
    GameUpdateFn update = nullptr;
    GameRenderFn render = nullptr;
    fs::file_time_type loadedTime;
};

void unloadGame(GameApi& api)
{
    if (api.handle) dlclose(api.handle);
    api.handle = nullptr;
    api.update = nullptr;
    api.render = nullptr;
}

bool loadGame(GameApi& api, const std::string& libPath)
{
    std::error_code ec;
    api.loadedTime = fs::last_write_time(libPath, ec);
    if (ec)
    {
        std::cout << "[host] no existe " << libPath << std::endl;
        return false;
    }

    api.handle = dlopen(libPath.c_str(), RTLD_NOW);
    if (!api.handle)
    {
        std::cout << "[host] dlopen: " << dlerror() << std::endl;
        return false;
    }

    api.update = (GameUpdateFn)dlsym(api.handle, "game_update");
    api.render = (GameRenderFn)dlsym(api.handle, "game_render");
    if (!api.update || !api.render)
    {
        std::cout << "[host] dlsym: " << dlerror() << std::endl;
        unloadGame(api);
        return false;
    }

    std::cout << "[host] logica cargada" << std::endl;
    return true;
}

bool libChanged(const GameApi& api, const std::string& libPath)
{
    std::error_code ec;
    fs::file_time_type t = fs::last_write_time(libPath, ec);
    return !ec && t != api.loadedTime;
}

int main(int argc, char* argv[])
{
    SDL_Init(SDL_INIT_VIDEO);

    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    SDL_CreateWindowAndRenderer(SCREEN_WIDTH, SCREEN_HEIGHT, 0, &window, &renderer);
    if (!renderer)
    {
        std::cout << "Error creando renderer: " << SDL_GetError() << std::endl;
        return 1;
    }
    SDL_SetWindowTitle(window, "Against the Triple Alliance");
    if (SDL_RenderSetVSync(renderer, 1))   // 0 = exito
    {
        std::cout << "Error setVSync: " << SDL_GetError() << std::endl;
    }

    // La .so esta al lado del ejecutable (build/linux/).
    char* basePath = SDL_GetBasePath();
    std::string libPath = std::string(basePath) + "libgame_hot.so";
    SDL_free(basePath);

    GameMemory memory = {};   // el estado vive ACA, en el host
    GameApi game;
    loadGame(game, libPath);

    Timer timer;
    SDL_Event event;

    while (!memory.quit)
    {
        // Hot reload: si la .so cambio, soltar la vieja y enchufar la nueva.
        if (libChanged(game, libPath))
        {
            unloadGame(game);
            loadGame(game, libPath);
        }

        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_QUIT) memory.quit = true;
        }

        timer.tick();
        memory.fps = timer.getFPS();

        if (game.update) game.update(&memory, timer.getDeltaTime());

        if (game.render)
        {
            game.render(&memory, renderer);
        }
        else
        {
            // sin logica cargada (ej: error al cargar): pantalla roja
            SDL_SetRenderDrawColor(renderer, 120, 0, 0, 255);
            SDL_RenderClear(renderer);
        }

        SDL_RenderPresent(renderer);
    }

    unloadGame(game);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
