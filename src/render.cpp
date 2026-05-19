#include <algorithm>
#include <cstdio>
#include "render.h"
#include "procinfo.h"

// ─── initialize ───────────────────────────────────────────────────────────────
void initialize(SDL_Renderer *renderer, AppData *app)
{
    app->font       = TTF_OpenFont("resrc/fonts/OpenSans-Regular.ttf", 16);
    app->font_bold  = TTF_OpenFont("resrc/fonts/OpenSans-Regular.ttf", 17);
    app->font_small = TTF_OpenFont("resrc/fonts/OpenSans-Regular.ttf", 13);

    // Icons are optional — gracefully skip if files missing
    SDL_Surface *s;
    s = IMG_Load("resrc/images/cpu_icon.png");
    app->cpu_icon = s ? SDL_CreateTextureFromSurface(renderer, s) : nullptr;
    if (s) SDL_FreeSurface(s);

    s = IMG_Load("resrc/images/mem_icon.png");
    app->mem_icon = s ? SDL_CreateTextureFromSurface(renderer, s) : nullptr;
    if (s) SDL_FreeSurface(s);

    // First data load
    app->prev_total_ticks = 0;
    app->prev_idle_ticks  = 0;
    readMemInfo(app->total_mem_kb, app->used_mem_kb);
    readProcesses(app->entries,
                  app->prev_total_ticks, app->prev_idle_ticks,
                  app->prev_total_ticks, app->prev_idle_ticks);
    sortEntries(app->entries, app->sort_col, app->sort_asc);
    buildGEntries(renderer, app);
    app->last_refresh_ms = SDL_GetTicks();
}

// ─── handleEvent ──────────────────────────────────────────────────────────────
void handleEvent(SDL_Event *event, SDL_Renderer *renderer, AppData *app)
{
    if (event->type == SDL_MOUSEWHEEL) {
        app->scroll_offset -= event->wheel.y * ROW_HEIGHT;
        int max_scroll = (int)app->g_entries.size() * ROW_HEIGHT
                         - (HEIGHT - ROW_START - 24);
        if (app->scroll_offset < 0) app->scroll_offset = 0;
        if (app->scroll_offset > max_scroll && max_scroll > 0)
            app->scroll_offset = max_scroll;
    }
    else if (event->type == SDL_MOUSEMOTION) {
        int mx = event->motion.x, my = event->motion.y;
        app->hovered_row = -1;
        for (int i = 0; i < (int)app->g_entries.size(); i++) {
            SDL_Rect r = app->g_entries[i]->row_rect;
            r.y -= app->scroll_offset;
            if (pointInRect(mx, my, r)) { app->hovered_row = i; break; }
        }
    }
    else if (event->type == SDL_MOUSEBUTTONDOWN
             && event->button.button == SDL_BUTTON_LEFT) {
        int mx = event->button.x, my = event->button.y;

        // ── Column header click → change sort ────────────────────────────
        struct { SortColumn col; SDL_Rect rect; } headers[] = {
            { SORT_PID,   { COL_PID,   58, 70,  26 } },
            { SORT_NAME,  { COL_NAME,  58, 360, 26 } },
            { SORT_CPU,   { COL_CPU,   58, 120, 26 } },
            { SORT_MEM,   { COL_MEM,   58, 120, 26 } },
            { SORT_STATE, { COL_STATE, 58, 80,  26 } },
        };
        for (auto &h : headers) {
            if (pointInRect(mx, my, h.rect)) {
                if (app->sort_col == h.col)
                    app->sort_asc = !app->sort_asc;
                else {
                    app->sort_col = h.col;
                    app->sort_asc = (h.col == SORT_NAME); // alpha asc by default
                }
                sortEntries(app->entries, app->sort_col, app->sort_asc);
                clearGEntries(app->g_entries);
                buildGEntries(renderer, app);
                break;
            }
        }
    }
    else if (event->type == SDL_KEYDOWN) {
        if (event->key.keysym.sym == SDLK_UP)
            app->scroll_offset = std::max(0, app->scroll_offset - ROW_HEIGHT);
        else if (event->key.keysym.sym == SDLK_DOWN)
            app->scroll_offset += ROW_HEIGHT;
    }
}

// ─── render ───────────────────────────────────────────────────────────────────
void render(SDL_Renderer *renderer, AppData *app)
{
    // Background
    SDL_SetRenderDrawColor(renderer, 18, 18, 24, 255);
    SDL_RenderClear(renderer);

    SDL_Color white  = { 255, 255, 255, 255 };
    SDL_Color gray   = { 140, 140, 160, 255 };

    // ── Top header bar ────────────────────────────────────────────────────
    SDL_SetRenderDrawColor(renderer, 28, 28, 40, 255);
    SDL_Rect top_bar = { 0, 0, WIDTH, 52 };
    SDL_RenderFillRect(renderer, &top_bar);

    SDL_Texture *title = makeText(renderer, app->font_bold, "Task Manager", white);
    renderTextAt(renderer, title, 14, 16);
    SDL_DestroyTexture(title);

    // ── CPU bar ───────────────────────────────────────────────────────────
    // Label
    SDL_Texture *cpu_lbl = makeText(renderer, app->font_small, "CPU", gray);
    renderTextAt(renderer, cpu_lbl, 200, 18);
    SDL_DestroyTexture(cpu_lbl);
    // Track background
    SDL_SetRenderDrawColor(renderer, 50, 50, 70, 255);
    SDL_Rect cpu_track = { 235, 22, 180, 14 };
    SDL_RenderFillRect(renderer, &cpu_track);
    // Fill based on system_cpu_pct
    float cpu_frac = app->system_cpu_pct / 100.0f;
    if (cpu_frac > 1.0f) cpu_frac = 1.0f;
    int cpu_fill = (int)(cpu_frac * 180);
    // Color: green → yellow → red
    Uint8 r_c = (Uint8)(255 * cpu_frac);
    Uint8 g_c = (Uint8)(220 * (1.0f - cpu_frac));
    SDL_SetRenderDrawColor(renderer, r_c, g_c, 80, 255);
    SDL_Rect cpu_fill_rect = { 235, 22, cpu_fill, 14 };
    SDL_RenderFillRect(renderer, &cpu_fill_rect);
    // Percentage text
    char pct_buf[16];
    snprintf(pct_buf, sizeof(pct_buf), "%.1f%%", app->system_cpu_pct);
    SDL_Texture *cpu_pct_tex = makeText(renderer, app->font_small, pct_buf, white);
    renderTextAt(renderer, cpu_pct_tex, 420, 18);
    SDL_DestroyTexture(cpu_pct_tex);

    // ── Memory bar ────────────────────────────────────────────────────────
    SDL_Texture *mem_lbl = makeText(renderer, app->font_small, "MEM", gray);
    renderTextAt(renderer, mem_lbl, 480, 18);
    SDL_DestroyTexture(mem_lbl);

    SDL_SetRenderDrawColor(renderer, 50, 50, 70, 255);
    SDL_Rect mem_track = { 515, 22, 180, 14 };
    SDL_RenderFillRect(renderer, &mem_track);

    float mem_frac = (app->total_mem_kb > 0)
                     ? (float)app->used_mem_kb / (float)app->total_mem_kb
                     : 0.0f;
    int mem_fill = (int)(mem_frac * 180);
    SDL_SetRenderDrawColor(renderer, 80, 160, 255, 255);
    SDL_Rect mem_fill_rect = { 515, 22, mem_fill, 14 };
    SDL_RenderFillRect(renderer, &mem_fill_rect);

    char mem_buf[32];
    snprintf(mem_buf, sizeof(mem_buf), "%lu/%lu MB",
             app->used_mem_kb / 1024, app->total_mem_kb / 1024);
    SDL_Texture *mem_tex = makeText(renderer, app->font_small, mem_buf, white);
    renderTextAt(renderer, mem_tex, 700, 18);
    SDL_DestroyTexture(mem_tex);

    // ── Column header bar ─────────────────────────────────────────────────
    SDL_SetRenderDrawColor(renderer, 38, 38, 55, 255);
    SDL_Rect col_bar = { 0, 54, WIDTH, 32 };
    SDL_RenderFillRect(renderer, &col_bar);

    struct { const char *label; int x; SortColumn col; } headers[] = {
        { "PID",    COL_PID,   SORT_PID   },
        { "Name",   COL_NAME,  SORT_NAME  },
        { "CPU %",  COL_CPU,   SORT_CPU   },
        { "Mem KB", COL_MEM,   SORT_MEM   },
        { "State",  COL_STATE, SORT_STATE },
    };
    for (auto &h : headers) {
        // Highlight the active sort column
        SDL_Color hdr_col = (app->sort_col == h.col)
                            ? SDL_Color{255, 220, 80, 255}
                            : SDL_Color{140, 140, 160, 255};
        // Append sort arrow to active column
        std::string lbl = h.label;
        if (app->sort_col == h.col)
            lbl += app->sort_asc ? " ▲" : " ▼";
        SDL_Texture *t = makeText(renderer, app->font_bold, lbl, hdr_col);
        renderTextAt(renderer, t, h.x, 60);
        SDL_DestroyTexture(t);
    }

    // Divider
    SDL_SetRenderDrawColor(renderer, 55, 55, 75, 255);
    SDL_RenderDrawLine(renderer, 0, 86, WIDTH, 86);

    // ── Process rows ──────────────────────────────────────────────────────
    SDL_Rect clip = { 0, ROW_START, WIDTH, HEIGHT - ROW_START - 24 };
    SDL_RenderSetClipRect(renderer, &clip);

    for (int i = 0; i < (int)app->g_entries.size(); i++) {
        GProcess *g = app->g_entries[i];
        int dy = -app->scroll_offset;
        int row_y = g->row_rect.y + dy;

        if (row_y + ROW_HEIGHT < ROW_START) continue;
        if (row_y > HEIGHT - 24) break;

        // Hover highlight
        if (i == app->hovered_row) {
            SDL_SetRenderDrawColor(renderer, 50, 50, 72, 255);
            SDL_Rect hr = g->row_rect; hr.y += dy;
            SDL_RenderFillRect(renderer, &hr);
        } else if (i % 2 == 0) {
            // Subtle alternating row
            SDL_SetRenderDrawColor(renderer, 24, 24, 34, 255);
            SDL_Rect ar = g->row_rect; ar.y += dy;
            SDL_RenderFillRect(renderer, &ar);
        }

        #define BLIT(tex, rect) { SDL_Rect _r = (rect); _r.y += dy; \
                                   SDL_RenderCopy(renderer, (tex), NULL, &_r); }
        BLIT(g->t_pid,   g->r_pid);
        BLIT(g->t_name,  g->r_name);
        BLIT(g->t_cpu,   g->r_cpu);
        BLIT(g->t_mem,   g->r_mem);
        BLIT(g->t_state, g->r_state);
        #undef BLIT
    }

    SDL_RenderSetClipRect(renderer, nullptr);

    // ── Status bar ────────────────────────────────────────────────────────
    SDL_SetRenderDrawColor(renderer, 25, 25, 36, 255);
    SDL_Rect status_bar = { 0, HEIGHT - 24, WIDTH, 24 };
    SDL_RenderFillRect(renderer, &status_bar);

    char status_str[80];
    snprintf(status_str, sizeof(status_str),
             "%zu processes    Mem: %lu / %lu MB",
             app->entries.size(),
             app->used_mem_kb  / 1024,
             app->total_mem_kb / 1024);
    SDL_Texture *st = makeText(renderer, app->font_small, status_str, gray);
    renderTextAt(renderer, st, 10, HEIGHT - 20);
    SDL_DestroyTexture(st);

    SDL_RenderPresent(renderer);
}

// ─── refresh ──────────────────────────────────────────────────────────────────
void refresh(SDL_Renderer *renderer, AppData *app)
{
    uint64_t new_total, new_idle;
    readProcesses(app->entries,
                  app->prev_total_ticks, app->prev_idle_ticks,
                  new_total, new_idle);

    // Compute system-wide CPU %
    uint64_t dt = new_total - app->prev_total_ticks;
    uint64_t di = new_idle  - app->prev_idle_ticks;
    app->system_cpu_pct = (dt > 0)
        ? 100.0f * (float)(dt - di) / (float)dt
        : 0.0f;

    app->prev_total_ticks = new_total;
    app->prev_idle_ticks  = new_idle;

    readMemInfo(app->total_mem_kb, app->used_mem_kb);
    sortEntries(app->entries, app->sort_col, app->sort_asc);
    clearGEntries(app->g_entries);
    buildGEntries(renderer, app);
}

// ─── buildGEntries ────────────────────────────────────────────────────────────
void buildGEntries(SDL_Renderer *renderer, AppData *app)
{
    SDL_Color col_normal = { 200, 200, 210, 255 };
    SDL_Color col_high   = { 255,  90,  90, 255 };
    SDL_Color col_pid    = { 100, 180, 255, 255 };

    char buf[64];
    for (int i = 0; i < (int)app->entries.size(); i++) {
        const ProcessEntry &e = app->entries[i];
        GProcess *g = new GProcess();

        snprintf(buf, sizeof(buf), "%d", e.pid);
        g->t_pid = makeText(renderer, app->font, buf, col_pid);

        g->t_name = makeText(renderer, app->font, e.name, col_normal);

        snprintf(buf, sizeof(buf), "%.1f%%", e.cpu_pct);
        g->t_cpu = makeText(renderer, app->font, buf,
                            e.cpu_pct > 50.0f ? col_high : col_normal);

        snprintf(buf, sizeof(buf), "%lu", e.mem_kb);
        g->t_mem = makeText(renderer, app->font, buf, col_normal);

        char state_str[2] = { e.state, '\0' };
        g->t_state = makeText(renderer, app->font, state_str, col_normal);

        int y = ROW_START + i * ROW_HEIGHT;
        g->row_rect = { 0, y, WIDTH, ROW_HEIGHT };

        auto place = [&](SDL_Texture *tex, int x, SDL_Rect &r) {
            SDL_QueryTexture(tex, nullptr, nullptr, &r.w, &r.h);
            r.x = x;
            r.y = y + (ROW_HEIGHT - r.h) / 2;
        };
        place(g->t_pid,   COL_PID,   g->r_pid);
        place(g->t_name,  COL_NAME,  g->r_name);
        place(g->t_cpu,   COL_CPU,   g->r_cpu);
        place(g->t_mem,   COL_MEM,   g->r_mem);
        place(g->t_state, COL_STATE, g->r_state);

        app->g_entries.push_back(g);
    }
}

// ─── clearGEntries ────────────────────────────────────────────────────────────
void clearGEntries(std::vector<GProcess*> &g_entries)
{
    for (auto *g : g_entries) {
        SDL_DestroyTexture(g->t_pid);
        SDL_DestroyTexture(g->t_name);
        SDL_DestroyTexture(g->t_cpu);
        SDL_DestroyTexture(g->t_mem);
        SDL_DestroyTexture(g->t_state);
        delete g;
    }
    g_entries.clear();
}

// ─── makeText ─────────────────────────────────────────────────────────────────
SDL_Texture *makeText(SDL_Renderer *r, TTF_Font *f,
                      const std::string &text, SDL_Color col)
{
    SDL_Surface *surf = TTF_RenderUTF8_Solid(f,
                            text.empty() ? " " : text.c_str(), col);
    SDL_Texture *tex  = SDL_CreateTextureFromSurface(r, surf);
    SDL_FreeSurface(surf);
    return tex;
}

// ─── renderTextAt ─────────────────────────────────────────────────────────────
void renderTextAt(SDL_Renderer *r, SDL_Texture *tex,
                  int x, int y, SDL_Rect *out_rect)
{
    SDL_Rect rect;
    SDL_QueryTexture(tex, nullptr, nullptr, &rect.w, &rect.h);
    rect.x = x; rect.y = y;
    SDL_RenderCopy(r, tex, nullptr, &rect);
    if (out_rect) *out_rect = rect;
}

// ─── pointInRect ─────────────────────────────────────────────────────────────
bool pointInRect(int x, int y, const SDL_Rect &rect)
{
    return x >= rect.x && x < rect.x + rect.w &&
           y >= rect.y && y < rect.y + rect.h;
}

// ─── quit ─────────────────────────────────────────────────────────────────────
void quit(AppData *app)
{
    clearGEntries(app->g_entries);
    if (app->cpu_icon) SDL_DestroyTexture(app->cpu_icon);
    if (app->mem_icon) SDL_DestroyTexture(app->mem_icon);
    TTF_CloseFont(app->font);
    TTF_CloseFont(app->font_bold);
    TTF_CloseFont(app->font_small);
}
