#ifndef COMPRESOR_COMPRESSOR_HPP
#define COMPRESOR_COMPRESSOR_HPP
#include "algorithms.hpp"
#include <string>

namespace compresor {
struct OperationResult {
    std::uint64_t inputSize = 0;
    std::uint64_t outputSize = 0;
    int algorithmId = 0;
    std::string algorithmName;
};
OperationResult compressFile(const std::string &inputPath, const std::string &outputPath,
                             int algorithmId);
OperationResult decompressFile(const std::string &inputPath, const std::string &outputPath);
std::string algorithmName(int id);
}
#endif
