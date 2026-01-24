#ifndef COMPRESSOR_H
#define COMPRESSOR_H

#include <cstdint>
#include <vector>

std::vector<uint8_t> compressData(const uint8_t* data, size_t size);

#endif // COMPRESSOR_H
