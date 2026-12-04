#include "navigation/replay.hpp"

#include <iostream>
#include <sstream>

int main() {
    std::istringstream input(
        "ros route 1 3 0 0 9 2 4 0\n"
        "sim pause 1\n"
        "sim route 0 2 100 0 105 0\n"
        "ros pause 1\n"
        "ros pause 0\n");
    const auto frames = navigation::replay(input);
    if (frames.size() != 5 || frames[0].client != "ros" || frames[1].client != "sim" ||
        frames[0].plan.speed != 1 || frames[1].plan.speed != 0 ||
        frames[2].path.size() != 2 || frames[2].path.front().x != 100 ||
        frames[2].plan.speed != 0 || frames[3].plan.speed != 0 || frames[4].plan.speed != 1 ||
        frames[4].path.size() != 3 || frames[4].path[1].x != 9 ||
        frames[4].plan.trajectory.size() != 3 || frames[4].plan.trajectory[1].point.x != 2) {
        std::cerr << "Replay did not preserve the independent state of two clients\n";
        return 1;
    }
    std::istringstream empty;
    return navigation::replay(empty).empty() ? 0 : 1;
}
