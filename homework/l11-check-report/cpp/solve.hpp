#pragma once
#include <map>
#include <sstream>
#include <string>
#include <vector>

using Lines = std::vector<std::string>;

inline Lines solve(const Lines& input) {
    if (input.empty()) return {};
    std::map<std::pair<std::string, std::string>, int> scores;
    for (std::size_t i = 1; i < input.size(); ++i) {
        std::istringstream attempt(input[i]);
        std::string group, student;
        int score = 0;
        attempt >> group >> student >> score;
        scores[{group, student}] = score;
    }
    char separator = ' ';
    // TODO: реализуйте расширение из README.
    Lines result;
    for (const auto& [key, score] : scores) {
        result.push_back(key.first + separator + key.second + separator + std::to_string(score));
    }
    return result;
}
