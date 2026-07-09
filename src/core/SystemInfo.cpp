#include "SystemInfo.h"
#include <sstream>
#include <fstream>
#include <array>

#if defined(_WIN32)
    #include <windows.h>
    #include <intrin.h>
    #include <lm.h>
#else
    #include <sys/utsname.h>
    #include <sys/sysinfo.h>
    #include <sys/statvfs.h>
    #include <unistd.h>
#endif

std::string SystemInfo::defaultRoot() {
#if defined(_WIN32)
    return "C:\\";
#else
    return "/";
#endif
}

std::string SystemInfo::osName() {
#if defined(_WIN32)
    OSVERSIONINFOEXW info{};
    info.dwOSVersionInfoSize = sizeof(info);
    // GetVersionEx is deprecated but remains reliable for a display string;
    // production code could use RtlGetVersion via ntdll for exact build numbers.
    #pragma warning(push)
    #pragma warning(disable: 4996)
    GetVersionExW(reinterpret_cast<OSVERSIONINFOW*>(&info));
    #pragma warning(pop)
    std::ostringstream oss;
    oss << "Windows " << info.dwMajorVersion << "." << info.dwMinorVersion
        << " (Build " << info.dwBuildNumber << ")";
    return oss.str();
#else
    struct utsname u{};
    if (uname(&u) == 0) {
        std::ostringstream oss;
        oss << u.sysname << " " << u.release << " (" << u.machine << ")";
        return oss.str();
    }
    return "Unknown OS";
#endif
}

std::string SystemInfo::cpuModel() {
#if defined(_WIN32)
    int cpuInfo[4] = {0};
    char brand[0x40] = {0};
    __cpuid(cpuInfo, 0x80000000);
    unsigned int maxExt = static_cast<unsigned int>(cpuInfo[0]);
    if (maxExt >= 0x80000004) {
        __cpuid(reinterpret_cast<int*>(brand), 0x80000002);
        __cpuid(reinterpret_cast<int*>(brand + 16), 0x80000003);
        __cpuid(reinterpret_cast<int*>(brand + 32), 0x80000004);
        return std::string(brand);
    }
    return "Unknown CPU";
#else
    std::ifstream file("/proc/cpuinfo");
    std::string line;
    while (std::getline(file, line)) {
        if (line.rfind("model name", 0) == 0) {
            auto pos = line.find(':');
            if (pos != std::string::npos) {
                return line.substr(pos + 2);
            }
        }
    }
    return "Unknown CPU";
#endif
}

int SystemInfo::logicalCoreCount() {
#if defined(_WIN32)
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    return static_cast<int>(si.dwNumberOfProcessors);
#else
    long n = sysconf(_SC_NPROCESSORS_ONLN);
    return n > 0 ? static_cast<int>(n) : 1;
#endif
}

uint64_t SystemInfo::totalRamBytes() {
#if defined(_WIN32)
    MEMORYSTATUSEX mem{};
    mem.dwLength = sizeof(mem);
    GlobalMemoryStatusEx(&mem);
    return mem.ullTotalPhys;
#else
    struct sysinfo si{};
    if (sysinfo(&si) == 0) {
        return static_cast<uint64_t>(si.totalram) * si.mem_unit;
    }
    return 0;
#endif
}

uint64_t SystemInfo::totalDiskBytes(const std::string& rootPath) {
#if defined(_WIN32)
    ULARGE_INTEGER totalBytes{};
    if (GetDiskFreeSpaceExA(rootPath.c_str(), nullptr, &totalBytes, nullptr)) {
        return totalBytes.QuadPart;
    }
    return 0;
#else
    struct statvfs vfs{};
    if (statvfs(rootPath.c_str(), &vfs) == 0) {
        return static_cast<uint64_t>(vfs.f_blocks) * vfs.f_frsize;
    }
    return 0;
#endif
}

std::string SystemInfo::hostName() {
#if defined(_WIN32)
    char buffer[256];
    DWORD size = sizeof(buffer);
    if (GetComputerNameA(buffer, &size)) {
        return std::string(buffer);
    }
    return "UNKNOWN-HOST";
#else
    char buffer[256];
    if (gethostname(buffer, sizeof(buffer)) == 0) {
        return std::string(buffer);
    }
    return "unknown-host";
#endif
}

uint64_t SystemInfo::uptimeSeconds() {
#if defined(_WIN32)
    return static_cast<uint64_t>(GetTickCount64() / 1000);
#else
    struct sysinfo si{};
    if (sysinfo(&si) == 0) {
        return static_cast<uint64_t>(si.uptime);
    }
    return 0;
#endif
}

std::string SystemInfo::uptimeString() {
    uint64_t secs = uptimeSeconds();
    uint64_t days = secs / 86400;
    uint64_t hours = (secs % 86400) / 3600;
    uint64_t mins = (secs % 3600) / 60;

    std::ostringstream oss;
    if (days > 0) oss << days << "d ";
    oss << hours << "h " << mins << "m";
    return oss.str();
}
