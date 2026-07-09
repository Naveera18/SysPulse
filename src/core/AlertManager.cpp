#include "AlertManager.h"
#include <sstream>
#include <iomanip>

void AlertManager::setThresholds(double cpuPct, double memPct, double diskPct) {
    cpuThreshold_ = cpuPct;
    memThreshold_ = memPct;
    diskThreshold_ = diskPct;
}

static std::string formatMessage(const char* resource, double value, double threshold) {
    std::ostringstream oss;
    oss << resource << " usage " << std::fixed << std::setprecision(1) << value
        << "% exceeded threshold of " << threshold << "%";
    return oss.str();
}

std::vector<AlertEvent> AlertManager::evaluate(const PerformanceSample& sample) {
    std::vector<AlertEvent> alerts;

    struct Check {
        AlertType type;
        double value;
        double threshold;
        const char* label;
    };

    Check checks[] = {
        { AlertType::Cpu,    sample.cpuPercent,    cpuThreshold_,  "CPU" },
        { AlertType::Memory, sample.memoryPercent, memThreshold_,  "Memory" },
        { AlertType::Disk,   sample.diskPercent,   diskThreshold_, "Disk" },
    };

    for (const auto& c : checks) {
        int key = static_cast<int>(c.type);
        bool breached = c.value > c.threshold;
        bool wasBreached = currentlyBreached_[key];

        if (breached && !wasBreached) {
            AlertEvent ev;
            ev.timestamp = sample.timestamp;
            ev.type = c.type;
            ev.value = c.value;
            ev.threshold = c.threshold;
            ev.message = formatMessage(c.label, c.value, c.threshold);
            alerts.push_back(ev);
        }
        currentlyBreached_[key] = breached;
    }

    return alerts;
}
