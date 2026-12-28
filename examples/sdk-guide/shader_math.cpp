// A:M shader practice. Standalone C++17, no A:M installation required.
// MSVC Developer Command Prompt
//   cl /std:c++17 /EHsc /W4 shader_math.cpp && shader_math.exe
// Linux
//   c++ -std=c++17 -Wall -Wextra -pedantic shader_math.cpp -o shader_math && ./shader_math
// Tests example math only. Build and render the host adapter separately.
#include <cmath>
#include <cstdio>

namespace practice {
constexpr float bandGain(float lightDot) noexcept {
    return lightDot >= 0.55f ? 1.0f : 0.35f;
}

// Simple first-attribute weight across x = [-1, 1] in this example.
constexpr float rampMix(float x) noexcept {
    return x <= -1.f ? 0.f : x >= 1.f ? 1.f : 0.5f * (x + 1.f);
}

// The v12 Turbulence::Evaluate documentation assigns weight t to attribute 1.
constexpr float mixAttributes(float t, float first, float second) noexcept {
    return t * first + (1.f - t) * second;
}

// Only for a field already identified as a percentage in [0,100].
// Separate the file representation from the 0..1 example used by the shader.
constexpr float opacityFromPercent(float transparencyPercent) noexcept {
    return 1.f - transparencyPercent / 100.f;
}
} // namespace practice

int main() {
    using namespace practice;
    unsigned tests = 0;
    unsigned failures = 0;
    auto check = [&](const char *name, float actual, float expected) {
        ++tests;
        if (!std::isfinite(actual) || std::fabs(actual - expected) > 1.e-6f) {
            ++failures;
            std::fprintf(stderr, "%s expected %.8g, got %.8g\n", name, expected, actual);
        }
    };

    check("below threshold", bandGain(0.549f), 0.35f);
    check("threshold", bandGain(0.55f), 1.f);
    check("above threshold", bandGain(1.f), 1.f);
    check("preserve high values", 3.f * bandGain(1.f), 3.f);
    check("lower bound", rampMix(-2.f), 0.f);
    check("upper bound", rampMix(2.f), 1.f);
    check("left = second", mixAttributes(rampMix(-1.f), 1.f, 0.25f), 0.25f);
    check("center = mean", mixAttributes(rampMix(0.f), 1.f, 0.25f), 0.625f);
    check("right = first", mixAttributes(rampMix(1.f), 1.f, 0.25f), 1.f);
    check("opaque", opacityFromPercent(0.f), 1.f);
    check("78 percent transparent", opacityFromPercent(78.f), 0.22f);
    check("transparent", opacityFromPercent(100.f), 0.f);

    std::printf("%u/%u shader math checks passed. No A:M host was invoked.\n", tests-failures, tests);
    return failures ? 1 : 0;
}
