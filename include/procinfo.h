#pragma once
#include "types.h"

// Read all visible processes from /proc, computing CPU % via tick deltas.
// Pass the previous total/idle tick counts; updated values are written to
// out_total and out_idle for use on the next call.
void readProcesses(std::vector<ProcessEntry> &entries,
                   uint64_t prev_total, uint64_t prev_idle,
                   uint64_t &out_total, uint64_t &out_idle);

// Read total and used memory from /proc/meminfo (values in kB).
void readMemInfo(uint64_t &total_kb, uint64_t &used_kb);

// Sort the entries vector in-place by the given column and direction.
void sortEntries(std::vector<ProcessEntry> &entries,
                 SortColumn col, bool ascending);
