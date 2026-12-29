#ifndef COMPRESOR_ALGORITHMS_HPP
#define COMPRESOR_ALGORITHMS_HPP

#include "bytes.hpp"
#include <cstdint>
#include <string>

namespace compresor {

struct AlgorithmInfo {
    int id;
    const char *name;
    const char *description;
};

const AlgorithmInfo *getAlgorithms(std::size_t &count);
Bytes encodeWithAlgorithm(int id, const Bytes &input);
Bytes decodeWithAlgorithm(int id, const Bytes &payload, std::uint64_t originalSize);

 
 
Bytes encodeRLE(const Bytes &input);
Bytes decodeRLE(const Bytes &payload, std::uint64_t originalSize);
Bytes encodeHuffman(const Bytes &input);
Bytes decodeHuffman(const Bytes &payload, std::uint64_t originalSize);
Bytes encodeShannonFano(const Bytes &input);
Bytes decodeShannonFano(const Bytes &payload, std::uint64_t originalSize);
Bytes encodeLZW(const Bytes &input);
Bytes decodeLZW(const Bytes &payload, std::uint64_t originalSize);
Bytes encodeLZ77(const Bytes &input);
Bytes decodeLZ77(const Bytes &payload, std::uint64_t originalSize);
Bytes encodeLZ78(const Bytes &input);
Bytes decodeLZ78(const Bytes &payload, std::uint64_t originalSize);
Bytes encodeLZSS(const Bytes &input);
Bytes decodeLZSS(const Bytes &payload, std::uint64_t originalSize);
Bytes encodeArithmetic(const Bytes &input);
Bytes decodeArithmetic(const Bytes &payload, std::uint64_t originalSize);
Bytes encodeBWT(const Bytes &input);
Bytes decodeBWT(const Bytes &payload, std::uint64_t originalSize);
Bytes encodeBPE(const Bytes &input);
Bytes decodeBPE(const Bytes &payload, std::uint64_t originalSize);

}  
#endif
