#include <iostream>
#include <string>
#include <cstdint>
#include <algorithm>
#include <vector>
#include <unistd.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
#include "AppData.h"
#include "task_manager_ui.h"

/*
 TODOs (see top of main.cpp for full checklist) -- TaskManager responsibilities:
 - initialize(): load font, load icons (optional), prepare data structures
 - handleEvent(): handle mouse/keyboard input and scrolling
 - render(): draw header, rows, bars, and present renderer
 - quit(): free textures, fonts, and allocated memory
*/

void initialize(SDL_Renderer *renderer, AppData *data_ptr)
{
    data_ptr->font = TTF_OpenFont("resrc/fonts/OpenSans-Regular.ttf", 24);

    // TODO(initialize):
    // - load optional icons/textures (task_image, cpu_image)
    // - initialize `entries` and `graphic_entries` vectors
    // - set initial UI state (scroll, sort) and sampling timers
    // - handle failures (font or texture load) gracefully

    SDL_Surface *task_surf = IMG_Load("resrc/images/task_icon.png");
    if (task_surf)
    {
        data_ptr->task_image = SDL_CreateTextureFromSurface(renderer, task_surf);
        SDL_FreeSurface(task_surf);
    }
    else
    {
        data_ptr->task_image = nullptr;
    }

    SDL_Surface *cpu_surf = IMG_Load("resrc/images/cpu_icon.png");
    if (cpu_surf)
    {
        data_ptr->cpu_image = SDL_CreateTextureFromSurface(renderer, cpu_surf);
        SDL_FreeSurface(cpu_surf);
    }
    else
    {
        data_ptr->cpu_image = nullptr;
    }

    populateTasks(renderer, data_ptr);
}

void handleEvent(SDL_Event *event, SDL_Renderer *renderer, AppData *data_ptr)
{
    // TODO(handleEvent):
    // - detect header clicks for sorting
    // - detect row clicks for selection and context actions
    // - update scroll offset or selected index
    // - mark when textures need to be rebuilt

    if (event->type == SDL_MOUSEBUTTONDOWN && event->button.button == SDL_BUTTON_LEFT)
    {
        int x = event->button.x;
        int y = event->button.y;
        for (int i = 0; i < data_ptr->graphic_entries.size(); i++)
        {
            if (pointInRect(x, y, data_ptr->graphic_entries[i]->name_pos))
            {
                // Placeholder: task selection or sorting can be implemented here.
                break;
            }
        }
    }
    else if (event->type == SDL_MOUSEWHEEL)
    {
        for (int i = 0; i < data_ptr->graphic_entries.size(); i++)
        {
            data_ptr->graphic_entries[i]->icon_pos.y += 3 * event->wheel.y;
            data_ptr->graphic_entries[i]->name_pos.y += 3 * event->wheel.y;
            data_ptr->graphic_entries[i]->cpu_pos.y += 3 * event->wheel.y;
            data_ptr->graphic_entries[i]->mem_pos.y += 3 * event->wheel.y;
        }
    }
}

void render(SDL_Renderer *renderer, AppData *data_ptr)
{
    // TODO(render):
    // - draw title and column headers
    // - render visible rows with text and usage bars
    // - minimize texture recreation; only update textures when data changes
    // - handle viewport/scrolling and row highlighting

    SDL_SetRenderDrawColor(renderer, 235, 235, 235, 255);
    SDL_RenderClear(renderer);

    for (int i = 0; i < data_ptr->graphic_entries.size(); i++)
    {
        SDL_RenderCopy(renderer, data_ptr->graphic_entries[i]->icon, NULL,
                       &(data_ptr->graphic_entries[i]->icon_pos));
        SDL_RenderCopy(renderer, data_ptr->graphic_entries[i]->name, NULL,
                       &(data_ptr->graphic_entries[i]->name_pos));
        SDL_RenderCopy(renderer, data_ptr->graphic_entries[i]->cpu, NULL,
                       &(data_ptr->graphic_entries[i]->cpu_pos));
        SDL_RenderCopy(renderer, data_ptr->graphic_entries[i]->mem, NULL,
                       &(data_ptr->graphic_entries[i]->mem_pos));
    }

    SDL_RenderPresent(renderer);
}

void quit(AppData *data_ptr)
{
    // TODO(quit):
    // - destroy all textures (per-row and shared)
    // - free font with TTF_CloseFont
    // - delete heap allocations for TaskEntry and GTask
    // - clear vectors and reset pointers
    clearGTasks(data_ptr->graphic_entries);
    if (data_ptr->task_image)
    {
        SDL_DestroyTexture(data_ptr->task_image);
    }
    if (data_ptr->cpu_image)
    {
        SDL_DestroyTexture(data_ptr->cpu_image);
    }
    if (data_ptr->font)
    {
        TTF_CloseFont(data_ptr->font);
    }
}
