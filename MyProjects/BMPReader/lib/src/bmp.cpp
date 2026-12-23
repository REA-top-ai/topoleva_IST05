#include "bmp.h"
#include "errors.h"

// Инварианты проверяются в отладочной сборке. Проверки файла действуют всегда.
#define BMP_ASSERT(condition) assert((condition))

#include <cassert>
#include <climits>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

static_assert(CHAR_BIT == 8, "BMP requires eight-bit bytes.");
static_assert(USHRT_MAX == 0xFFFFu, "BMP requires a 16-bit unsigned short.");
static_assert(UINT_MAX == 0xFFFFFFFFu && INT_MAX == 2147483647 &&
              INT_MIN == -2147483647 - 1,
              "BMP requires 32-bit int and unsigned int.");

constexpr int file_header_size = 14;
constexpr int min_dib_size = 40;

// В BMP младший байт идет первым (little-endian).
unsigned short to_u16(const unsigned char* bytes) {
    const unsigned int value = bytes[0] | (static_cast<unsigned int>(bytes[1]) << 8);
    return static_cast<unsigned short>(value);
}

// Сдвигами собираю 4 байта в одно число, | объединяет биты.
unsigned int to_u32(const unsigned char* bytes) {
    return static_cast<unsigned int>(bytes[0])
        | (static_cast<unsigned int>(bytes[1]) << 8)
        | (static_cast<unsigned int>(bytes[2]) << 16)
        | (static_cast<unsigned int>(bytes[3]) << 24);
}

// Если старший бит равен 1, вычитаю 2^32 для получения числа со знаком.
int to_i32(const unsigned char* bytes) {
    const unsigned int value = to_u32(bytes);
    if (value >= (1u << 31)) {
        return static_cast<int>(static_cast<long long>(value) - (1LL << 32));
    }
    return static_cast<int>(value);
}

}  // namespace

// Двоичный режим нужен для чтения исходных байтов.
BMP::BMP(const char* filename) : file_(filename, std::ios::binary) {
    if (!file_.is_open()) {
        throw FileOpenError(std::string("open error: ") + filename);
    }
    read_header();
    BMP_ASSERT(file_.is_open() && width_ > 0 && height_ != 0 && planes_ == 1 && valid_format());
}

bool BMP::read_bytes(unsigned char* bytes, int count) {
    return static_cast<bool>(file_.read(reinterpret_cast<char*>(bytes), count));
}

// Первые 54 байта содержат нужные поля заголовка.
void BMP::read_header() {
    constexpr int header_bytes = file_header_size + min_dib_size;
    unsigned char data[header_bytes];
    if (!read_bytes(data, header_bytes)) {
        throw FormatError("BMP error: incomplete BMP header");
    }
    if (data[0] != 'B' || data[1] != 'M') {
        throw FormatError("BMP error: invalid BMP signature");
    }

    // Читаю поля по их смещениям от начала файла.
    file_size_          = to_u32(data + 2);
    pixel_offset_       = to_u32(data + 10);
    dib_size_           = to_u32(data + 14);
    width_              = to_i32(data + 18);
    height_             = to_i32(data + 22);
    planes_             = to_u16(data + 26);
    bits_per_pixel_     = to_u16(data + 28);
    compression_        = to_u32(data + 30);
    image_size_         = to_u32(data + 34);
    x_pixels_per_meter_ = to_i32(data + 38);
    y_pixels_per_meter_ = to_i32(data + 42);
    colors_used_        = to_u32(data + 46);
    colors_important_   = to_u32(data + 50);

    if (dib_size_ < min_dib_size) {
        throw FormatError("BMP error: unsupported DIB header (need at least 40 bytes)");
    }
    if (pixel_offset_ < static_cast<long long>(dib_size_) + file_header_size) {
        throw FormatError("BMP error: pixel offset overlaps the BMP headers");
    }
    if (planes_ != 1 || width_ <= 0 || height_ == 0) {
        throw FormatError("BMP error: invalid BMP dimensions or plane count");
    }
    if (!valid_format()) {
        throw FormatError("BMP error: unsupported format (expected 16/24/32 bpp with supported compression)");
    }

    if (bits_per_pixel_ == 16) read_masks();
    file_.seekg(0, std::ios::end);
    const long long actual_size = static_cast<long long>(file_.tellg());
    // Проверяю число полных строк через деление, чтобы избежать переполнения.
    if (actual_size < pixel_offset_ ||
        height() > (actual_size - pixel_offset_) / row_size()) {
        throw FormatError("BMP error: incomplete BMP pixel data");
    }
}

bool BMP::valid_format() const {
    if (bits_per_pixel_ == 16)
        return compression_ == 0 || compression_ == 3 || compression_ == 6;
    return (bits_per_pixel_ == 24 || bits_per_pixel_ == 32) && compression_ == 0;
}

void BMP::read_masks() {
    if (compression_ == 0) {
        masks_[0] = 0x7C00;
        masks_[1] = 0x03E0;
        masks_[2] = 0x001F;
        return;
    }
    // Поток уже находится на байте 54. При BI_ALPHABITFIELDS проверяем и альфа-маску.
    const int count = compression_ == 6 ? 4 : 3;
    const unsigned int bytes = 4U * count;
    if ((dib_size_ != 40 && dib_size_ < 40 + bytes) || pixel_offset_ < 54 + bytes)
        throw FormatError("Missing color masks");
    unsigned int used = 0;
    for (int i = 0; i < count; ++i) {
        unsigned char data[4];
        if (!read_bytes(data, 4)) throw FormatError("Incomplete color mask");
        const unsigned int mask = to_u32(data);
        if (!mask || mask > 0xFFFFu || (mask & used))
            throw FormatError("Invalid or overlapping masks");
        unsigned int bits = mask;
        while ((bits & 1u) == 0) bits >>= 1;
        if (bits & (bits + 1u)) throw FormatError("Non-contiguous mask");
        used |= mask;
        if (i < 3) masks_[i] = mask;
    }
}

namespace {
int extract_channel(unsigned int value, unsigned int mask) {
    BMP_ASSERT(mask != 0);
    unsigned int shift = 0;
    while (((mask >> shift) & 1u) == 0) ++shift;
    return static_cast<int>(((value & mask) >> shift) * 255u / (mask >> shift));
}
}

int BMP::width() const {
    return width_;
}

// Беру модуль высоты через long long, чтобы избежать переполнения.
long long BMP::height() const {
    const long long signed_height = height_;
    return signed_height < 0 ? -signed_height : signed_height;
}

long long BMP::row_size() const {
    // Здесь размеры и глубина цвета уже проверены.
    BMP_ASSERT(width_ > 0);
    BMP_ASSERT(valid_format());

    const long long bytes_per_pixel = bits_per_pixel_ / 8;
    const long long row_bytes = width_ * bytes_per_pixel;
    // Дополняю длину строки до кратной 4 (например, 6 -> 8).
    return ((row_bytes + 3) / 4) * 4;
}

void BMP::print_headers() const {
    std::cout << "signature: BM\n"
              << "file size: " << file_size_ << '\n'
              << "data offset: " << pixel_offset_ << '\n'
              << "info header size: " << dib_size_ << '\n'
              << "width: " << width_ << '\n'
              << "height: " << height_ << '\n'
              << "planes: " << planes_ << '\n'
              << "bits per pixel: " << bits_per_pixel_ << '\n'
              << "compression: " << compression_ << '\n'
              << "image size: " << image_size_ << '\n'
              << "x pixels per meter: " << x_pixels_per_meter_ << '\n'
              << "y pixels per meter: " << y_pixels_per_meter_ << '\n'
              << "colors used: " << colors_used_ << '\n'
              << "colors important: " << colors_important_ << '\n';
}

void BMP::print_corners() {
    const long long right = width() - 1;
    const long long bottom = height() - 1;

    std::cout << "corner pixels:\n";
    print_pixel("top-left", 0, 0);
    print_pixel("top-right", right, 0);
    print_pixel("bottom-left", 0, bottom);
    print_pixel("bottom-right", right, bottom);
}

void BMP::print_pixel(const char* name, long long x, long long y) {
    int red = 0;
    int green = 0;
    int blue = 0;
    read_pixel(x, y, red, green, blue);
    std::cout << name << ": R=" << red << " G=" << green << " B=" << blue
              << ", brightness=" << calc_brightness(red, green, blue) << '\n';
}

void BMP::read_pixel(long long x, long long y, int& red, int& green, int& blue) {
    const long long rows = height();
    if (x < 0 || x >= width_ || y < 0 || y >= rows) {
        throw PixelError("BMP error: pixel coordinates out of range");
    }

    // Положительная высота: строки снизу вверх, отрицательная: сверху вниз.
    const long long row = height_ > 0 ? rows - 1 - y : y;
    const long long bytes_per_pixel = bits_per_pixel_ / 8;
    // Адрес пикселя = начало данных + смещение строки + смещение по x.
    const long long position = pixel_offset_ + row * row_size() + x * bytes_per_pixel;

    // При 32 битах шаг 4 байта, но для RGB читаю только 3.
    unsigned char bgr[3];
    file_.clear();
    if (!file_.seekg(position, std::ios::beg)) {
        throw PixelError("BMP error: unable to seek to pixel");
    }
    if (!read_bytes(bgr, bits_per_pixel_ == 16 ? 2 : 3)) {
        throw PixelError("BMP error: unable to read pixel");
    }

    if (bits_per_pixel_ == 16) {
        const unsigned int value = to_u16(bgr);
        red = extract_channel(value, masks_[0]);
        green = extract_channel(value, masks_[1]);
        blue = extract_channel(value, masks_[2]);
        return;
    }
    // В файле BGR, поэтому меняю порядок каналов.
    red = bgr[2];
    green = bgr[1];
    blue = bgr[0];
}

// Взвешенная яркость: зеленый канал дает наибольший вклад.
double BMP::calc_brightness(int red, int green, int blue) {
    // Каждый канал прочитан из одного байта.
    BMP_ASSERT(red >= 0 && red <= 255);
    BMP_ASSERT(green >= 0 && green <= 255);
    BMP_ASSERT(blue >= 0 && blue <= 255);

    return 0.299 * red + 0.587 * green + 0.114 * blue;
}
