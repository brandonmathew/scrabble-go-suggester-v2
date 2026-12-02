#pragma once

#include <cstddef>
#include <cstdint>

#include "sg_seed.h"

namespace sgobf {

constexpr uint64_t Mix64(uint64_t x) {
    x ^= x >> 30;
    x *= 0xBF58476D1CE4E5B9ULL;
    x ^= x >> 27;
    x *= 0x94D049BB133111EBULL;
    x ^= x >> 31;
    return x;
}

constexpr uint64_t SeedBase() {
    uint64_t s = SG_SEED_0;
    s ^= SG_SEED_1 + 0x9E3779B97F4A7C15ULL + (s << 6) + (s >> 2);
    s ^= SG_SEED_2 + 0x9E3779B97F4A7C15ULL + (s << 6) + (s >> 2);
    s ^= SG_SEED_3 + 0x9E3779B97F4A7C15ULL + (s << 6) + (s >> 2);
    return Mix64(s);
}

constexpr uint64_t Fnv1a(const char* str,
                         uint64_t h = 14695981039346656037ULL) {
    return *str == '\0'
               ? h
               : Fnv1a(str + 1,
                       (h ^ (uint64_t)(unsigned char)*str) * 1099511628211ULL);
}

constexpr uint64_t KeystreamStep(uint64_t& state) {
    state += 0x9E3779B97F4A7C15ULL;
    return Mix64(state);
}

constexpr uint64_t StreamStart(uint64_t salt, size_t n) {
    return Mix64(SeedBase() ^ salt ^ (uint64_t)n * 0x9E3779B97F4A7C15ULL);
}

constexpr uint8_t StreamByte(uint64_t z) {
    return (uint8_t)((uint8_t)(z >> 32) ^ (uint8_t)(z >> 11));
}

template <size_t N>
struct Encrypted {
    uint8_t bytes[N];
};

template <size_t N>
constexpr Encrypted<N> Encrypt(const char (&str)[N], uint64_t salt) {
    Encrypted<N> out{};
    uint64_t state = StreamStart(salt, N);
    for (size_t i = 0; i < N; ++i)
        out.bytes[i] = (uint8_t)((uint8_t)str[i] ^ StreamByte(KeystreamStep(state)));
    return out;
}

template <size_t N>
class Guard {
public:
    Guard(const Encrypted<N>& enc, uint64_t salt) {
        uint64_t state = StreamStart(salt, N);
        for (size_t i = 0; i < N; ++i)
            buf_[i] = (char)(enc.bytes[i] ^ StreamByte(KeystreamStep(state)));
    }
    Guard(Guard&& other) {
        for (size_t i = 0; i < N; ++i) buf_[i] = other.buf_[i];
        other.Wipe();
    }
    Guard(const Guard&) = delete;
    Guard& operator=(const Guard&) = delete;
    Guard& operator=(Guard&&) = delete;
    ~Guard() { Wipe(); }

    const char* c_str() const { return buf_; }
    size_t size() const { return N - 1; }

    void Wipe() {
        volatile char* p = buf_;
        for (size_t i = 0; i < N; ++i) p[i] = 0;
    }

private:
    char buf_[N];
};

}

#define SG_OBF(str)                                                        \
    ([] {                                                                  \
        constexpr uint64_t salt = sgobf::Fnv1a(__FILE__) ^                 \
            ((uint64_t)(__LINE__) * 0x9E3779B97F4A7C15ULL);                \
        constexpr auto enc = sgobf::Encrypt(str, salt);                    \
        return sgobf::Guard<sizeof(str)>(enc, salt);                       \
    }())
