#pragma once
#include "types.h"

// Core SDL loop functions
void initialize(SDL_Renderer *renderer, AppData *app);
void handleEvent(SDL_Event *event, SDL_Renderer *renderer, AppData *app);
void render(SDL_Renderer *renderer, AppData *app);
void refresh(SDL_Renderer *renderer, AppData *app);

// Texture / row helpers
void         buildGEntries(SDL_Renderer *renderer, AppData *app);
void         clearGEntries(std::vector<GProcess*> &g_entries);
SDL_Texture *makeText(SDL_Renderer *r, TTF_Font *f,
                      const std::string &text, SDL_Color col);
void         renderTextAt(SDL_Renderer *r, SDL_Texture *tex,
                          int x, int y, SDL_Rect *out_rect = nullptr);
bool         pointInRect(int x, int y, const SDL_Rect &rect);
void         quit(AppData *app);
