#include "ProcessManager.h"
#include "SystemInfo.h"
#include <algorithm>
#include <chrono>
#include <cctype>

#if defined(_WIN32)
    #include <windows.h>
    #include <tlhelp32.h>
    #include <psapi.h>
#else
    #include <dirent.h>
    #include <fstream>
    #include <sstream>
    #include <signal.h>
    #include <unistd.h>
#endif

static uint64_t nowMs() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

static std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
    return s;
}

#if defined(_WIN32)

static uint64_t fileTimeToU64(const FILETIME& ft) {
    ULARGE_INTEGER uli;
    uli.LowPart = ft.dwLowDateTime;
    uli.HighPart = ft.dwHighDateTime;
    return uli.QuadPart;
}

void ProcessManager::refresh() {
    std::vector<ProcessInfo> next;

    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return;

    PROCESSENTRY32W entry;
    entry.dwSize = sizeof(entry);

    uint64_t nowTick = nowMs();
    uint64_t wallDeltaMs = lastRefreshMs_ == 0 ? 0 : (nowTick - lastRefreshMs_);
    int cores = SystemInfo::logicalCoreCount();

    if (Process32FirstW(snap, &entry)) {
        do {
            ProcessInfo info;
            info.pid = entry.th32ProcessID;
            info.parentPid = entry.th32ParentProcessID;

            // Narrow the wide process name for display purposes.
            std::wstring wname(entry.szExeFile);
            info.name.assign(wname.begin(), wname.end());

            HANDLE hProc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ,
                                        FALSE, info.pid);
            if (hProc) {
                PROCESS_MEMORY_COUNTERS_EX pmc;
                if (GetProcessMemoryInfo(hProc, reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pmc), sizeof(pmc))) {
                    info.memoryBytes = pmc.WorkingSetSize;
                }

                FILETIME creation, exit, kernel, user;
                if (GetProcessTimes(hProc, &creation, &exit, &kernel, &user)) {
                    uint64_t cpuTime = fileTimeToU64(kernel) + fileTimeToU64(user); // 100ns units
                    auto it = prevTimes_.find(info.pid);
                    if (it != prevTimes_.end() && wallDeltaMs > 0) {
                        uint64_t deltaCpu100ns = cpuTime - it->second.kernelUser;
                        double deltaCpuMs = static_cast<double>(deltaCpu100ns) / 10000.0;
                        double pct = (deltaCpuMs / static_cast<double>(wallDeltaMs)) * 100.0;
                        // Reported as total-across-all-cores percent, matching Task Manager's "Details" tab.
                        info.cpuPercent = std::clamp(pct, 0.0, 100.0 * cores);
                    }
                    prevTimes_[info.pid] = { cpuTime, nowTick };
                }
                CloseHandle(hProc);
            }

            next.push_back(std::move(info));
        } while (Process32NextW(snap, &entry));
    }
    CloseHandle(snap);

    processes_ = std::move(next);
    lastRefreshMs_ = nowTick;
}

bool ProcessManager::terminate(uint32_t pid, std::string& errorOut) {
    HANDLE hProc = OpenProcess(PROCESS_TERMINATE, FALSE, pid);
    if (!hProc) {
        errorOut = "Could not open process (insufficient privileges?)";
        return false;
    }
    BOOL ok = TerminateProcess(hProc, 1);
    CloseHandle(hProc);
    if (!ok) {
        errorOut = "TerminateProcess failed";
        return false;
    }
    return true;
}

#else // Linux fallback

void ProcessManager::refresh() {
    std::vector<ProcessInfo> next;

    DIR* proc = opendir("/proc");
    if (!proc) return;

    uint64_t nowTick = nowMs();
    uint64_t wallDeltaMs = lastRefreshMs_ == 0 ? 0 : (nowTick - lastRefreshMs_);
    long clockTicks = sysconf(_SC_CLK_TCK);

    struct dirent* entry;
    while ((entry = readdir(proc)) != nullptr) {
        std::string name = entry->d_name;
        if (name.empty() || !std::isdigit(static_cast<unsigned char>(name[0]))) continue;
        uint32_t pid = static_cast<uint32_t>(std::stoul(name));

        ProcessInfo info;
        info.pid = pid;

        // /proc/[pid]/stat: comm is field 2, in parentheses (may contain spaces).
        std::ifstream statFile("/proc/" + name + "/stat");
        std::string statLine;
        if (std::getline(statFile, statLine)) {
            auto lparen = statLine.find('(');
            auto rparen = statLine.rfind(')');
            if (lparen != std::string::npos && rparen != std::string::npos && rparen > lparen) {
                info.name = statLine.substr(lparen + 1, rparen - lparen - 1);
                std::istringstream rest(statLine.substr(rparen + 2));
                std::string field;
                std::vector<std::string> fields;
                while (rest >> field) fields.push_back(field);
                // fields[0] = state, fields[1] = ppid, fields[11]=utime, fields[12]=stime (0-indexed from state)
                if (fields.size() > 12) {
                    info.parentPid = static_cast<uint32_t>(std::stoul(fields[1]));
                    uint64_t utime = std::stoull(fields[11]);
                    uint64_t stime = std::stoull(fields[12]);
                    uint64_t cpuTicks = utime + stime;

                    auto it = prevTimes_.find(pid);
                    if (it != prevTimes_.end() && wallDeltaMs > 0 && clockTicks > 0) {
                        uint64_t deltaTicks = cpuTicks - it->second.kernelUser;
                        double deltaCpuMs = (static_cast<double>(deltaTicks) / clockTicks) * 1000.0;
                        double pct = (deltaCpuMs / static_cast<double>(wallDeltaMs)) * 100.0;
                        info.cpuPercent = std::clamp(pct, 0.0, 100.0 * SystemInfo::logicalCoreCount());
                    }
                    prevTimes_[pid] = { cpuTicks, nowTick };
                }
            }
        }

        // /proc/[pid]/status: VmRSS gives resident memory in kB.
        std::ifstream statusFile("/proc/" + name + "/status");
        std::string line;
        while (std::getline(statusFile, line)) {
            if (line.rfind("VmRSS:", 0) == 0) {
                std::istringstream iss(line.substr(6));
                uint64_t kb = 0;
                iss >> kb;
                info.memoryBytes = kb * 1024ULL;
                break;
            }
        }

        if (info.name.empty()) continue; // process likely exited mid-scan
        next.push_back(std::move(info));
    }
    closedir(proc);

    processes_ = std::move(next);
    lastRefreshMs_ = nowTick;
}

bool ProcessManager::terminate(uint32_t pid, std::string& errorOut) {
    if (kill(static_cast<pid_t>(pid), SIGTERM) != 0) {
        errorOut = "kill(SIGTERM) failed (insufficient privileges?)";
        return false;
    }
    return true;
}

#endif

std::vector<ProcessInfo> ProcessManager::list(ProcessSortKey sortKey, bool descending) const {
    std::vector<ProcessInfo> result = processes_;
    std::sort(result.begin(), result.end(), [&](const ProcessInfo& a, const ProcessInfo& b) {
        switch (sortKey) {
            case ProcessSortKey::Cpu:    return descending ? a.cpuPercent > b.cpuPercent : a.cpuPercent < b.cpuPercent;
            case ProcessSortKey::Memory: return descending ? a.memoryBytes > b.memoryBytes : a.memoryBytes < b.memoryBytes;
            case ProcessSortKey::Name:   return descending ? toLower(a.name) > toLower(b.name) : toLower(a.name) < toLower(b.name);
            case ProcessSortKey::Pid:    return descending ? a.pid > b.pid : a.pid < b.pid;
        }
        return false;
    });

    return result;
}

std::vector<ProcessInfo> ProcessManager::search(const std::string& query) const {
    std::string q = toLower(query);
    std::vector<ProcessInfo> result;
    for (const auto& p : processes_) {
        if (toLower(p.name).find(q) != std::string::npos || std::to_string(p.pid) == query) {
            result.push_back(p);
        }
    }
    return result;
}
