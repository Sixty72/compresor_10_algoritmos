#include "algorithms.hpp"

namespace compresor {

 
 
Bytes encodeRLE(const Bytes &input) {
     
    Bytes out;
    for (std::size_t i = 0; i < input.size();) {
         
        std::size_t run = 1;
        while (i + run < input.size() && input[i + run] == input[i] && run < 255)
            ++run;
         
        out.push_back(static_cast<std::uint8_t>(run));
        out.push_back(input[i]);
         
        i += run;
    }
    return out;
}

Bytes decodeRLE(const Bytes &payload, std::uint64_t originalSize) {
    Bytes out;
     
    if (originalSize > static_cast<std::uint64_t>(out.max_size()))
        throw std::runtime_error("El archivo descomprimido es demasiado grande.");
    out.reserve(static_cast<std::size_t>(originalSize));
     
    if (payload.size() % 2 != 0)
        throw std::runtime_error("Payload RLE inválido: falta un byte del último par.");
    for (std::size_t i = 0; i < payload.size(); i += 2) {
         
        const std::uint8_t count = payload[i];
        if (count == 0)
            throw std::runtime_error("Payload RLE inválido: repetición cero.");
        if (out.size() + count > originalSize)
            throw std::runtime_error("Payload RLE excede el tamaño original.");
         
        out.insert(out.end(), count, payload[i + 1]);
    }
    if (out.size() != originalSize)
        throw std::runtime_error("El tamaño recuperado por RLE no coincide.");
    return out;
}
}  
