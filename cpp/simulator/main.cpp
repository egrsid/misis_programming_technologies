#include "../driver/output.hpp"

#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string_view>

int main(int argc, char* argv[]) {
    if (argc != 3 || std::string_view(argv[1]) != "--replay") {
        std::cerr << "Usage: navigation_sim --replay FILE\n";
        return 1;
    }
    std::ifstream input(argv[2]);
    if (!input) {
        std::cerr << "Cannot open scenario\n";
        return 1;
    }
    try {
        write_replay(std::cout, navigation::replay(input));
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
