#ifndef SHA256_H
#define SHA256_H

#include <cstdint>
#include <string>

/**
 * @file Sha256.h
 * @brief Standalone C++17 SHA-256 cryptographic hash utility.
 *
 * Implemented in pure C++ so Dev-C++ / MinGW builds require no external
 * OpenSSL library while still securing user passwords in MySQL.
 */
class Sha256 {
public:
    static std::string hash(const std::string& input);

private:
    static inline uint32_t rotr(uint32_t x, uint32_t n) {
        return (x >> n) | (x << (32 - n));
    }
};

#endif // SHA256_H
