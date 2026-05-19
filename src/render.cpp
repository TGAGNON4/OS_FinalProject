#include <cstdio>
#include <algorithm>

#include "render.h"
#include "procinfo.h"

// Draw one horizontal usage bar (CPU, memory, or disk) in the top summary area.
static void drawUsageBar(SDL_Renderer *renderer, AppData *app,
                         const char *label, int x, int y,
                         float percent, SDL_Color fill,
                         const char *right_text)
{
    SDL_Color text_col = { 220, 220, 230, 255 };

    SDL_Texture *label_tex = makeText(renderer, app->font_bold, label, text_col);
    renderTextAt(renderer, label_tex, x, y);
    SDL_DestroyTexture(label_tex);

    SDL_SetRenderDrawColor(renderer, 50, 50, 70, 255);
    SDL_Rect track = { x + 115, y + 8, 420, 16 };
    SDL_RenderFillRect(renderer, &track);

    float clamped = std::max(0.0f, std::min(percent, 100.0f));
    int fill_w = (int)((clamped / 100.0f) * (float)track.w);

    SDL_SetRenderDrawColor(renderer, fill.r, fill.g, fill.b, 255);
    SDL_Rect fill_rect = { track.x, track.y, fill_w, track.h };
    SDL_RenderFillRect(renderer, &fill_rect);

    SDL_Texture *right_tex = makeText(renderer, app->font_small, right_text, text_col);
    renderTextAt(renderer, right_tex, x + 550, y + 2);
    SDL_DestroyTexture(right_tex);
}

// Compute a vertically-centered destination rect for text inside a table row.
static void placeTexture(SDL_Texture *tex, int x, int y, int row_height, SDL_Rect *r)
{
    SDL_QueryTexture(tex, nullptr, nullptr, &r->w, &r->h);
    r->x = x;
    r->y = y + (row_height - r->h) / 2;
}

void initialize(SDL_Renderer *renderer, AppData *app)
{
    // Load shared fonts used by all text rendering.
    app->font = TTF_OpenFont("resrc/fonts/OpenSans-Regular.ttf", 16);
    app->font_bold = TTF_OpenFont("resrc/fonts/OpenSans-Regular.ttf", 18);
    app->font_small = TTF_OpenFont("resrc/fonts/OpenSans-Regular.ttf", 13);

    // Default UI table state.
    app->sort_col = SORT_CPU;
    app->sort_asc = false;
    app->scroll_offset = 0;
    app->hovered_row = -1;

    // Reset metric state and establish initial CPU baseline.
    app->prev_total_ticks = 0;
    app->prev_idle_ticks = 0;
    app->system_cpu_pct = 0.0f;
    app->total_mem_kb = app->used_mem_kb = 0;
    app->total_disk_kb = app->used_disk_kb = 0;

    readCpuTimes(app->prev_total_ticks, app->prev_idle_ticks);
    readMemInfo(app->total_mem_kb, app->used_mem_kb);
    readDiskInfo(app->total_disk_kb, app->used_disk_kb);

    // First process load uses zero CPU delta by design.
    readProcesses(app->entries, 0);

    sortEntries(app->entries, app->sort_col, app->sort_asc);
    buildGEntries(renderer, app);
    app->last_refresh_ms = SDL_GetTicks();
}

void handleEvent(SDL_Event *event, SDL_Renderer *renderer, AppData *app)
{
    if (event->type == SDL_MOUSEWHEEL) {
        // Scroll process table by row increments.
        app->scroll_offset -= event->wheel.y * ROW_HEIGHT;
        int max_scroll = (int)app->g_entries.size() * ROW_HEIGHT - (HEIGHT - ROW_START - 24);
        if (app->scroll_offset < 0) app->scroll_offset = 0;
        if (app->scroll_offset > max_scroll && max_scroll > 0) app->scroll_offset = max_scroll;
    } else if (event->type == SDL_MOUSEMOTION) {
        // Track currently hovered row for highlight effect.
        int mx = event->motion.x;
        int my = event->motion.y;
        app->hovered_row = -1;
        for (int i = 0; i < (int)app->g_entries.size(); i++) {
            SDL_Rect r = app->g_entries[i]->row_rect;
            r.y -= app->scroll_offset;
            if (pointInRect(mx, my, r)) {
                app->hovered_row = i;
                break;
            }
        }
    } else if (event->type == SDL_MOUSEBUTTONDOWN && event->button.button == SDL_BUTTON_LEFT) {
        // Header click toggles sort direction or selects new sort column.
        int mx = event->button.x;
        int my = event->button.y;

        struct { SortColumn col; SDL_Rect rect; } headers[] = {
            { SORT_PID,  { COL_PID,  188, 80, 24 } },
            { SORT_NAME, { COL_NAME, 188, 320, 24 } },
            { SORT_CPU,  { COL_CPU,  188, 120, 24 } },
            { SORT_MEM,  { COL_MEM,  188, 120, 24 } },
        };

        for (int i = 0; i < 4; i++) {
            if (pointInRect(mx, my, headers[i].rect)) {
                if (app->sort_col == headers[i].col) {
                    app->sort_asc = !app->sort_asc;
                } else {
                    app->sort_col = headers[i].col;
                    app->sort_asc = (headers[i].col == SORT_NAME);
                }
                sortEntries(app->entries, app->sort_col, app->sort_asc);
                clearGEntries(app->g_entries);
                buildGEntries(renderer, app);
                break;
            }
        }
    }
}

void render(SDL_Renderer *renderer, AppData *app)
{
    // Background layers.
    SDL_SetRenderDrawColor(renderer, 18, 18, 24, 255);
    SDL_RenderClear(renderer);

    SDL_SetRenderDrawColor(renderer, 28, 28, 40, 255);
    SDL_Rect top_bar = { 0, 0, WIDTH, 170 };
    SDL_RenderFillRect(renderer, &top_bar);

    SDL_Color white = { 255, 255, 255, 255 };
    SDL_Color gray = { 140, 140, 160, 255 };

    SDL_Texture *title = makeText(renderer, app->font_bold, "System Monitor", white);
    renderTextAt(renderer, title, 14, 16);
    SDL_DestroyTexture(title);

    // Summary usage bars.
    float mem_pct = (app->total_mem_kb > 0)
        ? 100.0f * (float)app->used_mem_kb / (float)app->total_mem_kb
        : 0.0f;
    float disk_pct = (app->total_disk_kb > 0)
        ? 100.0f * (float)app->used_disk_kb / (float)app->total_disk_kb
        : 0.0f;

    char cpu_str[64];
    std::snprintf(cpu_str, sizeof(cpu_str), "%.1f%%", app->system_cpu_pct);
    drawUsageBar(renderer, app, "CPU", 20, 58, app->system_cpu_pct,
                 SDL_Color{ 240, 110, 90, 255 }, cpu_str);

    char mem_str[64];
    std::snprintf(mem_str, sizeof(mem_str), "%lu/%lu MB", app->used_mem_kb / 1024, app->total_mem_kb / 1024);
    drawUsageBar(renderer, app, "Memory", 20, 94, mem_pct,
                 SDL_Color{ 80, 170, 255, 255 }, mem_str);

    char disk_str[64];
    std::snprintf(disk_str, sizeof(disk_str), "%lu/%lu MB", app->used_disk_kb / 1024, app->total_disk_kb / 1024);
    drawUsageBar(renderer, app, "Disk (/)", 20, 130, disk_pct,
                 SDL_Color{ 110, 210, 120, 255 }, disk_str);

    // Column header row for process table.
    SDL_SetRenderDrawColor(renderer, 38, 38, 55, 255);
    SDL_Rect col_bar = { 0, 184, WIDTH, 32 };
    SDL_RenderFillRect(renderer, &col_bar);

    struct { const char *label; int x; SortColumn col; } headers[] = {
        { "PID", COL_PID, SORT_PID },
        { "Name", COL_NAME, SORT_NAME },
        { "CPU %", COL_CPU, SORT_CPU },
        { "Mem KB", COL_MEM, SORT_MEM },
    };

    for (int i = 0; i < 4; i++) {
        SDL_Color hdr_col = (app->sort_col == headers[i].col)
            ? SDL_Color{ 255, 220, 80, 255 }
            : SDL_Color{ 140, 140, 160, 255 };

        std::string lbl = headers[i].label;
        if (app->sort_col == headers[i].col) lbl += app->sort_asc ? " ^" : " v";

        SDL_Texture *t = makeText(renderer, app->font_bold, lbl, hdr_col);
        renderTextAt(renderer, t, headers[i].x, 190);
        SDL_DestroyTexture(t);
    }

    SDL_SetRenderDrawColor(renderer, 55, 55, 75, 255);
    SDL_RenderDrawLine(renderer, 0, 216, WIDTH, 216);

    // Clip process rows to viewport area and apply scrolling.
    SDL_Rect clip = { 0, ROW_START, WIDTH, HEIGHT - ROW_START - 24 };
    SDL_RenderSetClipRect(renderer, &clip);

    for (int i = 0; i < (int)app->g_entries.size(); i++) {
        GProcess *g = app->g_entries[i];
        int dy = -app->scroll_offset;
        int row_y = g->row_rect.y + dy;

        if (row_y + ROW_HEIGHT < ROW_START) continue;
        if (row_y > HEIGHT - 24) break;

        if (i == app->hovered_row) {
            SDL_SetRenderDrawColor(renderer, 50, 50, 72, 255);
            SDL_Rect hr = g->row_rect;
            hr.y += dy;
            SDL_RenderFillRect(renderer, &hr);
        } else if (i % 2 == 0) {
            SDL_SetRenderDrawColor(renderer, 24, 24, 34, 255);
            SDL_Rect ar = g->row_rect;
            ar.y += dy;
            SDL_RenderFillRect(renderer, &ar);
        }

        SDL_Rect r;
        r = g->r_pid; r.y += dy; SDL_RenderCopy(renderer, g->t_pid, nullptr, &r);
        r = g->r_name; r.y += dy; SDL_RenderCopy(renderer, g->t_name, nullptr, &r);
        r = g->r_cpu; r.y += dy; SDL_RenderCopy(renderer, g->t_cpu, nullptr, &r);
        r = g->r_mem; r.y += dy; SDL_RenderCopy(renderer, g->t_mem, nullptr, &r);
    }

    SDL_RenderSetClipRect(renderer, nullptr);

    // Bottom status strip.
    SDL_SetRenderDrawColor(renderer, 25, 25, 36, 255);
    SDL_Rect status_bar = { 0, HEIGHT - 24, WIDTH, 24 };
    SDL_RenderFillRect(renderer, &status_bar);

    char status_str[80];
    std::snprintf(status_str, sizeof(status_str), "%zu processes", app->entries.size());
    SDL_Texture *st = makeText(renderer, app->font_small, status_str, gray);
    renderTextAt(renderer, st, 10, HEIGHT - 20);
    SDL_DestroyTexture(st);

    SDL_RenderPresent(renderer);
}

void refresh(SDL_Renderer *renderer, AppData *app)
{
    // Sample system CPU counters once per refresh cycle.
    uint64_t new_total = 0, new_idle = 0;
    readCpuTimes(new_total, new_idle);

    uint64_t dt = 0;
    bool valid_sample = (new_total > app->prev_total_ticks &&
                         new_idle >= app->prev_idle_ticks &&
                         new_idle <= new_total);
    if (valid_sample) {
        dt = new_total - app->prev_total_ticks;
        uint64_t di = new_idle - app->prev_idle_ticks;
        if (di > dt) di = dt;

        app->system_cpu_pct = 100.0f * (float)(dt - di) / (float)dt;
        if (app->system_cpu_pct < 0.0f) app->system_cpu_pct = 0.0f;
        if (app->system_cpu_pct > 100.0f) app->system_cpu_pct = 100.0f;

        // Advance baseline only when sample looks monotonic.
        app->prev_total_ticks = new_total;
        app->prev_idle_ticks = new_idle;
    }

    // Refresh process/system metrics and rebuild table textures.
    readProcesses(app->entries, dt);
    readMemInfo(app->total_mem_kb, app->used_mem_kb);
    readDiskInfo(app->total_disk_kb, app->used_disk_kb);

    sortEntries(app->entries, app->sort_col, app->sort_asc);
    clearGEntries(app->g_entries);
    buildGEntries(renderer, app);

    (void)renderer;
}

void buildGEntries(SDL_Renderer *renderer, AppData *app)
{
    SDL_Color col_normal = { 200, 200, 210, 255 };
    SDL_Color col_high = { 255, 90, 90, 255 };
    SDL_Color col_pid = { 100, 180, 255, 255 };

    char buf[64];
    for (int i = 0; i < (int)app->entries.size(); i++) {
        const ProcessEntry &e = app->entries[i];
        GProcess *g = new GProcess();

        std::snprintf(buf, sizeof(buf), "%d", e.pid);
        g->t_pid = makeText(renderer, app->font, buf, col_pid);

        g->t_name = makeText(renderer, app->font, e.name, col_normal);

        std::snprintf(buf, sizeof(buf), "%.1f%%", e.cpu_pct);
        g->t_cpu = makeText(renderer, app->font, buf,
                            e.cpu_pct > 50.0f ? col_high : col_normal);

        std::snprintf(buf, sizeof(buf), "%lu", e.mem_kb);
        g->t_mem = makeText(renderer, app->font, buf, col_normal);

        int y = ROW_START + i * ROW_HEIGHT;
        g->row_rect = { 0, y, WIDTH, ROW_HEIGHT };

        placeTexture(g->t_pid, COL_PID, y, ROW_HEIGHT, &g->r_pid);
        placeTexture(g->t_name, COL_NAME, y, ROW_HEIGHT, &g->r_name);
        placeTexture(g->t_cpu, COL_CPU, y, ROW_HEIGHT, &g->r_cpu);
        placeTexture(g->t_mem, COL_MEM, y, ROW_HEIGHT, &g->r_mem);

        app->g_entries.push_back(g);
    }
}

void clearGEntries(std::vector<GProcess*> &g_entries)
{
    // Destroy per-row textures before releasing row objects.
    for (int i = 0; i < (int)g_entries.size(); i++) {
        SDL_DestroyTexture(g_entries[i]->t_pid);
        SDL_DestroyTexture(g_entries[i]->t_name);
        SDL_DestroyTexture(g_entries[i]->t_cpu);
        SDL_DestroyTexture(g_entries[i]->t_mem);
        delete g_entries[i];
    }
    g_entries.clear();
}

SDL_Texture *makeText(SDL_Renderer *r, TTF_Font *f,
                      const std::string &text, SDL_Color col)
{
    SDL_Surface *surf = TTF_RenderUTF8_Solid(f, text.empty() ? " " : text.c_str(), col);
    SDL_Texture *tex = SDL_CreateTextureFromSurface(r, surf);
    SDL_FreeSurface(surf);
    return tex;
}

void renderTextAt(SDL_Renderer *r, SDL_Texture *tex,
                  int x, int y, SDL_Rect *out_rect)
{
    SDL_Rect rect;
    SDL_QueryTexture(tex, nullptr, nullptr, &rect.w, &rect.h);
    rect.x = x;
    rect.y = y;
    SDL_RenderCopy(r, tex, nullptr, &rect);
    if (out_rect) *out_rect = rect;
}

bool pointInRect(int x, int y, const SDL_Rect &rect)
{
    return x >= rect.x && x < rect.x + rect.w &&
           y >= rect.y && y < rect.y + rect.h;
}

void quit(AppData *app)
{
    clearGEntries(app->g_entries);
    TTF_CloseFont(app->font);
    TTF_CloseFont(app->font_bold);
    TTF_CloseFont(app->font_small);
}
