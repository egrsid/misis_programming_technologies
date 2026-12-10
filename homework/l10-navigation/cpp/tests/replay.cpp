#include "navigation/replay.hpp"

#include <iostream>
#include <sstream>

static bool pause_resume() {
    std::istringstream input(
        "ros route 0.5 3 0 0 3 8 6 0\n"
        "ros pause 1\n"
        "ros pause 0\n");
    const auto frames = navigation::replay(input);
    if (frames.size() != 3) {
        return false;
    }
    const double speeds[] = {1, 0, 1};
    for (std::size_t i = 0; i < frames.size(); ++i) {
        const auto& frame = frames[i];
        const auto& trajectory = frame.plan.trajectory;
        if (frame.client != "ros" || frame.plan.speed != speeds[i] ||
            frame.path.size() != 3 || frame.path[1].y != 8 ||
            trajectory.size() != 3 || trajectory[1].point.y != 4 ||
            trajectory[1].seconds != 5 || trajectory.back().seconds != 10) {
            return false;
        }
    }
    return true;
}

static bool independent_clients() {
    std::istringstream input(
        "ros route 1 3 0 0 9 2 4 0\n"
        "sim pause 1\n"
        "sim route 0 3 100 0 103 4 106 0\n"
        "ros route 1 3 0 0 9 2 4 0\n"
        "sim pause 0\n"
        "ros pause 1\n"
        "sim route 0 3 100 0 103 4 106 0\n"
        "ros pause 0\n");
    const auto frames = navigation::replay(input);
    const double speeds[] = {1, 0, 0, 1, 1, 0, 1, 1};
    const char* clients[] = {"ros", "sim", "sim", "ros", "sim", "ros", "sim", "ros"};
    if (frames.size() != 8 || !frames[1].path.empty() || !frames[1].plan.trajectory.empty()) {
        return false;
    }
    for (std::size_t i = 0; i < frames.size(); ++i) {
        const auto& frame = frames[i];
        if (frame.client != clients[i] || frame.plan.speed != speeds[i]) {
            return false;
        }
        if (i == 1) {
            continue;
        }
        const bool ros = frame.client == "ros";
        const auto& trajectory = frame.plan.trajectory;
        if (frame.path.size() != 3 || trajectory.size() != 3 ||
            frame.path[1].x != (ros ? 9 : 103) ||
            trajectory[1].point.x != (ros ? 2 : 103)) {
            return false;
        }
    }
    return true;
}

int main() {
    if (!pause_resume()) {
        std::cerr << "Replay did not preserve the route while pausing and resuming\n";
        return 1;
    }
    if (!independent_clients()) {
        std::cerr << "Replay did not preserve the independent state of two clients\n";
        return 1;
    }
    std::istringstream empty;
    return navigation::replay(empty).empty() ? 0 : 1;
}
