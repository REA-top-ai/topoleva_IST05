module;

#include <fstream>
#include <stdexcept>
#include <string>

module list;
import idx_binary_file;

void list_io::load(List<int> &list, const char *filename) {
    std::ifstream input(filename, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Cannot open list: " + std::string(filename));
    }
    int value;
    while (binary_file::read_int(input, value)) {
        list.add(value);
    }
}

void list_io::save(const List<int> &list, const char *filename) {
    if (!list.check_invariant() || list.head != &list) {
        throw std::logic_error("List invariant violated");
    }
    binary_file::save(filename, [&list](std::ostream &output) {
        for (int value : list) {
            binary_file::write_int(output, value);
        }
    });
}
