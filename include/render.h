#pragma once

#include "types.h"

void initialize(SDL_Renderer *renderer, AppData *app);
void handleEvent(SDL_Event *event, SDL_Renderer *renderer, AppData *app);
void render(SDL_Renderer *renderer, AppData *app);
void refresh(SDL_Renderer *renderer, AppData *app);
void quit(AppData *app);
