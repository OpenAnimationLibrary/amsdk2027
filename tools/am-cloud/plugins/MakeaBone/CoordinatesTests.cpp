#include "Coordinates.h"
#include <cassert>
#include <limits>

// Reconstruct the displacement using the same +Z basis as Quaternion::GetZAxis.
// Check lateral components separately so a long bone cannot hide a lost offset.
static void CheckRotation(double dx, double dy, double dz) {
    const auto q = makeabone::RotationFromZ(dx, dy, dz);
    const double x = q.x, y = q.y, z = q.z, w = q.w;
    assert(std::abs(x*x + y*y + z*z + w*w - 1.0) < 2e-7);
    const double length = std::hypot(dx, dy, dz);
    const double actualX = length * 2.0 * (x*z + w*y);
    const double actualY = length * 2.0 * (y*z - w*x);
    const double actualZ = length * (w*w + z*z - x*x - y*y);
    assert(std::abs(actualX - dx) <= 3e-7 * std::abs(dx));
    assert(std::abs(actualY - dy) <= 3e-7 * std::abs(dy));
    assert(std::abs(actualZ - dz) <= 3e-7 * length);
}

int main() {
    using namespace makeabone;
    float value = 123.0f;
    assert(ParseCoordinate(" -2.5 ", value) && value == -2.5f);
    assert(ParseCoordinate("+1e2", value) && value == 100.0f);
    assert(ParseCoordinate(".25", value) && value == 0.25f);
    assert(ParseCoordinate("-1000000", value) && value == -1000000.0f);
    for (const char *invalid : {"", " ", "nan", "inf", "-inf", "1e100", "2cm",
                               "1,2", "1000001", "--2", "+-2", "++2", "+", "1 2"}) {
        value = 123.0f;
        assert(!ParseCoordinate(invalid, value) && value == 123.0f);
    }
    const float ordinary[6] = {-2.5f, 4.0f, -6.0f, 1.0f, 8.0f, -10.0f};
    assert(ValidEndpoints(ordinary));
    const float same[6] = {1, 2, 3, 1, 2, 3};
    assert(!ValidEndpoints(same));
    const float tooShort[6] = {0, 0, 0, 0, 1e-6f, 0};
    assert(!ValidEndpoints(tooShort));
    const float large[6] = {-1000000, -1000000, -1000000, 1000000, 1000000, 1000000};
    assert(ValidEndpoints(large));
    const float invalid[6] = {0, 0, 0, 0, std::numeric_limits<float>::infinity(), 0};
    assert(!ValidEndpoints(invalid));
    for (int axis = 0; axis < 3; ++axis) {
        for (float sign : {-1.0f, 1.0f}) {
            float points[6] = {};
            points[axis + 3] = sign * 10.0f;
            assert(ValidEndpoints(points));
            CheckRotation(points[3], points[4], points[5]);
        }
    }
    for (double sign : {-1.0, 1.0}) {
        CheckRotation(1, 0, sign * 1000);
        CheckRotation(-2, 3, sign * 10000);
        CheckRotation(0, -0.00001, sign * 1000000);
        CheckRotation(3, -4, sign * 12);
        CheckRotation(2e6, -2e6, sign * 2e6);
    }
    assert(RotationFromZ(0, 0, -1).y == 1.0f);
    return 0;
}
