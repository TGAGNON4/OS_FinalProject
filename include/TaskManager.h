#ifndef TASKMANAGER_H
#define TASKMANAGER_H

#include <SDL2/SDL.h>
#include "AppData.h"

void initialize(SDL_Renderer *renderer, AppData *data_ptr);
void handleEvent(SDL_Event *event, SDL_Renderer *renderer, AppData *data_ptr);
void render(SDL_Renderer *renderer, AppData *data_ptr);
void quit(AppData *data_ptr);

#endif
