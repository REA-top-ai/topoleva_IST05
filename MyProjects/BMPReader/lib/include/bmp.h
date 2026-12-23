#ifndef BMP_READER_BMP_H
#define BMP_READER_BMP_H

#include "image.h"
#include <fstream>

class BMP final : public Image {
public:
    explicit BMP(const char* filename);

    ~BMP() override = default;
    BMP(const BMP&) = delete;
    BMP& operator=(const BMP&) = delete;

    int width() const override;
    long long height() const override;
    void print_headers() const override;
    void print_corners() override;
    void print_pixel(const char* name, long long x, long long y) override;
    // RGB записываются через ссылки, при ошибке выбрасывается исключение.
    void read_pixel(long long x, long long y, int& red, int& green, int& blue) override;

private:
    unsigned int masks_[3]{};
    void read_masks();
    bool valid_format() const;
    static double calc_brightness(int red, int green, int blue);
    void read_header();
    bool read_bytes(unsigned char* bytes, int count);
    long long row_size() const;

    std::ifstream file_;
    unsigned int file_size_{};
    unsigned int pixel_offset_{};
    unsigned int dib_size_{};
    int width_{};
    int height_{};
    unsigned short planes_{};
    unsigned short bits_per_pixel_{};
    unsigned int compression_{};
    unsigned int image_size_{};
    int x_pixels_per_meter_{};
    int y_pixels_per_meter_{};
    unsigned int colors_used_{};
    unsigned int colors_important_{};
};

#endif
