#pragma once

#include <string>
#include <cstdint>
#include <vector>

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>

#define WIDTH 900
#define HEIGHT 650
#define REFRESH_MS 500

typedef struct ProcessEntry {
    pid_t pid;
    std::string name;
    float cpu_pct;
    uint64_t mem_kb;
    uint64_t utime;
    uint64_t stime;
} ProcessEntry;

typedef enum SortColumn {
    SORT_PID = 0,
    SORT_NAME,
    SORT_CPU,
    SORT_MEM
} SortColumn;

typedef struct AppData {
    TTF_Font *font;
    TTF_Font *font_small;

    std::vector<ProcessEntry> entries;

    SortColumn sort_col;
    bool sort_asc;
    uint32_t last_refresh_ms;

    uint64_t prev_total_ticks;
    uint64_t prev_idle_ticks;
    float system_cpu_pct;

    uint64_t total_mem_kb;
    uint64_t used_mem_kb;

    uint64_t total_disk_kb;
    uint64_t used_disk_kb;
} AppData;
