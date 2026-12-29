#include "algorithms.hpp"
#include <array>

namespace compresor {
namespace {
const std::array<AlgorithmInfo, 10> ALGORITHMS{
    {{1, "RLE", "Codificación por longitud de secuencias repetidas."},
     {2, "Huffman", "Códigos de longitud variable según la frecuencia de cada byte."},
     {3, "Shannon-Fano", "Códigos de prefijo construidos dividiendo frecuencias."},
     {4, "LZW", "Diccionario de secuencias que se construye durante la lectura."},
     {5, "LZ77", "Referencias a coincidencias anteriores dentro de una ventana."},
     {6, "LZ78", "Diccionario de frases y pares (índice, símbolo)."},
     {7, "LZSS", "Variante de LZ77 con grupos de bits para literales y referencias."},
     {8, "Aritmética", "Codificación por intervalos usando un modelo de frecuencias."},
     {9, "BWT + MTF + RLE", "Transformada de Burrows-Wheeler, Move-to-Front y RLE."},
     {10, "BPE", "Byte Pair Encoding: reemplaza pares frecuentes por símbolos nuevos."}}};
}

const AlgorithmInfo *getAlgorithms(std::size_t &count) {
    count = ALGORITHMS.size();
    return ALGORITHMS.data();
}

Bytes encodeWithAlgorithm(int id, const Bytes &input) {
     
    switch (id) {
    case 1:
        return encodeRLE(input);
    case 2:
        return encodeHuffman(input);
    case 3:
        return encodeShannonFano(input);
    case 4:
        return encodeLZW(input);
    case 5:
        return encodeLZ77(input);
    case 6:
        return encodeLZ78(input);
    case 7:
        return encodeLZSS(input);
    case 8:
        return encodeArithmetic(input);
    case 9:
        return encodeBWT(input);
    case 10:
        return encodeBPE(input);
    default:
        throw std::runtime_error("Algoritmo no válido.");
    }
}

Bytes decodeWithAlgorithm(int id, const Bytes &payload, std::uint64_t originalSize) {
     
    switch (id) {
    case 1:
        return decodeRLE(payload, originalSize);
    case 2:
        return decodeHuffman(payload, originalSize);
    case 3:
        return decodeShannonFano(payload, originalSize);
    case 4:
        return decodeLZW(payload, originalSize);
    case 5:
        return decodeLZ77(payload, originalSize);
    case 6:
        return decodeLZ78(payload, originalSize);
    case 7:
        return decodeLZSS(payload, originalSize);
    case 8:
        return decodeArithmetic(payload, originalSize);
    case 9:
        return decodeBWT(payload, originalSize);
    case 10:
        return decodeBPE(payload, originalSize);
    default:
        throw std::runtime_error("El archivo indica un algoritmo desconocido.");
    }
}
}  
