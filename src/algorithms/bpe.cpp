#include "algorithms.hpp"
#include <map>
#include <algorithm>

namespace compresor {
namespace {
struct MergeRule {
    std::uint16_t created, left, right;
};
std::uint32_t pairKey(std::uint16_t left, std::uint16_t right) {
    return (static_cast<std::uint32_t>(left) << 16) | right;
}
}  

Bytes encodeBPE(const Bytes &input) {
     
    std::vector<std::uint16_t> sequence;
    sequence.reserve(input.size());
    for (std::uint8_t b : input)
        sequence.push_back(b);
    std::vector<MergeRule> rules;

     
     
     
    while (sequence.size() >= 2 && rules.size() < (65536U - 256U)) {
         
        std::map<std::uint32_t, std::uint32_t> counts;
        for (std::size_t i = 0; i + 1 < sequence.size();) {
            ++counts[pairKey(sequence[i], sequence[i + 1])];
            i += 2;  
        }
        if (counts.empty())
            break;
         
        auto best = counts.begin();
        for (auto it = counts.begin(); it != counts.end(); ++it) {
            if (it->second > best->second)
                best = it;
        }
        if (best->second < 4)
            break;
         
        const std::uint16_t left = static_cast<std::uint16_t>(best->first >> 16);
        const std::uint16_t right = static_cast<std::uint16_t>(best->first & 0xFFFF);
        const std::uint16_t created = static_cast<std::uint16_t>(256 + rules.size());
        rules.push_back({created, left, right});

         
        std::vector<std::uint16_t> replaced;
        replaced.reserve(sequence.size() - best->second);
        for (std::size_t i = 0; i < sequence.size();) {
            if (i + 1 < sequence.size() && sequence[i] == left && sequence[i + 1] == right) {
                replaced.push_back(created);
                i += 2;
            } else
                replaced.push_back(sequence[i++]);
        }
        sequence.swap(replaced);
    }

     
    Bytes out;
    appendU32(out, static_cast<std::uint32_t>(rules.size()));
    for (const auto &rule : rules) {
        appendU16(out, rule.created);
        appendU16(out, rule.left);
        appendU16(out, rule.right);
    }
    appendU64(out, static_cast<std::uint64_t>(sequence.size()));
    for (std::uint16_t symbol : sequence)
        appendU16(out, symbol);
    return out;
}

Bytes decodeBPE(const Bytes &payload, std::uint64_t originalSize) {
     
    std::size_t pos = 0;
    const std::uint32_t ruleCount = readU32(payload, pos);
    if (ruleCount > 65280U)
        throw std::runtime_error("Cantidad de reglas BPE inválida.");
    std::vector<MergeRule> rules;
    rules.reserve(ruleCount);
    for (std::uint32_t i = 0; i < ruleCount; ++i) {
        const std::uint16_t created = readU16(payload, pos);
        const std::uint16_t left = readU16(payload, pos);
        const std::uint16_t right = readU16(payload, pos);
        if (created != static_cast<std::uint16_t>(256U + i))
            throw std::runtime_error("Orden de reglas BPE inválido.");
        rules.push_back({created, left, right});
    }
     
    const std::uint64_t sequenceSize = readU64(payload, pos);
    if (sequenceSize > (payload.size() - pos) / 2 || pos + sequenceSize * 2 != payload.size())
        throw std::runtime_error("Secuencia BPE truncada o con datos sobrantes.");
    std::vector<std::uint16_t> sequence;
    sequence.reserve(static_cast<std::size_t>(sequenceSize));
    for (std::uint64_t i = 0; i < sequenceSize; ++i)
        sequence.push_back(readU16(payload, pos));

     
     
    for (auto it = rules.rbegin(); it != rules.rend(); ++it) {
        std::vector<std::uint16_t> expanded;
        std::size_t occurrences = 0;
        for (std::uint16_t symbol : sequence)
            if (symbol == it->created)
                ++occurrences;
        if (occurrences > originalSize || sequence.size() + occurrences > originalSize)
            throw std::runtime_error("Expansión BPE excede el tamaño original.");
        expanded.reserve(sequence.size() + occurrences);
        for (std::uint16_t symbol : sequence) {
            if (symbol == it->created) {
                expanded.push_back(it->left);
                expanded.push_back(it->right);
            } else
                expanded.push_back(symbol);
        }
        sequence.swap(expanded);
    }
    if (sequence.size() != originalSize)
        throw std::runtime_error("El tamaño recuperado por BPE no coincide.");
     
    Bytes out;
    out.reserve(sequence.size());
    for (std::uint16_t symbol : sequence) {
        if (symbol > 255)
            throw std::runtime_error("Símbolo BPE no expandido correctamente.");
        out.push_back(static_cast<std::uint8_t>(symbol));
    }
    return out;
}
}  
