#include "algorithms.hpp"
#include <unordered_map>
#include <string>

namespace compresor {
Bytes encodeLZ78(const Bytes &input) {
    Bytes out;
     
    std::unordered_map<std::string, std::uint32_t> dictionary;
    dictionary.emplace("", 0);
    std::uint32_t nextCode = 1;
    std::string current;
    for (std::uint8_t byte : input) {
        const char c = static_cast<char>(byte);
     
        std::string candidate = current + c;
        auto found = dictionary.find(candidate);
         
        if (found != dictionary.end()) {
            current = std::move(candidate);
        } else {
             
            appendU32(out, dictionary.at(current));  
            appendU16(out, byte);                    
             
            if (nextCode != UINT32_MAX)
                dictionary.emplace(candidate, nextCode++);
            current.clear();
        }
    }
     
    if (!current.empty()) {
        appendU32(out, dictionary.at(current));
        appendU16(out, 256);  
    }
    return out;
}

Bytes decodeLZ78(const Bytes &payload, std::uint64_t originalSize) {
    if (payload.size() % 6 != 0)
        throw std::runtime_error("Payload LZ78 inválido: registro incompleto.");
    Bytes out;
    if (originalSize > static_cast<std::uint64_t>(out.max_size()))
        throw std::runtime_error("El archivo descomprimido es demasiado grande.");
    out.reserve(static_cast<std::size_t>(originalSize));
     
    std::vector<Bytes> dictionary(1);  
    std::size_t pos = 0;
    while (pos < payload.size()) {
         
        const std::uint32_t prefix = readU32(payload, pos);
        const std::uint16_t symbol = readU16(payload, pos);
        if (symbol > 256)
            throw std::runtime_error("Símbolo LZ78 fuera de rango.");
        if (prefix >= dictionary.size())
            throw std::runtime_error("Índice de diccionario LZ78 inválido.");
         
        Bytes phrase = dictionary[prefix];
        if (symbol != 256)
            phrase.push_back(static_cast<std::uint8_t>(symbol));
        if (out.size() + phrase.size() > originalSize)
            throw std::runtime_error("La salida LZ78 excede el tamaño original.");
         
        out.insert(out.end(), phrase.begin(), phrase.end());
        if (symbol != 256)
            dictionary.push_back(std::move(phrase));
    }
    if (out.size() != originalSize)
        throw std::runtime_error("El tamaño recuperado por LZ78 no coincide.");
    return out;
}
}  
