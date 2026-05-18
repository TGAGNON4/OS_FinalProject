#ifndef TASK_MANAGER_UI_H
#define TASK_MANAGER_UI_H

#include <SDL2/SDL.h>
#include <vector>
#include "AppData.h"

void populateTasks(SDL_Renderer *renderer, AppData *data_ptr);
void listTasks(std::vector<TaskEntry*> &entries);
void clearGTasks(std::vector<GTask*>& graphic_entries);
bool compareTaskEntries(const TaskEntry *a, const TaskEntry *b);
bool pointInRect(int x, int y, SDL_Rect& rect);

#endif
