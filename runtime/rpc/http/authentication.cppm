// Module purpose: This module performs constant-time bearer-token comparison for HTTP requests, isolating credential
// validation from socket and method routing.
export module recode.runtime.rpc.http.authentication;

import std;

export namespace recode::runtime::rpc::http {

/// Compares bearer credentials across every byte position up to the longer input length.
class Authentication final {
public:
    /// Returns true when the supplied and expected bearer values have identical lengths and bytes.
    /// The loop does not stop at the first differing byte; callers still must keep credentials secret.
    /// @param supplied Caller-supplied authentication token to compare with the expected token.
    /// @param expected Expected current project revision for optimistic concurrency.
    [[nodiscard]] static bool token_matches(std::string_view supplied, std::string_view expected) noexcept {
        std::size_t difference = supplied.size() ^ expected.size();
        const auto maximum = (std::max)(supplied.size(), expected.size());
        for (std::size_t index = 0; index < maximum; ++index) {
            const auto left = index < supplied.size() ? static_cast<unsigned char>(supplied[index]) : 0U;
            const auto right = index < expected.size() ? static_cast<unsigned char>(expected[index]) : 0U;
            difference |= static_cast<std::size_t>(left ^ right);
        }
        return difference == 0U;
    }
};

} // namespace recode::runtime::rpc::http
