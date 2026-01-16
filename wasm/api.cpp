#include <vector>
#include <cstdint>
#include <emscripten/emscripten.h>

#include "compressor.h"
#include "decompressor.h"

// Global output buffer (shared with JS)
static std::vector<uint8_t> outputBuffer;

extern "C" {

/// Compress raw data
EMSCRIPTEN_KEEPALIVE
void compress(uint8_t* input, int size) {
    if (!input || size <= 0) {
        outputBuffer.clear();
        return;
    }

    outputBuffer = compressData(input, static_cast<size_t>(size));
}

/// Decompress raw data
EMSCRIPTEN_KEEPALIVE
void decompress(uint8_t* input, int size) {
    if (!input || size <= 0) {
        outputBuffer.clear();
        return;
    }

    outputBuffer = decompressData(input, static_cast<size_t>(size));
}

/// Pointer to output buffer
EMSCRIPTEN_KEEPALIVE
uint8_t* getOutputPtr() {
    return outputBuffer.empty() ? nullptr : outputBuffer.data();
}

/// Size of output buffer
EMSCRIPTEN_KEEPALIVE
int getOutputSize() {
    return static_cast<int>(outputBuffer.size());
}

} // extern "C"


// emcc \
//   huffman.cpp \
//   bitstream.cpp \
//   compressor.cpp \
//   decompressor.cpp \
//   api.cpp \
//   -O3 \
//   -s MODULARIZE=1 \
//   -s EXPORT_NAME="createHuffmanModule" \
//   -s EXPORTED_FUNCTIONS='["_compress","_decompress","_getOutputPtr","_getOutputSize"]' \
//   -s ALLOW_MEMORY_GROWTH=1 \
//   -o huffman.js