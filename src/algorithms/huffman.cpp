#include "algorithms.hpp"
#include <array>
#include <queue>
#include <memory>
#include <algorithm>

namespace compresor {
namespace {
struct Node {
     
    std::uint64_t freq = 0;
    int symbol = -1;
    int minSymbol = 0;
    Node *left = nullptr;
    Node *right = nullptr;
};
struct NodeCompare {
    bool operator()(const Node *a, const Node *b) const {
         
        if (a->freq != b->freq)
            return a->freq > b->freq;
        return a->minSymbol > b->minSymbol;
    }
};
struct HuffmanTree {
    std::vector<std::unique_ptr<Node>>
        storage;  
    Node *root = nullptr;
};
using Code = std::vector<bool>;

void buildCodes(const Node *node, Code &current, std::array<Code, 256> &codes) {
     
    if (!node)
        return;
    if (node->symbol >= 0) {
        codes[static_cast<std::size_t>(node->symbol)] = current;
        return;
    }
     
    current.push_back(false);
    buildCodes(node->left, current, codes);
    current.pop_back();
    current.push_back(true);
    buildCodes(node->right, current, codes);
    current.pop_back();
}

std::array<std::uint64_t, 256> readFrequencies(const Bytes &payload, std::size_t &pos) {
    std::array<std::uint64_t, 256> freq{};
    for (auto &f : freq)
        f = readU64(payload, pos);
    return freq;
}
HuffmanTree makeHuffmanTree(const std::array<std::uint64_t, 256> &freq) {
     
    HuffmanTree tree;
    std::priority_queue<Node *, std::vector<Node *>, NodeCompare> pq;
    for (int s = 0; s < 256; ++s) {
        if (freq[static_cast<std::size_t>(s)] == 0)
            continue;
        auto n = std::make_unique<Node>();
        n->freq = freq[static_cast<std::size_t>(s)];
        n->symbol = s;
        n->minSymbol = s;
        pq.push(n.get());
        tree.storage.push_back(std::move(n));
    }
    if (pq.empty())
        return tree;
     
    while (pq.size() > 1) {
        Node *a = pq.top();
        pq.pop();
        Node *b = pq.top();
        pq.pop();
        auto parent = std::make_unique<Node>();
        parent->freq = a->freq + b->freq;
        parent->symbol = -1;
        parent->minSymbol = std::min(a->minSymbol, b->minSymbol);
        parent->left = a;
        parent->right = b;
        pq.push(parent.get());
        tree.storage.push_back(std::move(parent));
    }
    tree.root = pq.top();
    return tree;
}
}  

Bytes encodeHuffman(const Bytes &input) {
     
    std::array<std::uint64_t, 256> freq{};
    for (std::uint8_t b : input)
        ++freq[b];
    Bytes out;
    for (std::uint64_t f : freq)
        appendU64(out, f);  
    if (input.empty())
        return out;

     
    HuffmanTree tree = makeHuffmanTree(freq);
    std::array<Code, 256> codes;
    Code current;
    buildCodes(tree.root, current, codes);
     
    if (tree.root->symbol >= 0)
        codes[static_cast<std::size_t>(tree.root->symbol)] = Code{false};

     
    BitWriter writer;
    for (std::uint8_t b : input)
        for (bool bit : codes[b])
            writer.writeBit(bit);
    Bytes bits = writer.finish();
    out.insert(out.end(), bits.begin(), bits.end());
    return out;
}

Bytes decodeHuffman(const Bytes &payload, std::uint64_t originalSize) {
     
    std::size_t pos = 0;
    auto freq = readFrequencies(payload, pos);
    if (originalSize == 0)
        return {};
     
    HuffmanTree tree = makeHuffmanTree(freq);
    if (!tree.root)
        throw std::runtime_error("Tabla Huffman vacía para un archivo no vacío.");
    Bytes out;
    if (originalSize > static_cast<std::uint64_t>(out.max_size()))
        throw std::runtime_error("El archivo descomprimido es demasiado grande.");
    out.reserve(static_cast<std::size_t>(originalSize));
    if (tree.root->symbol >= 0) {
        out.assign(static_cast<std::size_t>(originalSize),
                   static_cast<std::uint8_t>(tree.root->symbol));
        return out;
    }
     
    BitReader reader(payload, pos);
    while (out.size() < originalSize) {
        const Node *node = tree.root;
        while (node->symbol < 0)
            node = reader.readBit() ? node->right : node->left;
        out.push_back(static_cast<std::uint8_t>(node->symbol));
    }
    return out;
}
}  
