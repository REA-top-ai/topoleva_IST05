#include <iostream>

import list;
import index;

int main(int argc, char *argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: deduplicate_list <list_file>\n";
        return 1;
    }

    try {
        List<int> list(argv[1]);
        Index index(&list);
        List<int> unique_list;
        index.extractToList(&unique_list);
        unique_list.serialize(argv[1]);

        std::cout << "Removed " << list.size() - unique_list.size()
                << " duplicates. Remaining: " << unique_list.size() << '\n';
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
