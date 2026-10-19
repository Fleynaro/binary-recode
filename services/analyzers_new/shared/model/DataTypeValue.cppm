// Module purpose: preserve the distinct Java Object value categories consumed by
// analyzer data queries. Scalar and raw Java long values remain separate alternatives;
// an absent value is monostate, never a fabricated zero address or empty string.
export module analyzers_new.model:DataTypeValue;
import std;
export import :Address;
export import :Scalar;

export namespace ghidra::program::model::data {
/// Required source Java value categories; composite/custom values remain explicit pending APIs.
using DataTypeValue = std::variant<std::monostate, address::AddressPtr, scalar::Scalar, std::int64_t, std::string>;
}
