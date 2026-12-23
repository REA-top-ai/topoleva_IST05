#include <filesystem>
#include <iostream>

import list;
import index;

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Usage: index_builder <list_file> <index_file>\n";
        return 1;
    }

    try {
        List<int> list(argv[1]);
        std::error_code error;
        if (std::filesystem::equivalent(argv[1], argv[2], error)) {
            std::cerr << "Choose a different file for the index.\n";
            return 1;
        }
        Index index(&list);
        index.rebalance();
        index.serialize(argv[2]);
        std::cout << "Saved index to " << argv[2] << '\n';
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
