// Module purpose: This module declares the machine-instruction to p-code decoding boundary. It keeps shared callers
// independent of runtime infrastructure so implementations can be composed or replaced without changing the core
// interface.
export module recode.core.contracts.pcode_decoder;

import std;
import recode.core.address;
import recode.core.bytes;
import recode.core.decoded_instruction;
import recode.core.diagnostics;
import recode.core.processor_context;
import recode.core.contracts.operation;

export namespace recode::core::contracts {

/// Requests one bounded instruction decode.
struct DecodeRequest {
    /// Program address associated with this value.
    Address address;
    /// Instruction or memory bytes supplied as input.
    Bytes bytes;
    /// Context captured or propagated by this operation.
    ProcessorContext context;
};

/// Requests deterministic decoding of bounded address/byte pairs.
struct DecodeBatchRequest {
    /// Decode requests included in this batch.
    std::vector<DecodeRequest> requests;
};

/// Returns address-ordered instructions from a batch operation.
struct DecodeBatchResult {
    /// Decoded instructions that make up the represented function or range.
    std::vector<DecodedInstruction> instructions;
};

/// Decodes machine bytes into canonical core values.
class IPCodeDecoder {
public:
    /// Releases a decoder through its contract.
    virtual ~IPCodeDecoder() = default;

    /// Returns a stable identity for the loaded decoder rules and semantic adapter version.
    /// @return Versioned fingerprint for the exact configuration used by this decoder, or `unsupported` when the
    /// implementation cannot provide reproducible configuration identity.
    [[nodiscard]] virtual Result<std::string> configuration_fingerprint() const {
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "P-code decoder does not expose a stable configuration fingerprint",
            "Provide a fingerprint for the exact loaded language/compiler rules before declaring decoder input "
            "currentness."));
    }

    /// Decodes one instruction synchronously.
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] virtual Result<DecodedInstruction> decode(const DecodeRequest& request) const = 0;

    /// Returns language-defined p-code operation names in CALLOTHER selector order when the decoder exposes them.
    /// @return User-op names indexed by the selector stored in CALLOTHER input zero; empty when unavailable.
    [[nodiscard]] virtual std::vector<std::string> user_operation_names() const {
        return {};
    }

    /// Decodes one bounded batch synchronously for the owning runtime scheduler.
    /// @param request Typed request containing the caller's inputs for this operation.
    /// @param context Operation context carrying cancellation and logical identity into this work.
    [[nodiscard]] virtual Result<DecodeBatchResult> decode_batch(const DecodeBatchRequest& request,
                                                                  OperationContext context) const = 0;
};

} // namespace recode::core::contracts
