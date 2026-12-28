#include "ReportMath.h"
#include "../AMModelReport/SplineWalk.h"
#include <iostream>
#include <limits>
#include <vector>

namespace {
struct TestCP {
    TestCP *next = nullptr;
    bool closing = false;
    TestCP *GetNext() const { return next; }
    bool IsLoop() const { return closing; }
};

using Visits = std::vector<TestCP *>;
Visits collect(TestCP *first) {
    Visits visits;
    am_reports::walkSpline(first, [&](TestCP *cp) {
        if (visits.size() >= 3) throw std::logic_error("Repeated a CP in a three-point fixture.");
        visits.push_back(cp);
    });
    return visits;
}

bool rejected(TestCP *first) {
    try { collect(first); }
    catch (const std::runtime_error &) { return true; }
    return false;
}

void testSplineWalk() {
    TestCP tail, middle{&tail}, first{&middle};
    const Visits expected{&first, &middle, &tail};
    if (!collect(nullptr).empty() || collect(&tail) != Visits{&tail} || collect(&first) != expected)
        throw std::runtime_error("Empty or open spline visited incorrectly.");

    tail.closing = true;
    if (collect(&first) != expected)
        throw std::runtime_error("Closed spline with a null successor visited incorrectly.");
    tail.next = &first;
    if (collect(&first) != expected)
        throw std::runtime_error("Closed spline must visit each CP exactly once.");

    tail.closing = false;
    if (!rejected(&first)) throw std::runtime_error("Unmarked return to first CP accepted.");
    tail.next = &middle;
    if (!rejected(&first)) throw std::runtime_error("Interior cycle accepted.");
    tail.closing = true;
    if (!rejected(&first)) throw std::runtime_error("Loop marker pointing to an interior CP accepted.");
}
}  // namespace

int main() {
    using am_reports::PositionStats;
    PositionStats stats;
    if (stats.count || stats.invalid || stats.mean() != std::array<double, 3>{}) return 1;
    stats.add(-2, 4, 0);
    if (stats.count != 1 || stats.minimum != stats.maximum || stats.mean()[0] != -2) return 2;
    stats.add(6, -4, 10);
    if (stats.count != 2 || stats.minimum != std::array<double, 3>{-2, -4, 0} ||
        stats.maximum != std::array<double, 3>{6, 4, 10} ||
        stats.mean() != std::array<double, 3>{2, 0, 5}) return 3;
    stats.add(std::numeric_limits<double>::quiet_NaN(), 0, 0);
    stats.add(0, std::numeric_limits<double>::infinity(), 0);
    if (stats.count != 2 || stats.invalid != 2 || stats.mean()[2] != 5) return 4;
    PositionStats large;
    const double v = std::numeric_limits<float>::max();
    large.add(v, -v, v); large.add(-v, v, -v);
    if (large.count != 2 || large.mean() != std::array<double, 3>{}) return 5;
    std::cout << "PASS: empty, single, bounds, mean, invalid coordinates and float-range positions.\n";
    try { testSplineWalk(); }
    catch (const std::exception &error) {
        std::cerr << "Spline traversal failed: " << error.what() << '\n';
        return 6;
    }
    std::cout << "PASS: empty, open and closed splines, including malformed cycle rejection.\n";
    return 0;
}
