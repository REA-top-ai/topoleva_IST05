#include "bmp.h"

#include "errors.h"
#include <memory>
#include <type_traits>
#include <exception>
#include <iostream>

static_assert(std::is_abstract_v<Image>);
static_assert(std::is_base_of_v<Image, BMP>);
static_assert(!std::is_abstract_v<BMP>);
static_assert(std::has_virtual_destructor_v<Image>);

int main(int argc, char **argv) {
    const char *filename = argc > 1 ? argv[1] : "/bmp_reader/images/lena.bmp";
    try {
        std::unique_ptr<Image> image = std::make_unique<BMP>(filename);
        image->print_headers();
        image->print_corners();
        return 0;
    } catch (const FileOpenError &error) {
        std::cerr << "[FileOpenError] " << error.what() << '\n';
        return 1;
    } catch (const FormatError &error) {
        std::cerr << "[FormatError] " << error.what() << '\n';
        return 1;
    } catch (const PixelError &error) {
        std::cerr << "[PixelError] " << error.what() << '\n';
        return 1;
    } catch (const ImageError &error) {
        std::cerr << "[ImageError] " << error.what() << '\n';
        return 1;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
