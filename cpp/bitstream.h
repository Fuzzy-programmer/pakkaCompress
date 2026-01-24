#ifndef BITSTREAM_H
#define BITSTREAM_H

#include <cstdint>
#include <vector>

class BitWriter {
public:
    BitWriter();

    // write a single bit (0 or 1)
    void writeBit(bool bit);

    // write multiple bits at once
    void writeBits(uint32_t bits, uint8_t length);

    // flush remaining bits to output
    void flush();

    // access compressed data
    const std::vector<uint8_t>& getBuffer() const;

private:
    std::vector<uint8_t> buffer;
    uint8_t currentByte;
    uint8_t bitCount;
};

#endif // BITSTREAM_H
