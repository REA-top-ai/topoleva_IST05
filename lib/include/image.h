#ifndef IMAGE_H
#define IMAGE_H

class Image {
public:
    virtual ~Image() = default;

    virtual int width() const = 0;

    virtual long long height() const = 0;

    virtual void print_headers() const = 0;

    virtual void print_corners() = 0;

    virtual void print_pixel(const char *name, long long x, long long y) = 0;

    virtual void read_pixel(long long x, long long y, int &red, int &green, int &blue) = 0;
};

#endif
