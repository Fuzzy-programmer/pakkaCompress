#include "bitstream.h"

BitWriter::BitWriter()
    : currentByte(0), bitCount(0) {}

void BitWriter::writeBit(bool bit) {
    currentByte = (currentByte << 1) | (bit ? 1 : 0);
    bitCount++;

    if (bitCount == 8) {
        buffer.push_back(currentByte);
        currentByte = 0;
        bitCount = 0;
    }
}

void BitWriter::writeBits(uint32_t bits, uint8_t length) {
    for (int i = length - 1; i >= 0; --i) {
        bool bit = (bits >> i) & 1;
        writeBit(bit);
    }
}

void BitWriter::flush() {
    if (bitCount > 0) {
        currentByte <<= (8 - bitCount); // pad with zeros
        buffer.push_back(currentByte);
        currentByte = 0;
        bitCount = 0;
    }
}

const std::vector<uint8_t>& BitWriter::getBuffer() const {
    return buffer;
}
