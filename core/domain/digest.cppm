// Module purpose: This module provides portable SHA-256 fingerprints for immutable bytes and canonical identity data.
// Shared by event identities, analyzer currentness, and binary metadata so digest behavior does not depend on a
// feature-specific domain model.
module;

#include <openssl/evp.h>

export module recode.core.digest;

import std;

export namespace recode::core {

/// Computes a lowercase SHA-256 fingerprint for canonical text or binary data stored in a string view.
/// @param bytes Exact bytes to fingerprint; embedded zero bytes are included and no terminator is required.
/// @return Exactly 64 lowercase hexadecimal characters; throws if OpenSSL cannot compute SHA-256.
[[nodiscard]] std::string sha256_digest_hex(std::string_view bytes);

/// Computes a lowercase SHA-256 fingerprint directly from a binary span without making a text copy.
/// @param bytes Exact immutable bytes to fingerprint; an empty span is valid.
/// @return Exactly 64 lowercase hexadecimal characters; throws if OpenSSL cannot compute SHA-256.
[[nodiscard]] std::string sha256_digest_hex(std::span<const std::uint8_t> bytes);

} // namespace recode::core

namespace recode::core {
namespace {

/// Encodes a completed 32-byte digest as lowercase hexadecimal for stable wire and event identities.
/// @param digest SHA-256 bytes returned by OpenSSL.
/// @return The digest encoded as exactly 64 lowercase hexadecimal characters.
[[nodiscard]] std::string encode_digest(const std::array<unsigned char, 32>& digest) {
    constexpr std::string_view digits{"0123456789abcdef"};
    std::string result;
    result.reserve(digest.size() * 2U);
    for (const auto byte : digest) {
        result.push_back(digits[(byte >> 4U) & 0x0fU]);
        result.push_back(digits[byte & 0x0fU]);
    }
    return result;
}

/// Runs the OpenSSL EVP digest primitive for the exact supplied byte range.
/// @param bytes Complete canonical input whose fingerprint must be stable across process runs.
/// @return The binary 32-byte SHA-256 digest, or a runtime error if OpenSSL rejects the operation.
[[nodiscard]] std::array<unsigned char, 32> calculate_sha256(std::span<const std::uint8_t> bytes) {
    std::array<unsigned char, 32> digest{};
    unsigned int digest_size{};
    if (EVP_Digest(bytes.data(), bytes.size(), digest.data(), &digest_size, EVP_sha256(), nullptr) != 1 ||
        digest_size != digest.size())
        throw std::runtime_error("OpenSSL could not compute a required SHA-256 fingerprint");
    return digest;
}

} // namespace

/// Converts text storage to an exact byte view before delegating to the shared digest implementation.
/// @param bytes Exact text-view bytes to fingerprint, including embedded null values.
/// @return The full lowercase SHA-256 fingerprint.
std::string sha256_digest_hex(std::string_view bytes) {
    const auto* begin = reinterpret_cast<const std::uint8_t*>(bytes.data());
    return encode_digest(calculate_sha256(std::span<const std::uint8_t>{begin, bytes.size()}));
}

/// Hashes binary storage directly so large artifact inputs do not need an intermediate string allocation.
/// @param bytes Exact immutable byte range whose identity is required.
/// @return The full lowercase SHA-256 fingerprint.
std::string sha256_digest_hex(std::span<const std::uint8_t> bytes) {
    return encode_digest(calculate_sha256(bytes));
}

} // namespace recode::core
