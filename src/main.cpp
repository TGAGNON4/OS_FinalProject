#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_image.h>

#include "types.h"
#include "render.h"
#include "procinfo.h"

int main(int argc, char **argv)
{
    (void)argc; // to stop compile errors.
    (void)argv;

    // Initialize SDL subsystems used by this app.
    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER);
    IMG_Init(IMG_INIT_PNG);
    TTF_Init();

    // Create window and renderer.
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_CreateWindowAndRenderer(WIDTH, HEIGHT, 0, &window, &renderer);
    SDL_SetWindowTitle(window, "Task Manager");

    // All app state is stored in one struct passed to update/render helpers.
    AppData app = {};
    initialize(renderer, &app);

    SDL_Event event;
    bool running = true;
    while (running) {
        // Wait briefly for input, then continue so periodic refresh still runs.
        int result = SDL_WaitEventTimeout(&event, 100);
        if (result) {
            if (event.type == SDL_QUIT) {
                running = false;
            } else {
                handleEvent(&event, renderer, &app);
            }
        }

        // Refresh data at fixed cadence.
        uint32_t now = SDL_GetTicks();
        if (now - app.last_refresh_ms >= REFRESH_MS) {
            refresh(renderer, &app);
            app.last_refresh_ms = now;
        }

        // Draw latest frame.
        render(renderer, &app);
    }

    // Clean shutdown.
    quit(&app);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    TTF_Quit();
    IMG_Quit();
    SDL_Quit();
    return 0;
}
