#include "algorithms.hpp"
#include "lz_helpers.hpp"

namespace compresor {
Bytes encodeLZSS(const Bytes &input) {
    Bytes out;
     
    lzdetail::PositionMap positions;
    std::size_t p = 0;
     
    constexpr std::size_t WINDOW = 4095;
    constexpr std::size_t MAX_LENGTH = 18;
    while (p < input.size()) {
         
        const std::size_t flagPosition = out.size();
        out.push_back(0);  
        std::uint8_t flags = 0;
        for (int bit = 0; bit < 8 && p < input.size(); ++bit) {
             
            auto match = lzdetail::longestMatch(input, p, positions, WINDOW, MAX_LENGTH);
            if (match.second >= 3) {
                 
                flags |= static_cast<std::uint8_t>(1U << bit);
                 
                const std::uint16_t packed =
                    static_cast<std::uint16_t>((match.first << 4) | (match.second - 3));
                appendU16(out, packed);  
                for (std::size_t j = 0; j < match.second; ++j)
                    lzdetail::addPosition(input, p + j, positions);
                p += match.second;
            } else {
                 
                out.push_back(input[p]);
                lzdetail::addPosition(input, p, positions);
                ++p;
            }
        }
         
        out[flagPosition] = flags;
    }
    return out;
}

Bytes decodeLZSS(const Bytes &payload, std::uint64_t originalSize) {
    Bytes out;
    if (originalSize > static_cast<std::uint64_t>(out.max_size()))
        throw std::runtime_error("El archivo descomprimido es demasiado grande.");
    out.reserve(static_cast<std::size_t>(originalSize));
    std::size_t pos = 0;
    while (pos < payload.size() && out.size() < originalSize) {
         
        const std::uint8_t flags = payload[pos++];
        for (int bit = 0; bit < 8 && out.size() < originalSize; ++bit) {
            if ((flags & (1U << bit)) != 0) {
                const std::uint16_t packed = readU16(payload, pos);
                const std::size_t offset = packed >> 4;
                const std::size_t length = (packed & 0x0F) + 3;
                if (offset == 0 || offset > out.size() || out.size() + length > originalSize)
                    throw std::runtime_error("Referencia LZSS inválida.");
                 
                for (std::size_t j = 0; j < length; ++j)
                    out.push_back(out[out.size() - offset]);
            } else {
                 
                requireBytes(payload, pos, 1, "Literal LZSS truncado.");
                out.push_back(payload[pos++]);
            }
        }
    }
    if (out.size() != originalSize)
        throw std::runtime_error("El tamaño recuperado por LZSS no coincide.");
    return out;
}
}  
