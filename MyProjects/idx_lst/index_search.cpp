#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

import list;
import index;

int main(int argc, char *argv[]) {
    if (argc != 4) {
        std::cerr << "Usage: index_search <list_file> <index_file> <integer>\n";
        return 1;
    }

    try {
        std::size_t consumed = 0;
        const int target = std::stoi(argv[3], &consumed);
        if (argv[3][consumed] != '\0') {
            throw std::invalid_argument("Expected an integer: " + std::string(argv[3]));
        }
        List<int> list(argv[1]);
        Index index(argv[2], &list);
        const std::unique_ptr<SearchResult> result(index.search(target));

        if (result->has_exact) {
            std::cout << "Exact match: " << result->exact << '\n';
            return 0;
        }

        std::cout << "No exact match for " << target << '\n';
        if (result->has_lower) {
            std::cout << "Nearest lower: " << result->lower << '\n';
        }
        if (result->has_higher) {
            std::cout << "Nearest higher: " << result->higher << '\n';
        }
        if (!result->has_lower && !result->has_higher) {
            std::cout << "The list is empty.\n";
        }
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
