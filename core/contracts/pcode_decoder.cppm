// Module purpose: This module declares the machine-instruction to p-code decoding boundary. It keeps shared callers
// independent of runtime infrastructure so implementations can be composed or replaced without changing the core
// interface.
export module recode.core.contracts.pcode_decoder;

import std;
import recode.core.address;
import recode.core.bytes;
import recode.core.decoded_instruction;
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

    /// Decodes one instruction synchronously.
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] virtual Result<DecodedInstruction> decode(const DecodeRequest& request) const = 0;

    /// Queues a bounded batch operation through the owning runtime.
    /// @param request Typed request containing the caller's inputs for this operation.
    /// @param context Operation context carrying cancellation and logical identity into this work.
    [[nodiscard]] virtual Task<Result<DecodeBatchResult>> decode_batch(const DecodeBatchRequest& request,
                                                                       OperationContext context) const = 0;
};

} // namespace recode::core::contracts
