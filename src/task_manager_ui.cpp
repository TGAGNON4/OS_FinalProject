#include <iostream>
#include <string>
#include <cstdint>
#include <algorithm>
#include <vector>
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include "AppData.h"
#include "task_manager_ui.h"

/*
 UI helpers TODOs:
 - listTasks()/listFiles(): gather data (or placeholder tasks) and sort
 - populateTasks()/populateDirectory(): create textures and set rects
 - clearGTasks()/clearGFiles(): free textures and delete entries
 - compareTaskEntries()/compareFileEntries(): used for sorting
 - pointInRect(): input hit testing
*/

void populateTasks(SDL_Renderer *renderer, AppData *data_ptr)
{
    // TODO(populateTasks):
    // - create/update SDL_Textures for task name, cpu, mem
    // - set `GTask` rect positions and sizes
    // - reuse textures where possible to avoid churn
    listTasks(data_ptr->entries);

    SDL_Color color = { 0, 0, 0, 255 };
    for (int i = 0; i < data_ptr->entries.size(); i++)
    {
        GTask *g_task = new GTask();
        const char *name = data_ptr->entries[i]->name.c_str();
        SDL_Surface *name_surf = TTF_RenderText_Solid(data_ptr->font, name, color);
        g_task->name = SDL_CreateTextureFromSurface(renderer, name_surf);
        SDL_FreeSurface(name_surf);

        char cpu_text[16];
        snprintf(cpu_text, sizeof(cpu_text), "%.1f%%", data_ptr->entries[i]->cpu);
        SDL_Surface *cpu_surf = TTF_RenderText_Solid(data_ptr->font, cpu_text, color);
        g_task->cpu = SDL_CreateTextureFromSurface(renderer, cpu_surf);
        SDL_FreeSurface(cpu_surf);

        char mem_text[16];
        snprintf(mem_text, sizeof(mem_text), "%.1f%%", data_ptr->entries[i]->mem);
        SDL_Surface *mem_surf = TTF_RenderText_Solid(data_ptr->font, mem_text, color);
        g_task->mem = SDL_CreateTextureFromSurface(renderer, mem_surf);
        SDL_FreeSurface(mem_surf);

        g_task->icon = data_ptr->task_image;
        g_task->icon_pos.w = 28;
        g_task->icon_pos.h = 28;
        g_task->icon_pos.x = 10;
        g_task->icon_pos.y = 50 + (30 * i);

        SDL_QueryTexture(g_task->name, NULL, NULL, &(g_task->name_pos.w), &(g_task->name_pos.h));
        g_task->name_pos.x = 50;
        g_task->name_pos.y = 50 + (30 * i);

        SDL_QueryTexture(g_task->cpu, NULL, NULL, &(g_task->cpu_pos.w), &(g_task->cpu_pos.h));
        g_task->cpu_pos.x = 350;
        g_task->cpu_pos.y = 50 + (30 * i);

        SDL_QueryTexture(g_task->mem, NULL, NULL, &(g_task->mem_pos.w), &(g_task->mem_pos.h));
        g_task->mem_pos.x = 450;
        g_task->mem_pos.y = 50 + (30 * i);

        data_ptr->graphic_entries.push_back(g_task);
    }
}

void listTasks(std::vector<TaskEntry*> &entries)
{
    // TODO(listTasks):
    // - replace this stub with real process sampling from /proc
    // - compute CPU% using jiffies delta and memory% from /proc/meminfo
    entries.clear();

    TaskEntry *task1 = new TaskEntry();
    task1->pid = 101;
    task1->name = "task_manager";
    task1->cpu = 2.5;
    task1->mem = 1.2;
    entries.push_back(task1);

    TaskEntry *task2 = new TaskEntry();
    task2->pid = 204;
    task2->name = "renderer";
    task2->cpu = 0.8;
    task2->mem = 0.7;
    entries.push_back(task2);

    TaskEntry *task3 = new TaskEntry();
    task3->pid = 309;
    task3->name = "worker";
    task3->cpu = 5.1;
    task3->mem = 2.4;
    entries.push_back(task3);

    std::sort(entries.begin(), entries.end(), compareTaskEntries);
}

bool compareTaskEntries(const TaskEntry *a, const TaskEntry *b)
{
    return a->pid < b->pid;
}

void clearGTasks(std::vector<GTask*>& graphic_entries)
{
    // TODO(clearGTasks): ensure all per-row textures are destroyed and memory freed
    for (int i = 0; i < graphic_entries.size(); i++)
    {
        SDL_DestroyTexture(graphic_entries[i]->name);
        SDL_DestroyTexture(graphic_entries[i]->cpu);
        SDL_DestroyTexture(graphic_entries[i]->mem);
        delete graphic_entries[i];
    }
    graphic_entries.clear();
}

bool pointInRect(int x, int y, SDL_Rect& rect)
{
    return x > rect.x && x < rect.x + rect.w && y > rect.y && y < rect.y + rect.h;
}
