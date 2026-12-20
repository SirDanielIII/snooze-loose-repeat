#include "raylib.h"

#include <cmath>

namespace {
    // Five 100 ms samples give a rolling half-second rate without storing
    // per-frame timestamps or dividing by a single browser clock tick.
    struct Sample {
        double time;
        unsigned frames;
    };
    constexpr unsigned sampleCount = 5;
    Sample history[sampleCount]{};
    unsigned next = 0;
    unsigned frames = 0;
    double lastSample = 0;
    double lastFrame = 0;
    int fps = 0;
}

extern "C" void __real_EndDrawing();

extern "C" void __wrap_EndDrawing() {
    __real_EndDrawing();
    const double now = GetTime();
    ++frames;
    if (frames == 1 || now - lastFrame > 0.5) {
        // Exclude suspended tabs and keep the last reading until a fresh sample.
        for (auto &sample : history) sample = {now, frames};
        lastSample = now;
    }
    lastFrame = now;
    if (now - lastSample < 0.1) return;

    auto &oldest = history[next];
    fps = static_cast<int>(std::round((frames - oldest.frames) / (now - oldest.time)));
    oldest = {now, frames};
    next = (next + 1) % sampleCount;
    lastSample = now;
}

extern "C" int __wrap_GetFPS() {
    return fps;
}
