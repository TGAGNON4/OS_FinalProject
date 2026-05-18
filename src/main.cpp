#include <iostream>
#include <string>
#include <cstdint>
#include <algorithm>
#include <vector>
#include <unistd.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
#define WIDTH 800
#define HEIGHT 600

typedef struct TaskEntry TaskEntry;

typedef struct GTask GTask;

/*
 TODO: Task Manager Implementation Checklist
 - [ ] Define TaskEntry / GTask data structures (PID, name, CPU%, MEM%)
 - [ ] Implement process sampling (read /proc and parse stat/status)
 - [ ] Compute CPU% (using jiffies delta) and MEM% (relative to total RAM)
 - [ ] Render header, rows, and CPU/MEM bars (text + solid rectangles)
 - [ ] Support sorting by clicking column headers
 - [ ] Support scrolling when entries exceed visible area
 - [ ] Refresh process data every ~500ms and update textures
 - [ ] Load/cleanup font and any icons in initialize()/quit()
 - [ ] Ensure all textures and heap allocations are freed
 - [ ] Add selection/hover and optional filtering
*/

typedef struct AppData AppData;

#include "AppData.h"
#include "TaskManager.h"
#include "task_manager_ui.h"

int main(int argc, char *argv[])
{
    SDL_Init(SDL_INIT_VIDEO);
    IMG_Init(IMG_INIT_PNG);
    TTF_Init();

    SDL_Renderer *renderer;
    SDL_Window *window;
    SDL_CreateWindowAndRenderer(WIDTH, HEIGHT, 0, &window, &renderer);

    AppData data;
    initialize(renderer, &data);

    SDL_Event event;
    do
    {
        render(renderer, &data);
        SDL_WaitEvent(&event);
        handleEvent(&event, renderer, &data);
    } while (event.type != SDL_QUIT);

    quit(&data);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    TTF_Quit();
    IMG_Quit();
    SDL_Quit();
    return 0;
}