#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>

#include "types.h"
#include "render.h"

int main(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER);
    TTF_Init();

    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_CreateWindowAndRenderer(WIDTH, HEIGHT, 0, &window, &renderer);
    SDL_SetWindowTitle(window, "Task Manager");

    AppData app = {};
    initialize(renderer, &app);

    SDL_Event event;
    bool running = true;
    while (running) {
        int result = SDL_WaitEventTimeout(&event, 100);
        if (result) {
            if (event.type == SDL_QUIT) {
                running = false;
            } else {
                handleEvent(&event, renderer, &app);
            }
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
    SDL_Quit();
    return 0;
}
