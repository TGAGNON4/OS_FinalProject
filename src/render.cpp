#include <algorithm>
#include <cstdio>

#include "render.h"
#include "procinfo.h"

static SDL_Texture *makeText(SDL_Renderer *renderer, TTF_Font *font,
                             const char *text, SDL_Color color)
{
    SDL_Surface *surface = TTF_RenderText_Solid(font, text, color);
    if (!surface) return nullptr;
    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_FreeSurface(surface);
    return texture;
}

static void drawText(SDL_Renderer *renderer, TTF_Font *font,
                     const char *text, int x, int y, SDL_Color color)
{
    SDL_Texture *texture = makeText(renderer, font, text, color);
    if (!texture) return;

    SDL_Rect rect;
    SDL_QueryTexture(texture, nullptr, nullptr, &rect.w, &rect.h);
    rect.x = x;
    rect.y = y;
    SDL_RenderCopy(renderer, texture, nullptr, &rect);
    SDL_DestroyTexture(texture);
}

void initialize(SDL_Renderer *renderer, AppData *app)
{
    app->font = TTF_OpenFont("resrc/fonts/OpenSans-Regular.ttf", 14);
    app->font_small = TTF_OpenFont("resrc/fonts/OpenSans-Regular.ttf", 12);

    app->sort_col = SORT_CPU;
    app->sort_asc = false;

    app->prev_total_ticks = 0;
    app->prev_idle_ticks = 0;
    app->system_cpu_pct = 0.0f;

    app->total_mem_kb = app->used_mem_kb = 0;
    app->total_disk_kb = app->used_disk_kb = 0;

    readCpuTimes(app->prev_total_ticks, app->prev_idle_ticks);
    readMemInfo(app->total_mem_kb, app->used_mem_kb);
    readDiskInfo(app->total_disk_kb, app->used_disk_kb);
    readProcesses(app->entries, 0);

    app->last_refresh_ms = SDL_GetTicks();

    (void)renderer;
}

void handleEvent(SDL_Event *event, SDL_Renderer *renderer, AppData *app)
{
    if (event->type == SDL_KEYDOWN) {
        SDL_Keycode key = event->key.keysym.sym;
        if (key == SDLK_1) app->sort_col = SORT_PID;
        if (key == SDLK_2) app->sort_col = SORT_NAME;
        if (key == SDLK_3) app->sort_col = SORT_CPU;
        if (key == SDLK_4) app->sort_col = SORT_MEM;
        if (key == SDLK_s) app->sort_asc = !app->sort_asc;
    }
    (void)renderer;
}

void render(SDL_Renderer *renderer, AppData *app)
{
    SDL_SetRenderDrawColor(renderer, 20, 20, 24, 255);
    SDL_RenderClear(renderer);

    SDL_Color text = { 220, 220, 220, 255 };

    float mem_pct = (app->total_mem_kb > 0)
        ? 100.0f * (float)app->used_mem_kb / (float)app->total_mem_kb
        : 0.0f;
    float disk_pct = (app->total_disk_kb > 0)
        ? 100.0f * (float)app->used_disk_kb / (float)app->total_disk_kb
        : 0.0f;

    char top[256];
    std::snprintf(top, sizeof(top),
                  "CPU: %.1f%%    MEM: %.1f%%    DSK: %.1f%%",
                  app->system_cpu_pct, mem_pct, disk_pct);
    drawText(renderer, app->font, top, 80, 70, text);

    drawText(renderer, app->font_small,
             "Sort: 1=PID 2=NAME 3=CPU 4=MEM, S=toggle asc/desc",
             80, 100, text);

    SDL_SetRenderDrawColor(renderer, 36, 36, 44, 255);
    SDL_Rect header = { 60, 150, 780, 28 };
    SDL_RenderFillRect(renderer, &header);

    drawText(renderer, app->font, "PID", 80, 156, text);
    drawText(renderer, app->font, "NAME", 180, 156, text);
    drawText(renderer, app->font, "CPU%", 560, 156, text);
    drawText(renderer, app->font, "MEM KB", 670, 156, text);

    sortEntries(app->entries, app->sort_col, app->sort_asc);
    int rows = std::min((int)app->entries.size(), 18);
    for (int i = 0; i < rows; i++) {
        const ProcessEntry &e = app->entries[i];

        int y = 184 + i * 22;
        if (i % 2 == 0) {
            SDL_SetRenderDrawColor(renderer, 28, 28, 34, 255);
            SDL_Rect row = { 60, y - 2, 780, 22 };
            SDL_RenderFillRect(renderer, &row);
        }

        char buf[128];
        std::snprintf(buf, sizeof(buf), "%d", e.pid);
        drawText(renderer, app->font_small, buf, 80, y, text);

        std::string name = e.name;
        if (name.size() > 32) name = name.substr(0, 32);
        drawText(renderer, app->font_small, name.c_str(), 180, y, text);

        std::snprintf(buf, sizeof(buf), "%.1f", e.cpu_pct);
        drawText(renderer, app->font_small, buf, 560, y, text);

        std::snprintf(buf, sizeof(buf), "%lu", e.mem_kb);
        drawText(renderer, app->font_small, buf, 670, y, text);
    }

    SDL_RenderPresent(renderer);
}

void refresh(SDL_Renderer *renderer, AppData *app)
{
    uint64_t new_total = 0, new_idle = 0;
    readCpuTimes(new_total, new_idle);

    uint64_t dt = 0;
    bool valid = (new_total > app->prev_total_ticks &&
                  new_idle >= app->prev_idle_ticks &&
                  new_idle <= new_total);
    if (valid) {
        dt = new_total - app->prev_total_ticks;
        uint64_t di = new_idle - app->prev_idle_ticks;
        if (di > dt) di = dt;

        app->system_cpu_pct = 100.0f * (float)(dt - di) / (float)dt;
        if (app->system_cpu_pct < 0.0f) app->system_cpu_pct = 0.0f;
        if (app->system_cpu_pct > 100.0f) app->system_cpu_pct = 100.0f;

        app->prev_total_ticks = new_total;
        app->prev_idle_ticks = new_idle;
    }

    readProcesses(app->entries, dt);
    readMemInfo(app->total_mem_kb, app->used_mem_kb);
    readDiskInfo(app->total_disk_kb, app->used_disk_kb);

    (void)renderer;
}

void quit(AppData *app)
{
    if (app->font) TTF_CloseFont(app->font);
    if (app->font_small) TTF_CloseFont(app->font_small);
    app->entries.clear();
}
