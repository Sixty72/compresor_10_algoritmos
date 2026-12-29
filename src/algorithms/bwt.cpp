#include "algorithms.hpp"
#include <array>
#include <algorithm>
#include <numeric>

namespace compresor {
namespace {
Bytes burrowsWheelerTransform(const Bytes &input, std::uint64_t &primary) {
    const std::size_t n = input.size();
    Bytes last;
    if (n == 0) {
        primary = 0;
        return last;
    }
     
    std::vector<std::size_t> order(n), rank(n), nextRank(n);
    std::iota(order.begin(), order.end(), 0);
    for (std::size_t i = 0; i < n; ++i)
        rank[i] = input[i];

     
     
    for (std::size_t width = 1; width < n;) {
        std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
            if (rank[a] != rank[b])
                return rank[a] < rank[b];
            const std::size_t ra = rank[(a + width) % n];
            const std::size_t rb = rank[(b + width) % n];
            if (ra != rb)
                return ra < rb;
            return a < b;
        });
         
        nextRank[order[0]] = 0;
        for (std::size_t i = 1; i < n; ++i) {
            const std::size_t a = order[i - 1], b = order[i];
            const bool different =
                rank[a] != rank[b] || rank[(a + width) % n] != rank[(b + width) % n];
            nextRank[b] = nextRank[a] + (different ? 1 : 0);
        }
        rank.swap(nextRank);
        if (rank[order.back()] == n - 1)
            break;
        if (width > n / 2)
            break;
        width *= 2;
    }

     
    last.resize(n);
    for (std::size_t row = 0; row < n; ++row) {
        const std::size_t start = order[row];
        last[row] = input[(start + n - 1) % n];
        if (start == 0)
            primary = row;
    }
    return last;
}

Bytes inverseBurrowsWheeler(const Bytes &last, std::uint64_t primary) {
    const std::size_t n = last.size();
    if (n == 0)
        return {};
    if (primary >= n)
        throw std::runtime_error("Índice primario BWT fuera de rango.");
     
    std::array<std::size_t, 256> counts{};
    for (std::uint8_t b : last)
        ++counts[b];
    std::array<std::size_t, 256> starts{};
    std::size_t sum = 0;
    for (std::size_t i = 0; i < 256; ++i) {
        starts[i] = sum;
        sum += counts[i];
    }
     
    std::array<std::size_t, 256> seen{};
    std::vector<std::size_t> next(n);
    for (std::size_t i = 0; i < n; ++i) {
        const std::uint8_t b = last[i];
        next[i] = starts[b] + seen[b]++;
    }
     
    Bytes out(n);
    std::size_t row = static_cast<std::size_t>(primary);
    for (std::size_t i = n; i > 0; --i) {
        out[i - 1] = last[row];
        row = next[row];
    }
    return out;
}

Bytes moveToFrontEncode(const Bytes &input) {
     
    std::array<std::uint8_t, 256> alphabet{};
    std::iota(alphabet.begin(), alphabet.end(), 0);
    Bytes output;
    output.reserve(input.size());
    for (std::uint8_t value : input) {
        std::size_t index = 0;
        while (alphabet[index] != value)
            ++index;
         
        output.push_back(static_cast<std::uint8_t>(index));
        for (std::size_t j = index; j > 0; --j)
            alphabet[j] = alphabet[j - 1];
        alphabet[0] = value;
    }
    return output;
}
Bytes moveToFrontDecode(const Bytes &input) {
    std::array<std::uint8_t, 256> alphabet{};
    std::iota(alphabet.begin(), alphabet.end(), 0);
    Bytes output;
    output.reserve(input.size());
     
    for (std::uint8_t index : input) {
        const std::uint8_t value = alphabet[index];
        output.push_back(value);
        for (std::size_t j = index; j > 0; --j)
            alphabet[j] = alphabet[j - 1];
        alphabet[0] = value;
    }
    return output;
}
}  

Bytes encodeBWT(const Bytes &input) {
     
    std::uint64_t primary = 0;
    Bytes bwt = burrowsWheelerTransform(input, primary);
    Bytes mtf = moveToFrontEncode(bwt);
    Bytes out;
     
    appendU64(out, primary);
     
    for (std::size_t i = 0; i < mtf.size();) {
        std::size_t count = 1;
        while (i + count < mtf.size() && mtf[i + count] == mtf[i] && count < 255)
            ++count;
        out.push_back(static_cast<std::uint8_t>(count));
        out.push_back(mtf[i]);
        i += count;
    }
    return out;
}

Bytes decodeBWT(const Bytes &payload, std::uint64_t originalSize) {
    std::size_t pos = 0;
     
    const std::uint64_t primary = readU64(payload, pos);
    Bytes mtf;
    if (originalSize > static_cast<std::uint64_t>(mtf.max_size()))
        throw std::runtime_error("El archivo descomprimido es demasiado grande.");
    mtf.reserve(static_cast<std::size_t>(originalSize));
    if ((payload.size() - pos) % 2 != 0)
        throw std::runtime_error("Datos BWT/MTF truncados.");
     
    while (pos < payload.size()) {
        const std::uint8_t count = payload[pos++], value = payload[pos++];
        if (count == 0 || mtf.size() + count > originalSize)
            throw std::runtime_error("RLE interno BWT inválido.");
        mtf.insert(mtf.end(), count, value);
    }
    if (mtf.size() != originalSize)
        throw std::runtime_error("Longitud MTF no coincide con la longitud original.");
     
    Bytes bwt = moveToFrontDecode(mtf);
    return inverseBurrowsWheeler(bwt, primary);
}
}  
