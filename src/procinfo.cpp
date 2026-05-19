#include <cstdio>
#include <cstring>
#include <fstream>
#include <dirent.h>
#include <unistd.h>
#include <sys/statvfs.h>

#include "procinfo.h"

void readCpuTimes(uint64_t &out_total, uint64_t &out_idle)
{
    out_total = 0;
    out_idle = 0;

    // /proc/stat first line format:
    // cpu user nice system idle iowait irq softirq steal ...
    std::ifstream stat("/proc/stat");
    std::string cpu_label;
    unsigned long long user = 0, nice = 0, system = 0, idle = 0;
    unsigned long long iowait = 0, irq = 0, softirq = 0, steal = 0;

    if (stat >> cpu_label &&
        cpu_label == "cpu" &&
        stat >> user >> nice >> system >> idle >> iowait >> irq >> softirq >> steal) {
        out_idle = (uint64_t)(idle + iowait);
        out_total = user + nice + system + idle + iowait + irq + softirq + steal;
    }
}

void readMemInfo(uint64_t &total_kb, uint64_t &used_kb)
{
    total_kb = used_kb = 0;
    uint64_t free_kb = 0, buffers = 0, cached = 0;

    // Parse only fields needed for a simple used-memory approximation.
    std::ifstream f("/proc/meminfo");
    std::string line;
    while (std::getline(f, line)) {
        if      (line.rfind("MemTotal:", 0) == 0) std::sscanf(line.c_str(), "MemTotal: %lu", &total_kb);
        else if (line.rfind("MemFree:",  0) == 0) std::sscanf(line.c_str(), "MemFree: %lu",  &free_kb);
        else if (line.rfind("Buffers:",  0) == 0) std::sscanf(line.c_str(), "Buffers: %lu",  &buffers);
        else if (line.rfind("Cached:",   0) == 0) std::sscanf(line.c_str(), "Cached: %lu",   &cached);
    }

    used_kb = total_kb - free_kb - buffers - cached;
}

void readDiskInfo(uint64_t &total_kb, uint64_t &used_kb)
{
    total_kb = 0;
    used_kb = 0;

    // statvfs gives total blocks and available blocks for the filesystem.
    struct statvfs fs = {};
    if (statvfs("/", &fs) != 0) return;

    uint64_t total_bytes = (uint64_t)fs.f_blocks * (uint64_t)fs.f_frsize;
    uint64_t avail_bytes = (uint64_t)fs.f_bavail * (uint64_t)fs.f_frsize;
    uint64_t used_bytes = (total_bytes > avail_bytes) ? (total_bytes - avail_bytes) : 0;

    total_kb = total_bytes / 1024;
    used_kb = used_bytes / 1024;
}

void readProcesses(std::vector<ProcessEntry> &entries,
                   uint64_t delta_total_ticks)
{
    long cpu_count = sysconf(_SC_NPROCESSORS_ONLN);
    if (cpu_count < 1) cpu_count = 1;

    // Keep previous snapshot to compute per-process tick deltas.
    std::vector<ProcessEntry> old = entries;
    entries.clear();

    DIR *proc_dir = opendir("/proc");
    if (!proc_dir) return;

    struct dirent *de;
    while ((de = readdir(proc_dir)) != nullptr) {
        // Process directories in /proc are numeric PIDs.
        if (de->d_type != DT_DIR) continue;

        bool all_digits = true;
        for (char *p = de->d_name; *p; p++) {
            if (*p < '0' || *p > '9') {
                all_digits = false;
                break;
            }
        }
        if (!all_digits) continue;

        pid_t pid = (pid_t)std::atoi(de->d_name);

        // Read /proc/[pid]/stat for name and CPU time fields.
        char path[64];
        std::snprintf(path, sizeof(path), "/proc/%d/stat", pid);
        std::ifstream stat_file(path);
        if (!stat_file.is_open()) continue;

        std::string stat_line;
        std::getline(stat_file, stat_line);

        char comm[256] = {};
        uint64_t utime = 0, stime = 0;

        // Parse command name enclosed in parentheses.
        const char *s = stat_line.c_str();
        while (*s && *s != '(') s++;
        if (*s == '(') {
            s++;
            char *d = comm;
            while (*s && *s != ')') *d++ = *s++;
            *d = '\0';
            if (*s == ')') s++;
        }

        // Parse remaining fields; utime/stime are extracted from this set.
        unsigned long long f[14] = {};
        char state = '?';
        std::sscanf(s, " %c %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu",
                    &state,
                    &f[0], &f[1], &f[2], &f[3],
                    &f[4], &f[5], &f[6], &f[7],
                    &f[8], &f[9], &f[10], &f[11]);
        (void)state;
        utime = f[10];
        stime = f[11];

        // Read resident memory from /proc/[pid]/status.
        uint64_t mem_kb = 0;
        std::snprintf(path, sizeof(path), "/proc/%d/status", pid);
        std::ifstream status_file(path);
        if (status_file.is_open()) {
            std::string sline;
            while (std::getline(status_file, sline)) {
                if (sline.rfind("VmRSS:", 0) == 0) {
                    std::sscanf(sline.c_str(), "VmRSS: %lu kB", &mem_kb);
                    break;
                }
            }
        }

        // Per-process CPU% over refresh interval.
        float cpu_pct = 0.0f;
        if (delta_total_ticks > 0) {
            uint64_t prev_ticks = 0;
            for (int j = 0; j < (int)old.size(); j++) {
                if (old[j].pid == pid) {
                    prev_ticks = old[j].utime + old[j].stime;
                    break;
                }
            }

            uint64_t cur_ticks = utime + stime;
            uint64_t delta_proc = (cur_ticks > prev_ticks) ? (cur_ticks - prev_ticks) : 0;

            // Scale by CPU count so a single process can exceed 100% on multicore systems.
            cpu_pct = 100.0f * (float)delta_proc * (float)cpu_count / (float)delta_total_ticks;
        }

        ProcessEntry e;
        e.pid = pid;
        e.name = std::string(comm);
        e.cpu_pct = cpu_pct;
        e.mem_kb = mem_kb;
        e.utime = utime;
        e.stime = stime;
        entries.push_back(e);
    }

    closedir(proc_dir);
}

void sortEntries(std::vector<ProcessEntry> &entries,
                 SortColumn col, bool ascending)
{
    // Simple selection sort keeps dependencies minimal for coursework context.
    int n = (int)entries.size();
    for (int i = 0; i < n - 1; i++) {
        int selected = i;
        for (int j = i + 1; j < n; j++) {
            bool less = false;
            switch (col) {
                case SORT_PID:  less = entries[j].pid < entries[selected].pid; break;
                case SORT_NAME: less = entries[j].name < entries[selected].name; break;
                case SORT_CPU:  less = entries[j].cpu_pct < entries[selected].cpu_pct; break;
                case SORT_MEM:  less = entries[j].mem_kb < entries[selected].mem_kb; break;
            }

            if (ascending ? less : !less) {
                if (entries[j].pid != entries[selected].pid ||
                    entries[j].name != entries[selected].name ||
                    entries[j].cpu_pct != entries[selected].cpu_pct ||
                    entries[j].mem_kb != entries[selected].mem_kb) {
                    selected = j;
                }
            }
        }

        if (selected != i) {
            ProcessEntry tmp = entries[i];
            entries[i] = entries[selected];
            entries[selected] = tmp;
        }
    }
}
