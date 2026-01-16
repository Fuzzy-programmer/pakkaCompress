#include "decompressor.h"
#include "huffman.h"

#include <stdexcept>

static uint32_t readUint32(const uint8_t*& ptr) {
    uint32_t value =
        (ptr[0] << 24) |
        (ptr[1] << 16) |
        (ptr[2] << 8)  |
        (ptr[3]);
    ptr += 4;
    return value;
}


std::vector<uint8_t> decompressData(const uint8_t* data, size_t size) {
    const uint8_t* ptr = data;

    // 1️⃣ Read original size
    uint32_t originalSize = readUint32(ptr);

    // 2️⃣ Read frequency table
    FrequencyTable freq{};
    freq.fill(0);

    for (int i = 0; i < 256; ++i) {
        freq[i] = readUint32(ptr);
    }

    // 3️⃣ Rebuild Huffman tree
    HuffmanNode* root = buildHuffmanTree(freq);

    // Edge case: empty file
    if (!root) {
        return {};
    }

    std::vector<uint8_t> output;
    output.reserve(originalSize);

    // 4️⃣ Decode bitstream
    HuffmanNode* current = root;

    const uint8_t* end = data + size;

    while (ptr < end && output.size() < originalSize) {
        uint8_t byte = *ptr++;

        for (int i = 7; i >= 0 && output.size() < originalSize; --i) {
            bool bit = (byte >> i) & 1;
            current = bit ? current->right : current->left;

            if (current->isLeaf()) {
                output.push_back(current->byte);
                current = root;
            }
        }
    }

    // 5️⃣ Cleanup
    freeTree(root);

    return output;
}
