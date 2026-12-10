#include "navigation/replay.hpp"

#include <stdexcept>

namespace navigation {
namespace {

struct ClientState {
    std::vector<Point> path;
    double weight = 1;
    bool paused = false;
};

}

std::vector<ReplayFrame> replay(std::istream& input) {
    ClientState ros;
    ClientState sim;
    const Planner planner;
    std::vector<ReplayFrame> frames;

    std::string client;
    std::string operation;
    while (input >> client) {
        if ((client != "ros" && client != "sim") || !(input >> operation)) {
            throw std::runtime_error("Invalid replay event");
        }
        auto& state = client == "ros" ? ros : sim;

        if (operation == "route") {
            std::size_t count;
            if (!(input >> state.weight >> count) || count > 64) {
                throw std::runtime_error("Invalid replay route");
            }
            state.path.resize(count);
            for (auto& point : state.path) {
                if (!(input >> point.x >> point.y)) {
                    throw std::runtime_error("Incomplete replay route");
                }
            }
        } else if (operation == "pause") {
            if (!(input >> state.paused)) {
                throw std::runtime_error("Invalid replay pause");
            }
        } else {
            throw std::runtime_error("Unknown replay operation");
        }

        frames.push_back({client, state.path, planner.plan(state.path, state.weight, state.paused)});
    }
    return frames;
}

} // namespace navigation
