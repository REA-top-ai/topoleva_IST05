#pragma once

#include <stdexcept>


class ImageError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class FileOpenError : public ImageError {
public:
    using ImageError::ImageError;
};

class FormatError : public ImageError {
public:
    using ImageError::ImageError;
};

class PixelError : public ImageError {
public:
    using ImageError::ImageError;
};
