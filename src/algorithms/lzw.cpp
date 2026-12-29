#include "algorithms.hpp"
#include <unordered_map>
#include <string>

namespace compresor {
Bytes encodeLZW(const Bytes &input) {
    Bytes out;
    if (input.empty())
        return out;

     
    std::unordered_map<std::string, std::uint32_t> dictionary;
    for (int i = 0; i < 256; ++i)
        dictionary.emplace(std::string(1, static_cast<char>(i)), static_cast<std::uint32_t>(i));
     
    std::uint32_t nextCode = 256;
    std::string current(1, static_cast<char>(input[0]));
    for (std::size_t i = 1; i < input.size(); ++i) {
        const char c = static_cast<char>(input[i]);
         
        std::string combined = current + c;
        auto found = dictionary.find(combined);
        if (found != dictionary.end()) {
             
            current = std::move(combined);
        } else {
             
            appendU32(out,
                      dictionary.at(current));  
            if (nextCode < 65536)
                dictionary.emplace(std::move(combined), nextCode++);
             
            current.assign(1, c);
        }
    }
     
    appendU32(out, dictionary.at(current));
    return out;
}

Bytes decodeLZW(const Bytes &payload, std::uint64_t originalSize) {
    if (payload.size() % 4 != 0)
        throw std::runtime_error("Payload LZW inválido: códigos incompletos.");
    Bytes out;
    if (originalSize > static_cast<std::uint64_t>(out.max_size()))
        throw std::runtime_error("El archivo descomprimido es demasiado grande.");
    out.reserve(static_cast<std::size_t>(originalSize));
    if (originalSize == 0)
        return out;
     
    std::vector<Bytes> dictionary(65536);
    for (int i = 0; i < 256; ++i)
        dictionary[static_cast<std::size_t>(i)] = Bytes{static_cast<std::uint8_t>(i)};
    std::size_t pos = 0;
     
    std::uint32_t previousCode = readU32(payload, pos);
    if (previousCode >= 256)
        throw std::runtime_error("Primer código LZW fuera del diccionario inicial.");
    Bytes previous = dictionary[previousCode];
    out.insert(out.end(), previous.begin(), previous.end());
    std::uint32_t nextCode = 256;

    while (pos < payload.size() && out.size() < originalSize) {
        const std::uint32_t code = readU32(payload, pos);
        Bytes entry;
         
        if (code < nextCode && !dictionary[code].empty()) {
            entry = dictionary[code];
        } else if (code == nextCode && nextCode < 65536) {
            entry = previous;
            entry.push_back(previous.front());
        } else {
            throw std::runtime_error("Código LZW inválido.");
        }
        if (out.size() + entry.size() > originalSize)
            throw std::runtime_error("La salida LZW excede el tamaño original.");
         
        out.insert(out.end(), entry.begin(), entry.end());
         
        if (nextCode < 65536) {
            Bytes newEntry = previous;
            newEntry.push_back(entry.front());
            dictionary[nextCode++] = std::move(newEntry);
        }
        previous = std::move(entry);
    }
    if (out.size() != originalSize)
        throw std::runtime_error("El tamaño recuperado por LZW no coincide.");
    return out;
}
}  
