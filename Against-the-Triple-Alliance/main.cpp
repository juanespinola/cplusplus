// =====================================================================
// HOST (el "escenario"): ventana, loop y memoria del juego.
// Nunca se recarga. Cada frame se fija si libgame_hot.(so|dll) cambio;
// si cambio, la suelta y carga la nueva SIN perder GameMemory.
//
// "Fotocopia": nunca cargamos libgame_hot directamente, sino una COPIA con
// nombre unico (libgame_loaded_N). Asi el original queda libre para que el
// script lo reemplace, aunque Windows o el depurador (gdb) bloqueen la copia.
// =====================================================================
#include <SDL2/SDL.h>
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
    int version = 0;          // para que cada copia tenga nombre distinto
    fs::path loadedCopy;      // la copia que esta cargada ahora
};

void unloadGame(GameApi& api)
{
    // SDL_LoadObject/LoadFunction/UnloadObject: SDL usa dlopen en Linux
    // y LoadLibrary en Windows, asi el host compila en los dos.
    if (api.handle) SDL_UnloadObject(api.handle);
    api.handle = nullptr;
    api.update = nullptr;
    api.render = nullptr;

    // Ya soltada, la copia se puede borrar. Si el depurador todavia la
    // tiene abierta, falla sin drama: se borra al arrancar la proxima vez.
    if (!api.loadedCopy.empty())
    {
        std::error_code ec;
        fs::remove(api.loadedCopy, ec);
        api.loadedCopy.clear();
    }
}

// Borra copias que quedaron de sesiones anteriores.
void removeOldCopies(const fs::path& dir)
{
    std::error_code ec;
    for (const fs::directory_entry& entry : fs::directory_iterator(dir, ec))
    {
        if (entry.path().filename().string().rfind("libgame_loaded_", 0) == 0)
        {
            std::error_code ignored;
            fs::remove(entry.path(), ignored);
        }
    }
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

    // Fotocopia: libgame_hot.dll -> libgame_loaded_<N>.dll (al lado)
    fs::path original(libPath);
    fs::path copy = original.parent_path() /
        ("libgame_loaded_" + std::to_string(api.version++) + original.extension().string());
    fs::copy_file(original, copy, fs::copy_options::overwrite_existing, ec);
    if (ec)
    {
        std::cout << "[host] no pude copiar la lib: " << ec.message() << std::endl;
        return false;
    }
    api.loadedCopy = copy;

    api.handle = SDL_LoadObject(copy.string().c_str());
    if (!api.handle)
    {
        std::cout << "[host] SDL_LoadObject: " << SDL_GetError() << std::endl;
        return false;
    }

    api.update = (GameUpdateFn)SDL_LoadFunction(api.handle, "game_update");
    api.render = (GameRenderFn)SDL_LoadFunction(api.handle, "game_render");
    if (!api.update || !api.render)
    {
        std::cout << "[host] SDL_LoadFunction: " << SDL_GetError() << std::endl;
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
    SDL_CreateWindowAndRenderer(SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_RESIZABLE, &window, &renderer);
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

    // La lib esta al lado del ejecutable (build/linux/ o build/windows/).
#ifdef _WIN32
    const char* libName = "libgame_hot.dll";
#else
    const char* libName = "libgame_hot.so";
#endif
    char* basePath = SDL_GetBasePath();
    std::string libPath = std::string(basePath) + libName;
    SDL_free(basePath);

    GameMemory memory = {};   // el estado vive ACA, en el host
    GameApi game;
    removeOldCopies(fs::path(libPath).parent_path());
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
