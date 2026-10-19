// Module purpose: resolve the original converter factory after both concrete
// endian converters are complete, retaining immutable singleton identity.
export module analyzers_new.model:GhidraConverters;
export import :GhidraLittleEndianDataConverter;
export import :GhidraBigEndianDataConverter;

namespace ghidra::util {
/// Select an existing source converter. @param isBigEndian Original byte-order flag.
/// @return Corresponding static concrete converter identity.
/// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/util/GhidraDataConverter.java
inline const GhidraDataConverter& GhidraDataConverter::getInstance(bool isBigEndian) {
    return isBigEndian ? static_cast<const GhidraDataConverter&>(GhidraBigEndianDataConverter::INSTANCE) : GhidraLittleEndianDataConverter::INSTANCE;
}
}

