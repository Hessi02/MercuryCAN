#include "system.hpp"

#include <cmath>

void System::process(uint32_t tickCountMs) {
    constexpr double naturalFrequencyHz = 1.0;
    constexpr double dampingRatio = 0.7;

    static double y = input;
    static double velocity = 0.0;
    static uint32_t lastTickMs = tickCountMs;

    const uint32_t timeDeltaMs = tickCountMs - lastTickMs;
    lastTickMs = tickCountMs;

    const double timeDeltaS = timeDeltaMs / 1000.0;
    if (timeDeltaS <= 0.0) {
        output = y;
        return;
    }

    const double naturalFrequency = 2.0 * M_PI * naturalFrequencyHz;
    
    const double acceleration =
        naturalFrequency * naturalFrequency * (input - y)
        - 2.0 * dampingRatio * naturalFrequency * velocity;

    velocity += acceleration * timeDeltaS;
    y += velocity * timeDeltaS;
    output = y;
}