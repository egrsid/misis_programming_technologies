#pragma once

#include "navigation/planner.hpp"
#include <istream>
#include <string>

namespace navigation {

struct ReplayFrame {
    std::string client;
    std::vector<Point> path;
    Frame plan;
};

std::vector<ReplayFrame> replay(std::istream& input);

} // namespace navigation
