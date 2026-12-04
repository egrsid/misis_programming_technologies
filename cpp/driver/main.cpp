#include "output.hpp"

#include <iostream>
#include <iterator>
#include <sstream>
#include <stdexcept>

// Контракт раннера содержит ровно одно поле "scenario" с ASCII-событиями.
static std::string read_scenario(std::istream& in) {
    const std::string json{std::istreambuf_iterator<char>(in), {}};
    const auto key = json.find("\"scenario\"");
    if (key == std::string::npos) {
        throw std::runtime_error("No scenario field");
    }
    const auto colon = json.find(':', key + 10);
    const auto start = colon == std::string::npos ? colon : json.find('"', colon + 1);
    if (start == std::string::npos) {
        throw std::runtime_error("No scenario string");
    }

    std::string scenario;
    for (auto i = start + 1; i < json.size(); ++i) {
        char ch = json[i];
        if (ch == '"') {
            return scenario;
        }
        if (ch == '\\' && ++i < json.size()) {
            switch (json[i]) {
                case 'n': ch = '\n'; break;
                case 'r': ch = '\r'; break;
                case 't': ch = '\t'; break;
                default: throw std::runtime_error("Unsupported escape");
            }
        }
        scenario += ch;
    }
    throw std::runtime_error("Unterminated scenario");
}

int main() {
    try {
        std::istringstream scenario(read_scenario(std::cin));
        write_replay(std::cout, navigation::replay(scenario));
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
