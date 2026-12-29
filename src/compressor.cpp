#include "compressor.hpp"
#include <fstream>
#include <limits>
#include <array>

namespace compresor {
namespace {
constexpr std::array<std::uint8_t, 4> MAGIC{{'T', '1', '0', 'C'}};
constexpr std::uint8_t FORMAT_VERSION = 1;

Bytes readWholeFile(const std::string &path) {
    std::ifstream file(path, std::ios::binary);
    if (!file)
        throw std::runtime_error("No se pudo abrir el archivo de entrada: " + path);
    file.seekg(0, std::ios::end);
    const std::streamoff length = file.tellg();
    if (length < 0)
        throw std::runtime_error("No se pudo determinar el tamaño del archivo.");
    if (static_cast<unsigned long long>(length) >
        static_cast<unsigned long long>(std::numeric_limits<std::size_t>::max()))
        throw std::runtime_error("El archivo es demasiado grande para esta compilación.");
    Bytes data(static_cast<std::size_t>(length));
    file.seekg(0, std::ios::beg);
    if (!data.empty() && !file.read(reinterpret_cast<char *>(data.data()),
                                    static_cast<std::streamsize>(data.size())))
        throw std::runtime_error("Error al leer el archivo completo.");
    return data;
}

void writeWholeFile(const std::string &path, const Bytes &data) {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file)
        throw std::runtime_error("No se pudo crear el archivo de salida: " + path);
    if (!data.empty())
        file.write(reinterpret_cast<const char *>(data.data()),
                   static_cast<std::streamsize>(data.size()));
    if (!file)
        throw std::runtime_error("Error al escribir el archivo de salida.");
}

std::uint64_t checksum64(const Bytes &data) {
     
    std::uint64_t hash = 14695981039346656037ULL;
    for (std::uint8_t byte : data) {
        hash ^= byte;
        hash *= 1099511628211ULL;
    }
    return hash;
}

Bytes makeContainer(int algorithmId, const Bytes &original, const Bytes &payload) {
    Bytes container;
    container.insert(container.end(), MAGIC.begin(), MAGIC.end());
    container.push_back(FORMAT_VERSION);
    container.push_back(static_cast<std::uint8_t>(algorithmId));
    appendU64(container, static_cast<std::uint64_t>(original.size()));
    appendU64(container, checksum64(original));
    container.insert(container.end(), payload.begin(), payload.end());
    return container;
}

struct ContainerView {
    int algorithmId;
    std::uint64_t originalSize;
    std::uint64_t expectedChecksum;
    Bytes payload;
};
ContainerView parseContainer(const Bytes &container) {
    if (container.size() < 22)
        throw std::runtime_error("El archivo es demasiado corto para ser un .tcmp válido.");
    for (std::size_t i = 0; i < MAGIC.size(); ++i)
        if (container[i] != MAGIC[i])
            throw std::runtime_error(
                "Firma incorrecta: el archivo no parece ser de este compresor.");
    std::size_t pos = 4;
    if (container[pos++] != FORMAT_VERSION)
        throw std::runtime_error("Versión de formato .tcmp no compatible.");
    const int algorithmId = container[pos++];
    std::size_t algorithmCount = 0;
    getAlgorithms(algorithmCount);
    if (algorithmId < 1 || algorithmId > static_cast<int>(algorithmCount))
        throw std::runtime_error("Identificador de algoritmo no válido en la cabecera.");
    const std::uint64_t originalSize = readU64(container, pos);
    const std::uint64_t expectedChecksum = readU64(container, pos);
    Bytes payload(container.begin() + static_cast<std::ptrdiff_t>(pos), container.end());
    return {algorithmId, originalSize, expectedChecksum, std::move(payload)};
}
}  

std::string algorithmName(int id) {
    std::size_t count = 0;
    const AlgorithmInfo *algorithms = getAlgorithms(count);
    for (std::size_t i = 0; i < count; ++i)
        if (algorithms[i].id == id)
            return algorithms[i].name;
    return "Desconocido";
}

OperationResult compressFile(const std::string &inputPath, const std::string &outputPath,
                             int algorithmId) {
     
    const Bytes original = readWholeFile(inputPath);
     
    const Bytes payload = encodeWithAlgorithm(algorithmId, original);
     
    const Bytes container = makeContainer(algorithmId, original, payload);
     
    writeWholeFile(outputPath, container);
    return {static_cast<std::uint64_t>(original.size()),
            static_cast<std::uint64_t>(container.size()), algorithmId, algorithmName(algorithmId)};
}

OperationResult decompressFile(const std::string &inputPath, const std::string &outputPath) {
     
    const Bytes container = readWholeFile(inputPath);
    const ContainerView view = parseContainer(container);
     
    Bytes original = decodeWithAlgorithm(view.algorithmId, view.payload, view.originalSize);
     
    if (original.size() != view.originalSize)
        throw std::runtime_error("El tamaño restaurado no coincide con la cabecera.");
    if (checksum64(original) != view.expectedChecksum)
        throw std::runtime_error("Checksum incorrecto: el archivo puede estar dañado.");
     
    writeWholeFile(outputPath, original);
    return {static_cast<std::uint64_t>(container.size()),
            static_cast<std::uint64_t>(original.size()), view.algorithmId,
            algorithmName(view.algorithmId)};
}
}  
