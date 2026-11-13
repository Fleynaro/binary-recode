// Module purpose: This module provides portable SHA-256 fingerprints for immutable bytes and canonical identity data.
// It is independent of any feature-specific semantic model and can hash large artifacts incrementally.
module;

#include <openssl/evp.h>

export module recode.core.digest;

import std;

export namespace recode::core {

/// Computes a lowercase SHA-256 fingerprint for exact text or binary bytes.
/// @param bytes Exact input bytes; embedded zeroes are included and no terminator is required.
/// @return Exactly 64 lowercase hexadecimal characters.
[[nodiscard]] std::string sha256_digest_hex(std::string_view bytes);

/// Computes a lowercase SHA-256 fingerprint directly from binary storage.
/// @param bytes Exact input bytes; an empty span is valid.
/// @return Exactly 64 lowercase hexadecimal characters.
[[nodiscard]] std::string sha256_digest_hex(std::span<const std::uint8_t> bytes);

/// Incrementally hashes bounded chunks while retaining only the cryptographic state.
/// This is used for snapshots and machine data that must not be copied into one large temporary buffer.
class Sha256DigestBuilder final {
public:
    /// Creates an empty SHA-256 state.
    Sha256DigestBuilder();
    /// Releases any unfinished digest state.
    ~Sha256DigestBuilder() = default;
    /// Transfers digest ownership and invalidates the source builder.
    Sha256DigestBuilder(Sha256DigestBuilder&& other) noexcept;
    /// Replaces this digest state with the moved state.
    Sha256DigestBuilder& operator=(Sha256DigestBuilder&& other) noexcept;
    Sha256DigestBuilder(const Sha256DigestBuilder&) = delete;
    Sha256DigestBuilder& operator=(const Sha256DigestBuilder&) = delete;

    /// Adds exact text bytes to the active digest.
    void update(std::string_view bytes);
    /// Adds exact binary bytes without making an intermediate copy.
    void update(std::span<const std::uint8_t> bytes);
    /// Finalizes the byte stream and returns its lowercase SHA-256 digest.
    [[nodiscard]] std::string finish();

private:
    /// Keeps OpenSSL implementation details out of importing modules.
    struct State;
    std::shared_ptr<State> state_;
    bool finalized_{};
};

} // namespace recode::core

namespace recode::core {
namespace {

/// Renders one SHA-256 digest as lowercase hexadecimal.
[[nodiscard]] std::string encode_sha256(const std::array<unsigned char, 32>& digest) {
    constexpr std::string_view digits{"0123456789abcdef"};
    std::string result;
    result.reserve(digest.size() * 2U);
    for (const auto byte : digest) {
        result.push_back(digits[(byte >> 4U) & 0x0fU]);
        result.push_back(digits[byte & 0x0fU]);
    }
    return result;
}

/// Computes SHA-256 over an exact byte range using OpenSSL's one-shot API.
[[nodiscard]] std::array<unsigned char, 32> calculate_sha256(std::span<const std::uint8_t> bytes) {
    std::array<unsigned char, 32> digest{};
    unsigned int digest_size{};
    if (EVP_Digest(bytes.data(), bytes.size(), digest.data(), &digest_size, EVP_sha256(), nullptr) != 1 ||
        digest_size != digest.size())
        throw std::runtime_error("OpenSSL could not compute the required SHA-256 digest");
    return digest;
}

} // namespace

/// Owns one OpenSSL context receiving the incremental byte stream.
struct Sha256DigestBuilder::State final {
    State() : context(EVP_MD_CTX_new()) {
        if (!context || EVP_DigestInit_ex(context, EVP_sha256(), nullptr) != 1) {
            EVP_MD_CTX_free(context);
            context = nullptr;
            throw std::runtime_error("OpenSSL could not initialize SHA-256 state");
        }
    }
    ~State() { EVP_MD_CTX_free(context); }
    EVP_MD_CTX* context{};
};

Sha256DigestBuilder::Sha256DigestBuilder() : state_(std::make_shared<State>()) {}

Sha256DigestBuilder::Sha256DigestBuilder(Sha256DigestBuilder&& other) noexcept
    : state_(std::move(other.state_)), finalized_(std::exchange(other.finalized_, true)) {}

Sha256DigestBuilder& Sha256DigestBuilder::operator=(Sha256DigestBuilder&& other) noexcept {
    if (this != &other) {
        state_ = std::move(other.state_);
        finalized_ = std::exchange(other.finalized_, true);
    }
    return *this;
}

void Sha256DigestBuilder::update(std::string_view bytes) {
    if (!state_ || finalized_)
        throw std::logic_error("A finalized or moved-from SHA-256 builder cannot accept bytes");
    if (!bytes.empty() && EVP_DigestUpdate(state_->context, bytes.data(), bytes.size()) != 1)
        throw std::runtime_error("OpenSSL could not update SHA-256 state");
}

void Sha256DigestBuilder::update(std::span<const std::uint8_t> bytes) {
    if (!state_ || finalized_)
        throw std::logic_error("A finalized or moved-from SHA-256 builder cannot accept bytes");
    if (!bytes.empty() && EVP_DigestUpdate(state_->context, bytes.data(), bytes.size()) != 1)
        throw std::runtime_error("OpenSSL could not update SHA-256 state");
}

std::string Sha256DigestBuilder::finish() {
    if (!state_ || finalized_)
        throw std::logic_error("A finalized or moved-from SHA-256 builder cannot be finalized");
    finalized_ = true;
    std::array<unsigned char, 32> digest{};
    unsigned int digest_size{};
    if (EVP_DigestFinal_ex(state_->context, digest.data(), &digest_size) != 1 || digest_size != digest.size())
        throw std::runtime_error("OpenSSL could not finalize SHA-256 state");
    return encode_sha256(digest);
}

std::string sha256_digest_hex(std::string_view bytes) {
    const auto* begin = reinterpret_cast<const std::uint8_t*>(bytes.data());
    return encode_sha256(calculate_sha256(std::span<const std::uint8_t>{begin, bytes.size()}));
}

std::string sha256_digest_hex(std::span<const std::uint8_t> bytes) {
    return encode_sha256(calculate_sha256(bytes));
}

} // namespace recode::core
