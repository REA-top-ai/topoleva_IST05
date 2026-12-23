module;

#include <filesystem>
#include <fstream>
#include <random>
#include <string>
#include <stdexcept>
#include <utility>

export module idx_binary_file;

namespace binary_file {
    static_assert(sizeof(int) == 4);

    export bool read_int(std::istream &input, int &value) {
        if (input.read(reinterpret_cast<char *>(&value), sizeof(value))) {
            return true;
        }
        if (input.eof() && !input.bad() && input.gcount() == 0) {
            return false;
        }
        throw std::runtime_error("Incomplete integer or read error in binary file");
    }

    export void write_int(std::ostream &output, int value) {
        output.write(reinterpret_cast<const char *>(&value), sizeof(value));
    }

    class TemporaryDirectory {
    public:
        explicit TemporaryDirectory(std::filesystem::path destination)
            : path(std::move(destination)) {
            path += ".tmp." + std::to_string(std::random_device{}());
            if (!std::filesystem::create_directory(path)) {
                throw std::runtime_error("Temporary directory already exists: " + path.string());
            }
        }

        ~TemporaryDirectory() {
            std::error_code error;
            std::filesystem::remove(path / "data", error);
            std::filesystem::remove(path, error);
        }

        TemporaryDirectory(const TemporaryDirectory &) = delete;
        TemporaryDirectory &operator=(const TemporaryDirectory &) = delete;
        TemporaryDirectory(TemporaryDirectory &&) = delete;
        TemporaryDirectory &operator=(TemporaryDirectory &&) = delete;

        std::filesystem::path path;
    };

    export template<typename Write>
    void save(const char *filename, Write write) {
        const std::filesystem::path destination(filename);
        const TemporaryDirectory temporary(destination);
        const auto temporary_file = temporary.path / "data";

        std::ofstream output(temporary_file, std::ios::binary);
        if (!output) {
            throw std::runtime_error("Cannot open for writing: " + destination.string());
        }
        write(output);
        output.close();
        if (!output) {
            throw std::runtime_error("Cannot write file: " + destination.string());
        }
        std::filesystem::rename(temporary_file, destination);
    }
}
