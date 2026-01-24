#include "huffman.h"
#include <cstring>   // for memset
#include <queue> // for priority_queue
#include <stack> // for stack
using namespace std;

FrequencyTable buildFrequencyTable(const uint8_t* data, size_t size) {
    FrequencyTable freq{};

    // initialize all frequencies to 0
    freq.fill(0);

    // count each byte
    for (size_t i = 0; i < size; ++i) {
        freq[data[i]]++;
    }

    return freq;
}

struct MinHeapCompare {
    bool operator()(HuffmanNode* a, HuffmanNode* b) const {
        return a->freq > b->freq;
    }
};

HuffmanNode* buildHuffmanTree(const FrequencyTable& freq) {
    priority_queue<
        HuffmanNode*,
        vector<HuffmanNode*>,
        MinHeapCompare
    > minHeap;

    // 1️⃣ Create leaf nodes for each byte with freq > 0
    for (int i = 0; i < 256; ++i) {
        if (freq[i] > 0) {
            minHeap.push(new HuffmanNode(static_cast<uint8_t>(i), freq[i]));
        }
    }

    // Edge case: empty input
    if (minHeap.empty()) {
        return nullptr;
    }

    // 2️⃣ Merge nodes until one remains
    while (minHeap.size() > 1) {
        HuffmanNode* left = minHeap.top();
        minHeap.pop();

        HuffmanNode* right = minHeap.top();
        minHeap.pop();

        HuffmanNode* parent = new HuffmanNode(left, right);
        minHeap.push(parent);
    }

    // 3️⃣ Remaining node is root
    return minHeap.top();
}

void generateCodes(HuffmanNode* root, CodeTable& table) {
    // initialize code table
    for (auto& code : table) {
        code.bits = 0;
        code.length = 0;
    }

    // edge case: empty tree
    if (!root) return;

    // stack stores: node, current bits, current length
    stack<pair<HuffmanNode*, HuffmanCode>> st;

    // start from root with empty code
    st.push({root, {0, 0}});

    while (!st.empty()) {
        auto [node, code] = st.top();
        st.pop();

        // if leaf, store the code
        if (node->isLeaf()) {
            table[node->byte] = code;
            continue;
        }

        // push right child (bit = 1)
        if (node->right) {
            HuffmanCode rightCode;
            rightCode.bits   = (code.bits << 1) | 1;
            rightCode.length = code.length + 1;
            st.push({node->right, rightCode});
        }

        // push left child (bit = 0)
        if (node->left) {
            HuffmanCode leftCode;
            leftCode.bits   = (code.bits << 1);
            leftCode.length = code.length + 1;
            st.push({node->left, leftCode});
        }
    }
}

void freeTree(HuffmanNode* root) {
    if (!root) return;

    freeTree(root->left);
    freeTree(root->right);

    delete root;
}
