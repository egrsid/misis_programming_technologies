#pragma once
#include <algorithm>
#include <set>
#include <sstream>
#include <string>
#include <vector>

using Lines = std::vector<std::string>;

inline Lines solve(const Lines& input) {
    std::set<std::pair<std::string, std::string>> seen;
    Lines result;
    for (auto line : input) {
    // TODO: реализуйте расширение из README.
        std::istringstream record(line);
        std::string day, slot, value;
        if (record >> day >> slot >> value && seen.emplace(day, slot).second) {
            result.push_back(day + " " + slot + " " + value);
        }
    }
    return result;
}
