#pragma once

#include "types.h"

// App lifecycle.
void initialize(SDL_Renderer *renderer, AppData *app);
void handleEvent(SDL_Event *event, SDL_Renderer *renderer, AppData *app);
void render(SDL_Renderer *renderer, AppData *app);
void refresh(SDL_Renderer *renderer, AppData *app);
void quit(AppData *app);

// Process row texture cache helpers.
void buildGEntries(SDL_Renderer *renderer, AppData *app);
void clearGEntries(std::vector<GProcess*> &g_entries);

// Text rendering helpers.
SDL_Texture *makeText(SDL_Renderer *r, TTF_Font *f,
                      const std::string &text, SDL_Color col);
void renderTextAt(SDL_Renderer *r, SDL_Texture *tex,
                  int x, int y, SDL_Rect *out_rect = nullptr);

// Utility for hit-testing table headers and rows.
bool pointInRect(int x, int y, const SDL_Rect &rect);
