#pragma once

#include <vector>

namespace navigation {

struct Point {
    double x;
    double y;
};

struct Sample {
    Point point;
    double seconds;
};

struct Frame {
    std::vector<Sample> trajectory;
    double speed;
};

class Planner {
public:
    // weight ∈ [0, 1], путь содержит конечные координаты.
    Frame plan(const std::vector<Point>& path, double weight, bool paused) const;
};

} // namespace navigation
