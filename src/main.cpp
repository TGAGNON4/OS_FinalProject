#include <iostream>
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_image.h>
#include "types.h"
#include "render.h"
#include "procinfo.h"

int main(int /*argc*/, char * /*argv*/[])
{
    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER);
    IMG_Init(IMG_INIT_PNG);
    TTF_Init();

    SDL_Window   *window;
    SDL_Renderer *renderer;
    SDL_CreateWindowAndRenderer(WIDTH, HEIGHT, 0, &window, &renderer);
    SDL_SetWindowTitle(window, "Task Manager");

    AppData app   = {};
    app.sort_col  = SORT_CPU;
    app.sort_asc  = false;
    app.hovered_row = -1;

    initialize(renderer, &app);

    SDL_Event event;
    bool running = true;
    while (running) {
        // Block up to 100 ms so we stay responsive while still auto-refreshing
        int result = SDL_WaitEventTimeout(&event, 100);
        if (result) {
            if (event.type == SDL_QUIT) running = false;
            else handleEvent(&event, renderer, &app);
        }

        uint32_t now = SDL_GetTicks();
        if (now - app.last_refresh_ms >= REFRESH_MS) {
            refresh(renderer, &app);
            app.last_refresh_ms = now;
        }

        render(renderer, &app);
    }

    quit(&app);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    TTF_Quit();
    IMG_Quit();
    SDL_Quit();
    return 0;
}
