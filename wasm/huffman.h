#ifndef HUFFMAN_H
#define HUFFMAN_H

#include <cstdint>   // for uint8_t, uint32_t
#include <vector>
#include <array>

struct HuffmanNode {
    uint8_t byte;          // the actual byte (0–255)
    uint32_t freq;         // frequency of that byte
    HuffmanNode* left;     // left child
    HuffmanNode* right;    // right child

    // constructor for leaf node
    HuffmanNode(uint8_t b, uint32_t f)
        : byte(b), freq(f), left(nullptr), right(nullptr) {}

    // constructor for internal node
    HuffmanNode(HuffmanNode* l, HuffmanNode* r)
        : byte(0), freq(l->freq + r->freq), left(l), right(r) {}

    // helper to check leaf
    bool isLeaf() const {
        return left == nullptr && right == nullptr;
    }
};

using FrequencyTable = std::array<uint32_t, 256>;

struct HuffmanCode {
    uint32_t bits;     // actual bits (right-aligned)
    uint8_t length;   // number of valid bits
};

using CodeTable = std::array<HuffmanCode, 256>;


// build frequency table from raw data
FrequencyTable buildFrequencyTable(const uint8_t* data, size_t size);
// build Huffman tree from frequency table
HuffmanNode* buildHuffmanTree(const FrequencyTable& freq);
// generate Huffman codes from tree
void generateCodes(
    HuffmanNode* root,
    CodeTable& table
);
// free tree memory
void freeTree(HuffmanNode* root);


#endif // HUFFMAN_H
