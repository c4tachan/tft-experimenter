#pragma once

#include <vector>
#include "parameters.hpp"

class SweepManager {
public:
    SweepManager();

    const ParameterSet &current() const;
    size_t index() const;
    size_t total() const;
    void next();
    void prev();

private:
    std::vector<ParameterSet> buildPlan();
    ParameterSet defaultBaseline();
    static std::vector<int> pixelClockSequence(int minHz, int maxHz);

    std::vector<ParameterSet> plan_;
    size_t index_ = 0;
};
