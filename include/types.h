#pragma once

#include <string>
#include <cstdint>
#include <vector>

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_image.h>

// Window size and refresh cadence.
#define WIDTH 900
#define HEIGHT 650
#define REFRESH_MS 500

// Process table layout.
#define COL_PID 20
#define COL_NAME 120
#define COL_CPU 520
#define COL_MEM 680
#define ROW_START 220
#define ROW_HEIGHT 28

// Snapshot of one process sampled from /proc.
typedef struct ProcessEntry {
    pid_t pid;            // Process ID.
    std::string name;     // Command name from /proc/[pid]/stat.
    float cpu_pct;        // CPU % over the most recent refresh window.
    uint64_t mem_kb;      // Resident memory (VmRSS) in kilobytes.
    uint64_t utime;       // User-mode CPU ticks.
    uint64_t stime;       // Kernel-mode CPU ticks.
} ProcessEntry;

// Render cache for one process row.
typedef struct GProcess {
    SDL_Texture *t_pid;
    SDL_Texture *t_name;
    SDL_Texture *t_cpu;
    SDL_Texture *t_mem;
    SDL_Rect r_pid, r_name, r_cpu, r_mem;
    SDL_Rect row_rect;    // Full row hitbox used for hover/scroll logic.
} GProcess;

// Sort options for process list.
typedef enum SortColumn {
    SORT_PID = 0,
    SORT_NAME,
    SORT_CPU,
    SORT_MEM
} SortColumn;

// Global application state shared across render/update paths.
typedef struct AppData {
    // Fonts.
    TTF_Font *font;
    TTF_Font *font_bold;
    TTF_Font *font_small;

    // Process data and corresponding render cache.
    std::vector<ProcessEntry> entries;
    std::vector<GProcess*> g_entries;

    // Table interaction state.
    SortColumn sort_col;
    bool sort_asc;
    int scroll_offset;
    int hovered_row;
    uint32_t last_refresh_ms;

    // System CPU sampling state.
    uint64_t prev_total_ticks;
    uint64_t prev_idle_ticks;
    float system_cpu_pct;

    // System memory usage.
    uint64_t total_mem_kb;
    uint64_t used_mem_kb;

    // Root filesystem usage.
    uint64_t total_disk_kb;
    uint64_t used_disk_kb;
} AppData;
