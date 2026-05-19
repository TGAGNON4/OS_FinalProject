#pragma once
#include <string>
#include <cstdint>
#include <vector>
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_image.h>

// ─── Window / layout constants ────────────────────────────────────────────────
#define WIDTH      900
#define HEIGHT     650
#define REFRESH_MS 1000

#define COL_PID    20
#define COL_NAME  100
#define COL_CPU   480
#define COL_MEM   620
#define COL_STATE 780
#define ROW_START   90
#define ROW_HEIGHT  28

// ─── Raw process data (from /proc) ───────────────────────────────────────────
typedef struct ProcessEntry {
    pid_t       pid;
    std::string name;       // from /proc/[pid]/stat comm field
    char        state;      // R S D Z T …
    float       cpu_pct;    // % CPU since last sample
    uint64_t    mem_kb;     // VmRSS from /proc/[pid]/status
    uint64_t    utime;      // raw utime ticks (for delta calculation)
    uint64_t    stime;      // raw stime ticks
} ProcessEntry;

// ─── SDL textures + rects for one rendered row ────────────────────────────────
typedef struct GProcess {
    SDL_Texture *t_pid;
    SDL_Texture *t_name;
    SDL_Texture *t_cpu;
    SDL_Texture *t_mem;
    SDL_Texture *t_state;
    SDL_Rect     r_pid, r_name, r_cpu, r_mem, r_state;
    SDL_Rect     row_rect;   // full-width rect used for hover / click hit-test
} GProcess;

// ─── Sort column enum ────────────────────────────────────────────────────────
typedef enum SortColumn {
    SORT_PID = 0,
    SORT_NAME,
    SORT_CPU,
    SORT_MEM,
    SORT_STATE
} SortColumn;

// ─── Application state ───────────────────────────────────────────────────────
typedef struct AppData {
    // Fonts
    TTF_Font *font;
    TTF_Font *font_bold;
    TTF_Font *font_small;
    // Decorative icons (optional; checked for null before use)
    SDL_Texture *cpu_icon;
    SDL_Texture *mem_icon;
    // Data
    std::vector<ProcessEntry> entries;
    std::vector<GProcess*>    g_entries;
    // UI state
    SortColumn sort_col;
    bool       sort_asc;
    int        scroll_offset;
    int        hovered_row;
    uint32_t   last_refresh_ms;
    // CPU delta bookkeeping
    uint64_t   prev_total_ticks;
    uint64_t   prev_idle_ticks;
    float      system_cpu_pct;
    // Memory
    uint64_t   total_mem_kb;
    uint64_t   used_mem_kb;
} AppData;
