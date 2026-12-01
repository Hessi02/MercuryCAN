#include "system.hpp"

#include <cmath>

void System::process(uint32_t tickCountMs) {
    constexpr double cutOffFrequency = 1.0; 

    static double y = input;
    static uint32_t lastTickMs = tickCountMs;

    const uint32_t timeDeltaMs = tickCountMs - lastTickMs;
    lastTickMs = tickCountMs;

    const double timeDeltaS = timeDeltaMs / 1000.0;
    const double alpha = 1.0 - std::exp(-2.0 * M_PI * cutOffFrequency * timeDeltaS);

    y += alpha * (input - y);
    output = y;
}