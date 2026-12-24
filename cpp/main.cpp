#include "solve.hpp"
#include <iostream>
#include <iterator>

int main() {
    // Грамматика задания ограничена ASCII-строками без экранирования.
    std::string input{std::istreambuf_iterator<char>(std::cin), {}};
    Lines lines;
    for (auto begin = input.find('"'); begin != std::string::npos;) {
        const auto end = input.find('"', begin + 1);
        if (end == std::string::npos) return 1;
        lines.push_back(input.substr(begin + 1, end - begin - 1));
        begin = input.find('"', end + 1);
    }
    const auto result = solve(lines);
    std::cout << '[';
    const char* comma = "";
    for (const auto& line : result) {
        std::cout << comma << '"' << line << '"';
        comma = ",";
    }
    std::cout << "]\n";
}
