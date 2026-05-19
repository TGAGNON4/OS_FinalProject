#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <dirent.h>
#include <unistd.h>
#include "procinfo.h"

// ─── readProcesses ────────────────────────────────────────────────────────────
void readProcesses(std::vector<ProcessEntry> &entries,
                   uint64_t prev_total, uint64_t prev_idle,
                   uint64_t &out_total, uint64_t &out_idle)
{
    // ── System-wide CPU ticks from /proc/stat ─────────────────────────────
    uint64_t user=0, nice=0, system=0, idle=0,
             iowait=0, irq=0, softirq=0, steal=0;
    {
        std::ifstream stat("/proc/stat");
        std::string line;
        if (std::getline(stat, line))
            sscanf(line.c_str(),
                   "cpu  %lu %lu %lu %lu %lu %lu %lu %lu",
                   &user, &nice, &system, &idle,
                   &iowait, &irq, &softirq, &steal);
    }
    out_idle  = idle + iowait;
    out_total = user + nice + system + idle + iowait + irq + softirq + steal;

    uint64_t delta_total = out_total - prev_total;

    // Keep previous entries for per-process CPU delta
    std::vector<ProcessEntry> old = entries;
    entries.clear();

    DIR *proc_dir = opendir("/proc");
    if (!proc_dir) return;

    struct dirent *de;
    while ((de = readdir(proc_dir)) != nullptr) {
        // Only numeric directories are PIDs
        if (de->d_type != DT_DIR) continue;
        bool all_digits = true;
        for (char *p = de->d_name; *p; p++)
            if (*p < '0' || *p > '9') { all_digits = false; break; }
        if (!all_digits) continue;

        pid_t pid = (pid_t)atoi(de->d_name);

        // ── /proc/[pid]/stat ──────────────────────────────────────────────
        char path[64];
        snprintf(path, sizeof(path), "/proc/%d/stat", pid);
        std::ifstream stat_file(path);
        if (!stat_file.is_open()) continue;

        std::string stat_line;
        std::getline(stat_file, stat_line);

        // Format: pid (comm) state ppid ... utime stime ...
        // comm may contain spaces and parens, so parse around the last ')'
        char comm[256] = {};
        char state = '?';
        uint64_t utime = 0, stime = 0;

        const char *s = stat_line.c_str();
        while (*s && *s != '(') s++;
        if (*s == '(') {
            s++;
            char *d = comm;
            while (*s && *s != ')') *d++ = *s++;
            *d = '\0';
            if (*s == ')') s++;
        }

        // Remaining fields after state (index 0) — utime is field 11, stime 12
        unsigned long long f[14] = {};
        sscanf(s, " %c %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu",
               &state,
               &f[0],  &f[1],  &f[2],  &f[3],
               &f[4],  &f[5],  &f[6],  &f[7],
               &f[8],  &f[9],
               &f[10], &f[11],   // utime, stime
               &f[12], &f[13]);
        utime = f[10];
        stime = f[11];

        // ── /proc/[pid]/status → VmRSS ────────────────────────────────────
        uint64_t mem_kb = 0;
        snprintf(path, sizeof(path), "/proc/%d/status", pid);
        std::ifstream status_file(path);
        if (status_file.is_open()) {
            std::string sline;
            while (std::getline(status_file, sline)) {
                if (sline.rfind("VmRSS:", 0) == 0) {
                    sscanf(sline.c_str(), "VmRSS: %lu kB", &mem_kb);
                    break;
                }
            }
        }

        // ── Per-process CPU % via tick delta ──────────────────────────────
        float cpu_pct = 0.0f;
        if (delta_total > 0) {
            uint64_t prev_ticks = 0;
            for (const auto &e : old)
                if (e.pid == pid) { prev_ticks = e.utime + e.stime; break; }
            uint64_t cur_ticks   = utime + stime;
            uint64_t delta_proc  = (cur_ticks > prev_ticks)
                                   ? (cur_ticks - prev_ticks) : 0;
            cpu_pct = 100.0f * (float)delta_proc / (float)delta_total;
        }

        ProcessEntry e;
        e.pid     = pid;
        e.name    = std::string(comm);
        e.state   = state;
        e.cpu_pct = cpu_pct;
        e.mem_kb  = mem_kb;
        e.utime   = utime;
        e.stime   = stime;
        entries.push_back(e);
    }
    closedir(proc_dir);
}

// ─── readMemInfo ──────────────────────────────────────────────────────────────
void readMemInfo(uint64_t &total_kb, uint64_t &used_kb)
{
    total_kb = used_kb = 0;
    uint64_t free_kb = 0, buffers = 0, cached = 0;
    std::ifstream f("/proc/meminfo");
    std::string line;
    while (std::getline(f, line)) {
        if      (line.rfind("MemTotal:",  0) == 0) sscanf(line.c_str(), "MemTotal: %lu",  &total_kb);
        else if (line.rfind("MemFree:",   0) == 0) sscanf(line.c_str(), "MemFree: %lu",   &free_kb);
        else if (line.rfind("Buffers:",   0) == 0) sscanf(line.c_str(), "Buffers: %lu",   &buffers);
        else if (line.rfind("Cached:",    0) == 0) sscanf(line.c_str(), "Cached: %lu",    &cached);
    }
    used_kb = total_kb - free_kb - buffers - cached;
}

// ─── sortEntries ──────────────────────────────────────────────────────────────
void sortEntries(std::vector<ProcessEntry> &entries,
                 SortColumn col, bool ascending)
{
    std::sort(entries.begin(), entries.end(),
        [col, ascending](const ProcessEntry &a, const ProcessEntry &b) {
            bool less_than;
            switch (col) {
                case SORT_PID:   less_than = a.pid     < b.pid;     break;
                case SORT_NAME:  less_than = a.name    < b.name;    break;
                case SORT_CPU:   less_than = a.cpu_pct < b.cpu_pct; break;
                case SORT_MEM:   less_than = a.mem_kb  < b.mem_kb;  break;
                case SORT_STATE: less_than = a.state   < b.state;   break;
                default:         less_than = false;
            }
            return ascending ? less_than : !less_than;
        });
}
