#include "compressor.h"
#include "huffman.h"
#include "bitstream.h"

#include <cstring>   // for memcpy

static void writeUint32(std::vector<uint8_t>& out, uint32_t value) {
    out.push_back((value >> 24) & 0xFF);
    out.push_back((value >> 16) & 0xFF);
    out.push_back((value >> 8) & 0xFF);
    out.push_back(value & 0xFF);
}

std::vector<uint8_t> compressData(const uint8_t* data, size_t size) {
    std::vector<uint8_t> output;

    // 1️⃣ Build frequency table
    FrequencyTable freq = buildFrequencyTable(data, size);

    // 2️⃣ Build Huffman tree
    HuffmanNode* root = buildHuffmanTree(freq);

    // 3️⃣ Generate Huffman codes
    CodeTable codes;
    generateCodes(root, codes);

    // 4️⃣ Write header
    // original size
    writeUint32(output, static_cast<uint32_t>(size));

    // frequency table
    for (int i = 0; i < 256; ++i) {
        writeUint32(output, freq[i]);
    }

    // 5️⃣ Write compressed bitstream
    BitWriter writer;

    for (size_t i = 0; i < size; ++i) {
        HuffmanCode code = codes[data[i]];

        // edge case: single-symbol file
        if (code.length == 0) {
            writer.writeBit(0);
        } else {
            writer.writeBits(code.bits, code.length);
        }
    }

    writer.flush();

    const auto& bitBuffer = writer.getBuffer();
    output.insert(output.end(), bitBuffer.begin(), bitBuffer.end());

    // 6️⃣ Cleanup
    freeTree(root);

    return output;
}
