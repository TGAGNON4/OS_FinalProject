#ifndef APPDATA_H
#define APPDATA_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <vector>
#include <string>
#include <cstdint>

typedef struct TaskEntry {
    int pid;
    std::string name;
    double cpu;
    double mem;
} TaskEntry;

typedef struct GTask {
    SDL_Texture *icon;
    SDL_Texture *name;
    SDL_Texture *cpu;
    SDL_Texture *mem;
    SDL_Rect icon_pos;
    SDL_Rect name_pos;
    SDL_Rect cpu_pos;
    SDL_Rect mem_pos;
} GTask;

typedef struct AppData {
    TTF_Font *font;
    SDL_Texture *task_image;
    SDL_Texture *cpu_image;
    std::vector<TaskEntry*> entries;
    std::vector<GTask*> graphic_entries;
} AppData;

#endif
