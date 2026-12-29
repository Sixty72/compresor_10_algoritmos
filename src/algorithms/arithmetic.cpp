#include "algorithms.hpp"
#include <array>
#include <algorithm>

    namespace compresor {
    namespace {
    constexpr std::uint32_t TOP_VALUE = 0xFFFFFFFFU;
    constexpr std::uint32_t HALF = 0x80000000U;
    constexpr std::uint32_t FIRST_QUARTER = 0x40000000U;
    constexpr std::uint32_t THIRD_QUARTER = 0xC0000000U;

    std::array<std::uint32_t, 256> scaleFrequencies(const Bytes &input) {
         
        std::array<std::uint64_t, 256> raw{};
        for (std::uint8_t b : input)
            ++raw[b];
        std::array<std::uint32_t, 256> scaled{};
         
        constexpr std::uint64_t TARGET = 16384;
        if (input.size() <= TARGET) {
            for (std::size_t i = 0; i < 256; ++i)
                scaled[i] = static_cast<std::uint32_t>(raw[i]);
        } else {
            for (std::size_t i = 0; i < 256; ++i) {
                if (raw[i] != 0)
                    scaled[i] = std::max<std::uint32_t>(
                        1, static_cast<std::uint32_t>((raw[i] * TARGET) / input.size()));
            }
        }
        return scaled;
    }

    void writeBitPlusFollow(BitWriter &writer, bool bit, std::uint64_t &pending) {
         
        writer.writeBit(bit);
        while (pending > 0) {
            writer.writeBit(!bit);
            --pending;
        }
    }
    }  

    Bytes encodeArithmetic(const Bytes &input) {
        if (input.empty())
            return {};
         
        const auto freq = scaleFrequencies(input);
        std::array<std::uint32_t, 257> cumulative{};
        for (int i = 0; i < 256; ++i)
            cumulative[static_cast<std::size_t>(i + 1)] =
                cumulative[static_cast<std::size_t>(i)] + freq[static_cast<std::size_t>(i)];
        const std::uint32_t total = cumulative[256];
        if (total == 0 || total >= HALF)
            throw std::runtime_error("Frecuencias aritméticas fuera de rango.");

        BitWriter writer;
         
        std::uint32_t low = 0, high = TOP_VALUE;
        std::uint64_t pending = 0;
        for (std::uint8_t symbol : input) {
             
            const std::uint64_t range = static_cast<std::uint64_t>(high) - low + 1;
            high = static_cast<std::uint32_t>(
                low + (range * cumulative[static_cast<std::size_t>(symbol + 1)]) / total - 1);
            low = static_cast<std::uint32_t>(low + (range * cumulative[symbol]) / total);
             
            for (;;) {
                 
                if (high < HALF) {
                    writeBitPlusFollow(writer, false, pending);
                } else if (low >= HALF) {
                    writeBitPlusFollow(writer, true, pending);
                    low -= HALF;
                    high -= HALF;
                } else if (low >= FIRST_QUARTER && high < THIRD_QUARTER) {
                    ++pending;
                    low -= FIRST_QUARTER;
                    high -= FIRST_QUARTER;
                } else
                    break;
                low <<= 1;
                high = static_cast<std::uint32_t>((high << 1) | 1U);
            }
        }
         
        ++pending;
        writeBitPlusFollow(writer, low < FIRST_QUARTER ? false : true, pending);

         
        Bytes out;
        for (std::uint32_t f : freq)
            appendU32(out, f);  
        Bytes bits = writer.finish();
        out.insert(out.end(), bits.begin(), bits.end());
        return out;
    }

    Bytes decodeArithmetic(const Bytes &payload, std::uint64_t originalSize) {
        if (originalSize == 0)
            return {};
         
        std::size_t pos = 0;
        std::array<std::uint32_t, 257> cumulative{};
        for (int i = 0; i < 256; ++i) {
            const std::uint32_t f = readU32(payload, pos);
            if (f == 0)
                cumulative[static_cast<std::size_t>(i + 1)] =
                    cumulative[static_cast<std::size_t>(i)];
            else
                cumulative[static_cast<std::size_t>(i + 1)] =
                    cumulative[static_cast<std::size_t>(i)] + f;
        }
        const std::uint32_t total = cumulative[256];
        if (total == 0 || total >= HALF)
            throw std::runtime_error("Tabla de frecuencias aritméticas inválida.");

         
        BitReader reader(payload, pos);
        std::uint32_t code = reader.readBits(32);
        std::uint32_t low = 0, high = TOP_VALUE;
        Bytes out;
        if (originalSize > static_cast<std::uint64_t>(out.max_size()))
            throw std::runtime_error("El archivo descomprimido es demasiado grande.");
        out.reserve(static_cast<std::size_t>(originalSize));
        for (std::uint64_t produced = 0; produced < originalSize; ++produced) {
            const std::uint64_t range = static_cast<std::uint64_t>(high) - low + 1;
             
            const std::uint64_t scaled =
                ((static_cast<std::uint64_t>(code - low) + 1) * total - 1) / range;
            auto it = std::upper_bound(cumulative.begin() + 1, cumulative.end(),
                                       static_cast<std::uint32_t>(scaled));
            if (it == cumulative.end())
                throw std::runtime_error("Símbolo aritmético fuera de la tabla.");
            const std::size_t symbol = static_cast<std::size_t>(it - cumulative.begin() - 1);
            if (cumulative[symbol] == cumulative[symbol + 1])
                throw std::runtime_error("Frecuencia aritmética nula seleccionada.");
            out.push_back(static_cast<std::uint8_t>(symbol));

             
            high = static_cast<std::uint32_t>(low + (range * cumulative[symbol + 1]) / total - 1);
            low = static_cast<std::uint32_t>(low + (range * cumulative[symbol]) / total);
            for (;;) {
                if (high < HALF) {
                     
                } else if (low >= HALF) {
                    code -= HALF;
                    low -= HALF;
                    high -= HALF;
                } else if (low >= FIRST_QUARTER && high < THIRD_QUARTER) {
                    code -= FIRST_QUARTER;
                    low -= FIRST_QUARTER;
                    high -= FIRST_QUARTER;
                } else
                    break;
                low <<= 1;
                high = static_cast<std::uint32_t>((high << 1) | 1U);
                code = static_cast<std::uint32_t>((code << 1) | (reader.readBit() ? 1U : 0U));
            }
        }
        return out;
    }
}  
