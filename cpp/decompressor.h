#ifndef DECOMPRESSOR_H
#define DECOMPRESSOR_H

#include <cstdint>
#include <vector>

std::vector<uint8_t> decompressData(const uint8_t* data, size_t size);

#endif // DECOMPRESSOR_H
