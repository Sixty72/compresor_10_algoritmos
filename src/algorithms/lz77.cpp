#include "algorithms.hpp"
#include "lz_helpers.hpp"

namespace compresor {
Bytes encodeLZ77(const Bytes &input) {
    Bytes out;
     
    lzdetail::PositionMap positions;
    std::size_t p = 0;
     
    constexpr std::size_t WINDOW = 4095;
    constexpr std::size_t MAX_LENGTH = 255;
    while (p < input.size()) {
         
        auto match = lzdetail::longestMatch(input, p, positions, WINDOW, MAX_LENGTH);
        const std::size_t offset = match.first, length = match.second;
         
        if (length >= 3) {
            out.push_back(1);  
            appendU16(out, static_cast<std::uint16_t>(offset));
            appendU16(out, static_cast<std::uint16_t>(length));
             
            for (std::size_t j = 0; j < length; ++j)
                lzdetail::addPosition(input, p + j, positions);
            p += length;
        } else {
             
            out.push_back(0);  
            out.push_back(input[p]);
            lzdetail::addPosition(input, p, positions);
            ++p;
        }
    }
    return out;
}

Bytes decodeLZ77(const Bytes &payload, std::uint64_t originalSize) {
    Bytes out;
    if (originalSize > static_cast<std::uint64_t>(out.max_size()))
        throw std::runtime_error("El archivo descomprimido es demasiado grande.");
    out.reserve(static_cast<std::size_t>(originalSize));
     
    std::size_t pos = 0;
    while (pos < payload.size() && out.size() < originalSize) {
        const std::uint8_t type = payload[pos++];
        if (type == 0) {
            requireBytes(payload, pos, 1, "Token literal LZ77 truncado.");
            out.push_back(payload[pos++]);
        } else if (type == 1) {
             
            const std::uint16_t offset = readU16(payload, pos);
            const std::uint16_t length = readU16(payload, pos);
            if (offset == 0 || offset > out.size() || length == 0 ||
                out.size() + length > originalSize)
                throw std::runtime_error("Referencia LZ77 inválida.");
             
            for (std::uint16_t i = 0; i < length; ++i)
                out.push_back(out[out.size() - offset]);  
        } else
            throw std::runtime_error("Tipo de token LZ77 desconocido.");
    }
    if (out.size() != originalSize)
        throw std::runtime_error("El tamaño recuperado por LZ77 no coincide.");
    return out;
}
}  
