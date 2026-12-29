#include "compressor.hpp"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <filesystem>

namespace {
using namespace compresor;

std::string askLine(const std::string &prompt) {
    std::cout << prompt;
    std::string value;
    std::getline(std::cin, value);
    return value;
}

int askNumber(const std::string &prompt, int minimum, int maximum) {
    while (true) {
        const std::string line = askLine(prompt);
        try {
            std::size_t used = 0;
            const int value = std::stoi(line, &used);
            if (used == line.size() && value >= minimum && value <= maximum)
                return value;
        } catch (...) {
        }
        std::cout << "Opción no válida. Ingrese un número entre " << minimum << " y " << maximum
                  << ".\n";
    }
}

void showAlgorithms() {
    std::size_t count = 0;
    const AlgorithmInfo *algorithms = getAlgorithms(count);
    std::cout << "\nALGORITMOS DISPONIBLES\n";
    std::cout << "---------------------------------------------------------------\n";
    for (std::size_t i = 0; i < count; ++i) {
        std::cout << std::setw(2) << algorithms[i].id << ". " << algorithms[i].name << "\n    "
                  << algorithms[i].description << "\n";
    }
    std::cout << "---------------------------------------------------------------\n";
}

std::string defaultCompressedName(const std::string &input) {
    return input + ".tcmp";
}
std::string defaultDecompressedName(const std::string &input) {
    constexpr const char *suffix = ".tcmp";
    if (input.size() >= 5 && input.compare(input.size() - 5, 5, suffix) == 0)
        return input.substr(0, input.size() - 5);
    return input + ".descomprimido";
}

void printCompressionResult(const OperationResult &result) {
    std::cout << "\nCompresión finalizada correctamente.\n"
              << "Algoritmo:       " << result.algorithmName << "\n"
              << "Tamaño original: " << result.inputSize << " bytes\n"
              << "Archivo .tcmp:   " << result.outputSize << " bytes\n";
    if (result.inputSize != 0) {
        const double percent =
            100.0 * static_cast<double>(result.outputSize) / static_cast<double>(result.inputSize);
        std::cout << std::fixed << std::setprecision(2)
                  << "Tamaño final respecto al original: " << percent << "%\n";
        if (result.outputSize < result.inputSize)
            std::cout << "Reducción conseguida: " << (100.0 - percent) << "%\n";
        else
            std::cout << "Aviso: este algoritmo produjo un archivo mayor para estos datos.\n";
    } else
        std::cout << "El archivo original estaba vacío.\n";
}

void runCompressInteractive() {
    showAlgorithms();
    const int algorithm = askNumber("Seleccione el algoritmo (1-10): ", 1, 10);
    const std::string input = askLine("Ruta del archivo que desea comprimir: ");
    if (input.empty()) {
        std::cout << "No se indicó un archivo.\n";
        return;
    }
    std::string output = askLine("Ruta de salida (Enter para usar [archivo].tcmp): ");
    if (output.empty())
        output = defaultCompressedName(input);
    printCompressionResult(compressFile(input, output, algorithm));
    std::cout << "Guardado en: " << output << "\n";
}

void runDecompressInteractive() {
    const std::string input = askLine("Ruta del archivo .tcmp: ");
    if (input.empty()) {
        std::cout << "No se indicó un archivo.\n";
        return;
    }
    std::string output = askLine("Ruta de salida (Enter para usar el nombre original): ");
    if (output.empty())
        output = defaultDecompressedName(input);
    const OperationResult result = decompressFile(input, output);
    std::cout << "\nDescompresión finalizada correctamente.\n"
              << "Algoritmo detectado: " << result.algorithmName << "\n"
              << "Tamaño comprimido:  " << result.inputSize << " bytes\n"
              << "Tamaño restaurado:  " << result.outputSize << " bytes\n"
              << "Archivo restaurado: " << output << "\n";
}

void printUsage(const char *program) {
    std::cout << "Uso desde terminal:\n"
              << "  " << program << "                         (abre el menú interactivo)\n"
              << "  " << program << " list                  (muestra los 10 algoritmos)\n"
              << "  " << program << " compress ID ENTRADA SALIDA\n"
              << "  " << program << " decompress ENTRADA.tcmp SALIDA\n\n"
              << "Ejemplo:\n"
              << "  " << program << " compress 2 documento.pdf documento.huf.tcmp\n"
              << "  " << program << " decompress documento.huf.tcmp documento_recuperado.pdf\n";
}

}  

int main(int argc, char *argv[]) {
    using namespace compresor;
    try {
        if (argc == 1) {
            while (true) {
                std::cout << "\n============================================\n"
                          << "       COMPRESOR DE ARCHIVOS - 10 MÉTODOS\n"
                          << "============================================\n"
                          << "1. Comprimir un archivo\n"
                          << "2. Descomprimir un archivo .tcmp\n"
                          << "3. Ver los 10 algoritmos\n"
                          << "0. Salir\n";
                const int option = askNumber("Seleccione una opción: ", 0, 3);
                if (option == 0) {
                    std::cout << "Hasta luego.\n";
                    break;
                }
                if (option == 1)
                    runCompressInteractive();
                else if (option == 2)
                    runDecompressInteractive();
                else
                    showAlgorithms();
            }
            return 0;
        }

        const std::string command = argv[1];
        if (command == "list" && argc == 2) {
            showAlgorithms();
            return 0;
        }
        if (command == "compress" && argc == 5) {
            const int algorithm = std::stoi(argv[2]);
            if (algorithm < 1 || algorithm > 10)
                throw std::runtime_error("ID de algoritmo fuera del rango 1-10.");
            const OperationResult result = compressFile(argv[3], argv[4], algorithm);
            printCompressionResult(result);
            std::cout << "Guardado en: " << argv[4] << "\n";
            return 0;
        }
        if (command == "decompress" && argc == 4) {
            const OperationResult result = decompressFile(argv[2], argv[3]);
            std::cout << "Descompresión correcta. Algoritmo: " << result.algorithmName
                      << ". Bytes restaurados: " << result.outputSize << ".\n";
            return 0;
        }
        printUsage(argv[0]);
        return 1;
    } catch (const std::exception &error) {
        std::cerr << "\nERROR: " << error.what() << "\n";
        return 2;
    }
}
