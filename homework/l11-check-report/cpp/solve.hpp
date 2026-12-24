#pragma once
#include <map>
#include <sstream>
#include <string>
#include <vector>

using Lines = std::vector<std::string>;

using Scores = std::map<std::pair<std::string, std::string>, int>;

struct Attempt {
    std::string group, student;
    int score = 0;
};

inline Attempt parseAttempt(const std::string& line) {
    std::istringstream attempt(line);
    Attempt data;
    attempt >> data.group >> data.student >> data.score;
    return data;
}

inline Scores collectScores(const Lines& input) {
    Scores scores;
    for (std::size_t i = 1; i < input.size(); ++i) {
        auto [group, student, score] = parseAttempt(input[i]);
        scores[{group, student}] = score;
    }
    return scores;
}

inline Lines formatReport(const Scores& scores, char separator) {
    Lines result;
    for (const auto& [key, score] : scores) {
        result.push_back(key.first + separator + key.second + separator + std::to_string(score));
    }
    return result;
}

inline Lines solve(const Lines& input) {
    if (input.empty()) return {};
    char separator = input[0] == "csv" ? ',' : ' ';
    return formatReport(collectScores(input), separator);
}
