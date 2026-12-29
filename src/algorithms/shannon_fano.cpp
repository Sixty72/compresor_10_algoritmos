#include "algorithms.hpp"
#include <array>
#include <algorithm>

namespace compresor {
namespace {
using Code = std::vector<bool>;
struct SymbolFreq {
    int symbol;
    std::uint64_t freq;
};

void assignShannonCodes(const std::vector<SymbolFreq> &symbols, std::size_t begin, std::size_t end,
                        Code &path, std::array<Code, 256> &codes) {
     
    if (end - begin == 1) {
        codes[static_cast<std::size_t>(symbols[begin].symbol)] = path;
        return;
    }
     
    std::uint64_t total = 0;
    for (std::size_t i = begin; i < end; ++i)
        total += symbols[i].freq;
    std::uint64_t leftSum = 0;
    std::size_t split = begin + 1;
    std::uint64_t bestDiff = UINT64_MAX;
    for (std::size_t i = begin + 1; i < end; ++i) {
        leftSum += symbols[i - 1].freq;
        const std::uint64_t rightSum = total - leftSum;
        const std::uint64_t diff = leftSum > rightSum ? leftSum - rightSum : rightSum - leftSum;
        if (diff < bestDiff) {
            bestDiff = diff;
            split = i;
        }
    }
     
    path.push_back(false);
    assignShannonCodes(symbols, begin, split, path, codes);
    path.back() = true;
    assignShannonCodes(symbols, split, end, path, codes);
    path.pop_back();
}

struct TrieNode {
    int symbol = -1;
    int child[2] = {-1, -1};
};
}  

Bytes encodeShannonFano(const Bytes &input) {
     
    std::array<std::uint64_t, 256> freq{};
    for (std::uint8_t b : input)
        ++freq[b];
    Bytes out;
    for (std::uint64_t f : freq)
        appendU64(out, f);
    if (input.empty())
        return out;

     
    std::vector<SymbolFreq> symbols;
    for (int s = 0; s < 256; ++s)
        if (freq[static_cast<std::size_t>(s)] != 0)
            symbols.push_back({s, freq[static_cast<std::size_t>(s)]});
    std::sort(symbols.begin(), symbols.end(), [](const auto &a, const auto &b) {
        if (a.freq != b.freq)
            return a.freq > b.freq;
        return a.symbol < b.symbol;
    });
    std::array<Code, 256> codes;
    Code path;
     
    assignShannonCodes(symbols, 0, symbols.size(), path, codes);
    if (symbols.size() == 1)
        codes[static_cast<std::size_t>(symbols[0].symbol)] = Code{false};

     
    BitWriter writer;
    for (std::uint8_t b : input)
        for (bool bit : codes[b])
            writer.writeBit(bit);
    Bytes bits = writer.finish();
    out.insert(out.end(), bits.begin(), bits.end());
    return out;
}

Bytes decodeShannonFano(const Bytes &payload, std::uint64_t originalSize) {
     
    std::size_t pos = 0;
    std::array<std::uint64_t, 256> freq{};
    for (auto &f : freq)
        f = readU64(payload, pos);
    if (originalSize == 0)
        return {};
    std::vector<SymbolFreq> symbols;
    for (int s = 0; s < 256; ++s)
        if (freq[static_cast<std::size_t>(s)] != 0)
            symbols.push_back({s, freq[static_cast<std::size_t>(s)]});
    if (symbols.empty())
        throw std::runtime_error("Tabla Shannon-Fano vacía para un archivo no vacío.");
    std::sort(symbols.begin(), symbols.end(), [](const auto &a, const auto &b) {
        if (a.freq != b.freq)
            return a.freq > b.freq;
        return a.symbol < b.symbol;
    });
    std::array<Code, 256> codes;
    Code path;
    assignShannonCodes(symbols, 0, symbols.size(), path, codes);
    if (symbols.size() == 1) {
        return Bytes(static_cast<std::size_t>(originalSize),
                     static_cast<std::uint8_t>(symbols[0].symbol));
    }

     
    std::vector<TrieNode> trie(1);
    for (const auto &item : symbols) {
        int node = 0;
        for (bool bit : codes[static_cast<std::size_t>(item.symbol)]) {
            const int branch = bit ? 1 : 0;
            if (trie[static_cast<std::size_t>(node)].child[branch] < 0) {
                trie[static_cast<std::size_t>(node)].child[branch] = static_cast<int>(trie.size());
                trie.emplace_back();
            }
            node = trie[static_cast<std::size_t>(node)].child[branch];
        }
        trie[static_cast<std::size_t>(node)].symbol = item.symbol;
    }

    Bytes out;
    if (originalSize > static_cast<std::uint64_t>(out.max_size()))
        throw std::runtime_error("El archivo descomprimido es demasiado grande.");
    out.reserve(static_cast<std::size_t>(originalSize));
     
    BitReader reader(payload, pos);
    while (out.size() < originalSize) {
        int node = 0;
        while (trie[static_cast<std::size_t>(node)].symbol < 0) {
            int branch = reader.readBit() ? 1 : 0;
            node = trie[static_cast<std::size_t>(node)].child[branch];
            if (node < 0)
                throw std::runtime_error("Código Shannon-Fano inválido.");
        }
        out.push_back(static_cast<std::uint8_t>(trie[static_cast<std::size_t>(node)].symbol));
    }
    return out;
}
}  
