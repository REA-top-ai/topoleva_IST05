#include <iostream>
#include <stdexcept>
#include <string>

import list;

int main(int argc, char *argv[]) {
    if (argc < 3) {
        std::cerr << "Usage: list_builder <list_file> <integer>...\n";
        return 1;
    }

    try {
        List<int> list;
        for (int i = 2; i < argc; ++i) {
            std::size_t consumed = 0;
            const int value = std::stoi(argv[i], &consumed);
            if (argv[i][consumed] != '\0') {
                throw std::invalid_argument("Expected an integer: " + std::string(argv[i]));
            }
            list.add(value);
        }
        list.serialize(argv[1]);
        std::cout << "Saved " << list.size() << " integers to " << argv[1] << '\n';
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
