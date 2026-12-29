#ifndef COMPRESOR_BYTES_HPP
#define COMPRESOR_BYTES_HPP

#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace compresor {
using Bytes = std::vector<std::uint8_t>;

 
inline void appendU16(Bytes &out, std::uint16_t value) {
    out.push_back(static_cast<std::uint8_t>(value & 0xFF));
    out.push_back(static_cast<std::uint8_t>((value >> 8) & 0xFF));
}
inline void appendU32(Bytes &out, std::uint32_t value) {
    for (int i = 0; i < 4; ++i)
        out.push_back(static_cast<std::uint8_t>((value >> (8 * i)) & 0xFF));
}
inline void appendU64(Bytes &out, std::uint64_t value) {
    for (int i = 0; i < 8; ++i)
        out.push_back(static_cast<std::uint8_t>((value >> (8 * i)) & 0xFF));
}

inline std::uint16_t readU16(const Bytes &in, std::size_t &pos) {
    if (pos + 2 > in.size())
        throw std::runtime_error("Datos truncados al leer un entero de 16 bits.");
    std::uint16_t v =
        static_cast<std::uint16_t>(in[pos]) | static_cast<std::uint16_t>(in[pos + 1] << 8);
    pos += 2;
    return v;
}
inline std::uint32_t readU32(const Bytes &in, std::size_t &pos) {
    if (pos + 4 > in.size())
        throw std::runtime_error("Datos truncados al leer un entero de 32 bits.");
    std::uint32_t v = 0;
    for (int i = 0; i < 4; ++i)
        v |= static_cast<std::uint32_t>(in[pos++]) << (8 * i);
    return v;
}
inline std::uint64_t readU64(const Bytes &in, std::size_t &pos) {
    if (pos + 8 > in.size())
        throw std::runtime_error("Datos truncados al leer un entero de 64 bits.");
    std::uint64_t v = 0;
    for (int i = 0; i < 8; ++i)
        v |= static_cast<std::uint64_t>(in[pos++]) << (8 * i);
    return v;
}

inline void requireBytes(const Bytes &in, std::size_t pos, std::size_t count, const char *message) {
    if (pos > in.size() || count > in.size() - pos)
        throw std::runtime_error(message);
}

class BitWriter {
  public:
    void writeBit(bool bit) {
        current_ = static_cast<std::uint8_t>((current_ << 1) | (bit ? 1 : 0));
        ++used_;
        if (used_ == 8) {
            data_.push_back(current_);
            current_ = 0;
            used_ = 0;
        }
    }
    void writeBits(std::uint32_t value, int count) {
        for (int i = count - 1; i >= 0; --i)
            writeBit(((value >> i) & 1U) != 0);
    }
    Bytes finish() {
        if (used_ != 0) {
            current_ = static_cast<std::uint8_t>(current_ << (8 - used_));
            data_.push_back(current_);
            used_ = 0;
            current_ = 0;
        }
        return std::move(data_);
    }

  private:
    Bytes data_;
    std::uint8_t current_ = 0;
    int used_ = 0;
};

class BitReader {
  public:
    explicit BitReader(const Bytes &data, std::size_t start = 0) : data_(data), pos_(start) {
    }
    bool readBit() {
        if (pos_ >= data_.size())
            return false;  
        bool result = ((data_[pos_] >> (7 - bit_)) & 1U) != 0;
        if (++bit_ == 8) {
            bit_ = 0;
            ++pos_;
        }
        return result;
    }
    std::uint32_t readBits(int count) {
        std::uint32_t value = 0;
        for (int i = 0; i < count; ++i)
            value = (value << 1) | (readBit() ? 1U : 0U);
        return value;
    }

  private:
    const Bytes &data_;
    std::size_t pos_;
    int bit_ = 0;
};

}  
#endif
