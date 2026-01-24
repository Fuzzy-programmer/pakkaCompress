#include <vector>
#include <cstdint>
#include <cstring>
#include <string>
#include <emscripten/emscripten.h>

#include "compressor.h"
#include "decompressor.h"

// -----------------------------
// Huff header constants
// -----------------------------
static const uint8_t HUFF_MAGIC[4] = { 'H', 'U', 'F', 'F' };
static const uint8_t HUFF_VERSION = 1;

// -----------------------------
// Global buffers (shared with JS)
// -----------------------------
static std::vector<uint8_t> outputBuffer;
static std::string originalExtension;

extern "C" {

// --------------------------------------------------
// Compress raw data + store extension in header
// --------------------------------------------------
EMSCRIPTEN_KEEPALIVE
void compress_with_header(uint8_t* input, int size, const char* extension) {
    outputBuffer.clear();
    originalExtension.clear();

    if (!input || size <= 0 || !extension) {
        return;
    }

    // ---- Header: MAGIC ----
    outputBuffer.insert(
        outputBuffer.end(),
        HUFF_MAGIC,
        HUFF_MAGIC + 4
    );

    // ---- Header: VERSION ----
    outputBuffer.push_back(HUFF_VERSION);

    // ---- Header: EXTENSION LENGTH ----
    uint8_t extLen = static_cast<uint8_t>(strlen(extension));
    outputBuffer.push_back(extLen);

    // ---- Header: EXTENSION BYTES ----
    for (uint8_t i = 0; i < extLen; i++) {
        outputBuffer.push_back(static_cast<uint8_t>(extension[i]));
    }

    // ---- Huffman-compressed payload ----
    std::vector<uint8_t> compressed =
        compressData(input, static_cast<size_t>(size));

    outputBuffer.insert(
        outputBuffer.end(),
        compressed.begin(),
        compressed.end()
    );
}

// --------------------------------------------------
// Decompress data + extract extension if present
// --------------------------------------------------
EMSCRIPTEN_KEEPALIVE
void decompress_with_header(uint8_t* input, int size) {
    outputBuffer.clear();
    originalExtension.clear();

    if (!input || size <= 0) {
        return;
    }

    size_t offset = 0;

    // ---- Backward compatibility check ----
    bool hasHeader =
        size > 6 &&
        std::memcmp(input, HUFF_MAGIC, 4) == 0;

    if (!hasHeader) {
        // Old .huff (no header)
        outputBuffer =
            decompressData(input, static_cast<size_t>(size));
        return;
    }

    // ---- Parse header ----
    offset += 4; // MAGIC
    uint8_t version = input[offset++];
    (void)version; // reserved for future use

    uint8_t extLen = input[offset++];

    if (offset + extLen > static_cast<size_t>(size)) {
        // Corrupt header
        return;
    }

    originalExtension.assign(
        reinterpret_cast<char*>(input + offset),
        extLen
    );

    offset += extLen;

    // ---- Decompress payload ----
    outputBuffer =
        decompressData(
            input + offset,
            static_cast<size_t>(size - offset)
        );
}

// --------------------------------------------------
// Output helpers
// --------------------------------------------------
EMSCRIPTEN_KEEPALIVE
uint8_t* getOutputPtr() {
    return outputBuffer.empty() ? nullptr : outputBuffer.data();
}

EMSCRIPTEN_KEEPALIVE
int getOutputSize() {
    return static_cast<int>(outputBuffer.size());
}

EMSCRIPTEN_KEEPALIVE
const char* getOriginalExtension() {
    return originalExtension.empty()
        ? ""
        : originalExtension.c_str();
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
//   -s EXPORT_NAME=HuffmanModule \
//   -s EXPORTED_FUNCTIONS='[
//     "_compress_with_header",
//     "_decompress_with_header",
//     "_getOutputPtr",
//     "_getOutputSize",
//     "_getOriginalExtension",
//     "_malloc",
//     "_free"
//   ]' \
//   -s EXPORTED_RUNTIME_METHODS='[
//     "HEAPU8",
//     "UTF8ToString",
//     "stringToUTF8"
//   ]' \
//   -s ALLOW_MEMORY_GROWTH=1 \
//   -s WASM_BIGINT=1 \
//   -o public/wasm/huffman.js

