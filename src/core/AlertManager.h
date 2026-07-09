#pragma once
#include "ProcessInfo.h"
#include <vector>
#include <unordered_map>

// Compares a performance sample against configured thresholds and produces
// AlertEvents. Debounces so the same alert type doesn't fire every single
// tick while a resource stays over threshold - only on crossing the line
// and then again after it recovers and re-crosses.
class AlertManager {
public:
    void setThresholds(double cpuPct, double memPct, double diskPct);

    // Returns any newly-triggered alerts for this sample.
    std::vector<AlertEvent> evaluate(const PerformanceSample& sample);

private:
    double cpuThreshold_ = 85.0;
    double memThreshold_ = 85.0;
    double diskThreshold_ = 90.0;

    std::unordered_map<int, bool> currentlyBreached_; // keyed by AlertType cast to int
};
