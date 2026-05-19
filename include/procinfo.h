#pragma once

#include "types.h"

// Read aggregate CPU ticks from /proc/stat.
// out_total includes active+idle categories, out_idle includes idle+iowait.
void readCpuTimes(uint64_t &out_total, uint64_t &out_idle);

// Read total/used memory from /proc/meminfo (kB).
void readMemInfo(uint64_t &total_kb, uint64_t &used_kb);

// Read total/used disk space for root filesystem (kB).
void readDiskInfo(uint64_t &total_kb, uint64_t &used_kb);

// Refresh process list from /proc and compute per-process CPU percentages.
// delta_total_ticks is the system CPU tick delta for this refresh interval.
void readProcesses(std::vector<ProcessEntry> &entries,
                   uint64_t delta_total_ticks);

// In-place sort helper for process table.
void sortEntries(std::vector<ProcessEntry> &entries,
                 SortColumn col, bool ascending);
