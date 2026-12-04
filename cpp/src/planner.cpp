#include "navigation/planner.hpp"

#include <cmath>

namespace navigation {
namespace {

std::vector<Point> smooth(const std::vector<Point>& path, double weight) {
    auto result = path;
    for (std::size_t i = 1; i + 1 < path.size(); ++i) {
        const auto& previous = path[i - 1];
        const auto& current = path[i];
        const auto& next = path[i + 1];
        result[i] = {
            current.x + weight * ((previous.x + next.x) / 2 - current.x),
            current.y + weight * ((previous.y + next.y) / 2 - current.y),
        };
    }
    return result;
}

std::vector<Sample> parameterize(const std::vector<Point>& path) {
    std::vector<Sample> trajectory;
    trajectory.reserve(path.size());
    double seconds = 0;
    for (std::size_t i = 0; i < path.size(); ++i) {
        if (i > 0) {
            // Номинальная скорость траектории равна 1 м/с.
            seconds += std::hypot(path[i].x - path[i - 1].x, path[i].y - path[i - 1].y);
        }
        trajectory.push_back({path[i], seconds});
    }
    return trajectory;
}

} // namespace

Frame Planner::plan(const std::vector<Point>& path, double weight, bool paused) const {
    if (path.empty()) {
        return {{}, 0};
    }

    return {parameterize(smooth(path, weight)), paused ? 0.0 : 1.0};
}

} // namespace navigation
